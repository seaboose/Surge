#include "StudyTiming.h"
#include "SurviveCapture.h"
#include "Performance/LatencyMarkerModule.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "Misc/ScopeLock.h"
#include "DynamicRHI.h"

namespace
{
struct FBoundary
{
    uint64 Frame;
    double At;
    bool Begin;
};

// Calls may arrive on the D3D12 submission thread. Do no file IO, allocation,
// UObject access or waits for the GPU there. Keep the sink alive after unregister
// because an engine thread can have copied the list before removal.
class FStudyMarker final : public ILatencyMarkerModule
{
    FCriticalSection Guard;
    TArray<FBoundary> Values;
    bool Listening=false, Failed=false;
    void Add(uint64 Frame, bool Begin)
    {
        const double At=FPlatformTime::Seconds();
        FScopeLock Lock(&Guard);
        if (!Listening) return;
        if (Values.Num()>=SurviveTraceBudget::Boundaries) { Failed=true; return; }
        Values.Add({Frame,At,Begin});
    }
public:
    void Open()
    {
        Values.Reserve(SurviveTraceBudget::Boundaries);
        Listening=true;
        IModularFeatures::Get().RegisterModularFeature(GetModularFeatureName(),this);
    }
    bool Close(TArray<FBoundary>& Out)
    {
        IModularFeatures::Get().UnregisterModularFeature(GetModularFeatureName(),this);
        FScopeLock Lock(&Guard);
        Listening=false;
        Out=MoveTemp(Values);
        return !Failed;
    }
    void SetPresentLatencyMarkerStart(uint64 Frame) override { Add(Frame,true); }
    void SetPresentLatencyMarkerEnd(uint64 Frame) override { Add(Frame,false); }
    void Initialize() override {}
    void SetEnabled(bool) override {}
    bool GetAvailable() override { return true; }
    bool GetEnabled() override { return true; }
    void SetFlashIndicatorEnabled(bool) override {}
    bool GetFlashIndicatorEnabled() override { return false; }
    void SetInputSampleLatencyMarker(uint64) override {}
    void SetSimulationLatencyMarkerStart(uint64) override {}
    void SetSimulationLatencyMarkerEnd(uint64) override {}
    void SetRenderSubmitLatencyMarkerStart(uint64) override {}
    void SetRenderSubmitLatencyMarkerEnd(uint64) override {}
    void SetFlashIndicatorLatencyMarker(uint64) override {}
    void SetCustomLatencyMarker(uint32,uint64) override {}
    float GetTotalLatencyInMs() override { return 0; }
    float GetGameLatencyInMs() override { return 0; }
    float GetRenderLatencyInMs() override { return 0; }
    float GetSimulationLatencyInMs() override { return 0; }
    float GetRenderSubmitLatencyInMs() override { return 0; }
    float GetPresentLatencyInMs() override { return 0; }
    float GetDriverLatencyInMs() override { return 0; }
    float GetOSRenderQueueLatencyInMs() override { return 0; }
    float GetGPURenderLatencyInMs() override { return 0; }
    float GetRenderSubmitOffsetFromFrameStartInMs() override { return 0; }
    float GetPresentOffsetFromFrameStartInMs() override { return 0; }
    float GetDriverOffsetFromFrameStartInMs() override { return 0; }
    float GetOSRenderQueueOffsetFromFrameStartInMs() override { return 0; }
    float GetGPURenderOffsetFromFrameStartInMs() override { return 0; }
};
FStudyMarker Marker;
bool Used=false;
}

void FStudyTiming::Start(double Time,bool Offscreen)
{
    if (!FParse::Param(FCommandLine::Get(),TEXT("SurvivePresentation")) || Used ||
        !FParse::Param(FCommandLine::Get(),TEXT("game")) ||
        !FParse::Param(FCommandLine::Get(),TEXT("SurviveStudyExitAfterRound"))) return;
    Used=true;
    FString StudyMode;
    bPlayer=FParse::Value(FCommandLine::Get(),TEXT("SurviveStudyMode="),StudyMode) && StudyMode==TEXT("human");
    Epoch=Time;
    bActive=true;
    Edges.Reserve(SurviveTraceBudget::Actions);
    Frames.Reserve(SurviveTraceBudget::Views);
    bWindow=!Offscreen && (FParse::Param(FCommandLine::Get(),TEXT("windowed")) ||
        FParse::Param(FCommandLine::Get(),TEXT("fullscreen"))) &&
        GDynamicRHI && GDynamicRHI->GetInterfaceType()==ERHIInterfaceType::D3D12;
    bPatch=FParse::Param(FCommandLine::Get(),TEXT("SurviveTimingPatch"));
    if (bWindow) Marker.Open();
}
void FStudyTiming::Frame(bool Lit)
{
    if (!bActive) return;
    if (Frames.Num()>=SurviveTraceBudget::Views) { bOverflow=true; return; }
    Frames.Add({GFrameCounter,Lit?Pulse:-1});
}
void FStudyTiming::Clear()
{
    for (int32& Index:Slots) Index=-1;
    Pending=-1;
}
void FStudyTiming::Edge(int32 Kind,uint64 Timestamp,uint64 Entry,bool Simulated)
{
    if (!bActive || Kind<0 || Kind>=6 || Simulated==bPlayer) return;
    if (Edges.Num()>=SurviveTraceBudget::Actions) { bOverflow=true; return; }
    int32& Slot=Slots[Kind];
    const double At=FPlatformTime::ToSeconds64(Entry)+FPlatformTime::GetSecondsTimeOffset()-Epoch;
    const double Event=Timestamp && Timestamp<=Entry?At-FPlatformTime::ToSeconds64(Entry-Timestamp):-1.;
    if (Slot>=0) Edges[Slot].Ambiguous=true;
    const bool Conflict=Slot!=-1;
    const int32 Index=Edges.Add({Kind,-1,Event>=0.?Event:-1.,At,Simulated,Conflict});
    Slot=Conflict?-2:Index;
}
void FStudyTiming::Select(int32 Kind,bool Focus)
{
    Pending=-1;
    if (!bActive || Kind<0 || Kind>=6) return;
    const int32 Slot=Slots[Kind];
    Slots[Kind]=-1;
    if (Slot>=0 && (Focus || Edges[Slot].Simulated)) Pending=Slot;
}
void FStudyTiming::Bind(int32 Seq)
{
    if (!bActive || Pending<0) return;
    Edges[Pending].Seq=Seq;
    if (bPatch && Edges[Pending].Kind==1 && !White())
    {
        Pulse=Seq;
        Until=FPlatformTime::Seconds()+.150;
    }
    Pending=-1;
}
void FStudyTiming::Finish(const FString& Raw,bool Complete)
{
    if (!bActive) return;
    bActive=false;
    TArray<FBoundary> B;
    if (bWindow && !Marker.Close(B)) bOverflow=true;
    FSurviveCapture::Finish();
    if (bOverflow || !Complete) { UE_LOG(LogTemp,Error,TEXT("Incomplete timing evidence")); return; }
    FString Output=FString::Printf(TEXT("timing-v1,%s,%d,%d,%d,%d,%d\n"),*FPaths::GetBaseFilename(Raw),
        int32(bWindow),int32(bPatch),Frames.Num(),Edges.Num(),B.Num());
    for (const auto& F:Frames)
        Output+=FString::Printf(TEXT("F,%llu,%d\n"),(unsigned long long)F.Engine,F.Pulse);
    for (const auto& E:Edges)
        Output+=FString::Printf(TEXT("I,%d,%d,%.9f,%.9f,%d,%d\n"),E.Kind,E.Seq,E.Event,E.Entry,int32(E.Simulated),int32(E.Ambiguous));
    for (const auto& P:B)
        Output+=FString::Printf(TEXT("P,%llu,%.9f,%d\n"),(unsigned long long)P.Frame,P.At-Epoch,int32(P.Begin));
    const FString Path=Raw+TEXT(".timing.csv");
    if (Output.Len()>2*1024*1024 || FPaths::FileExists(Path) ||
        !FFileHelper::SaveStringToFile(Output,*Path,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
        UE_LOG(LogTemp,Error,TEXT("Unable to persist timing trace"));
}
