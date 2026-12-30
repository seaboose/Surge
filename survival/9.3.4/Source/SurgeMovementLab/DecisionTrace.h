#pragma once
#include "CoreMinimal.h"
#include "StudyTiming.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

// Viewport pixels only. An unavailable cursor is never filled from an earlier
// frame or inferred from a destination that the simulation accepted later.
struct FSurviveCursor
{
    int32 Width=0, Height=0;
    float X=-1.f, Y=-1.f;
    bool HasGoal=false;
    double GoalX=0., GoalY=0.;
};

// Single local authority, game thread. A submitted HUD is the measurement boundary.
// Never expose forecast/target fields or infer a hardware input time.
class FDecisionTrace
{
    struct FView
    {
        uint64 Tick=0;
        double At=0., Game=0., X=-1., Y=-1.;
        int32 Width=0, Height=0, Dash=0, Shield=0, First=0, Count=0;
        bool Focus=false;
        FSurviveCursor Cursor;
    };
    struct FCue
    {
        FString Key;
        double X=0., Y=0.;
        bool Flight=false, Circle=false;
    };
    struct FAction
    {
        int32 Seq=-1, View=-1;
        double At=0.;
        const TCHAR* Origin=TEXT("unknown");
        bool Focus=false;
        FSurviveCursor Cursor;
    };
    TArray<FView> Views;
    TArray<FCue> Cues;
    TArray<FAction> Actions;
    FView Open;
    FAction Pending;
    double Zero=0.;
    bool bEnabled=false, bBad=false, bDrawing=false, bArmed=false, bOffscreen=false;
    bool bHumanCursor=false;
    FString LastProbe;
    int32 ProbeNumber=0;
    double Now() const { return FPlatformTime::Seconds()-Zero; }

public:
    FStudyTiming Timing;
    bool Enabled() const { return bEnabled && !bBad; }
    bool CursorEnabled() const { return Enabled() && bHumanCursor; }
    void Start(double Epoch, bool bEnable, bool bOff)
    {
        bEnabled=bEnable;
        if (!bEnable) return;
        Timing.Start(Epoch,bOff);
        Zero=Epoch;
        bOffscreen=bOff;
        FString Mode;
        bHumanCursor=!bOff && FParse::Value(FCommandLine::Get(),TEXT("SurviveStudyMode="),Mode) &&
            Mode==TEXT("human") && !FParse::Param(FCommandLine::Get(),TEXT("SurviveInputProbe"));
        Views.Reserve(SurviveTraceBudget::Views);
        Cues.Reserve(16384);
        Actions.Reserve(SurviveTraceBudget::Actions);
    }
    void Begin(int32 Width, int32 Height)
    {
        if (!Enabled()) return;
        if (bDrawing || Views.Num()>=SurviveTraceBudget::Views || Width<=0 || Height<=0) { bBad=true; return; }
        bDrawing=true;
        Open=FView{};
        Open.Width=Width;
        Open.Height=Height;
        Open.First=Cues.Num();
    }
    void Self(const FVector2D& Pixel)
    {
        if (!Enabled() || !bDrawing) return;
        if (Pixel.X>=0 && Pixel.Y>=0 && Pixel.X<Open.Width && Pixel.Y<Open.Height)
        { Open.X=Pixel.X; Open.Y=Pixel.Y; }
    }
    void CursorInView(const FSurviveCursor& Cursor)
    {
        if (CursorEnabled() && bDrawing) Open.Cursor=Cursor;
    }
    void Shown(const FString& Key, FVector2D Pixel, bool bFlight, bool bCircle)
    {
        if (!Enabled() || !bDrawing) return;
        if (Cues.Num()>=131072 || Key.IsEmpty() || Key.Len()>24 ||
            !(Key.StartsWith(TEXT("anchor.")) || Key.StartsWith(TEXT("bolt.")) ||
              Key.StartsWith(TEXT("rupture."))) || Pixel.ContainsNaN()) { bBad=true; return; }
        Cues.Add(FCue{Key,Pixel.X,Pixel.Y,bFlight,bCircle});
        ++Open.Count;
    }
    void Complete(uint64 Tick, double Game, float Dash, float Shield, bool Focus)
    {
        if (!Enabled() || !bDrawing) return;
        Open.Tick=Tick;
        Open.Game=Game;
        Open.Dash=FMath::CeilToInt(FMath::Max(0.f,Dash)*10.f);
        Open.Shield=FMath::CeilToInt(FMath::Max(0.f,Shield)*10.f);
        Open.Focus=Focus;
        Open.At=Now();
        Views.Add(Open);
        bDrawing=false;
    }
    // Called just before submitting the command in the controller. Bind the
    // immutable last completed view to the request, even if authority rejects it.
    void Dispatch(const TCHAR* Origin, bool Focus, const FSurviveCursor& Cursor)
    {
        if (!Enabled()) return;
        Pending=FAction{-1,Views.Num()-1,Now(),Origin,Focus,Cursor};
        bArmed=true;
    }
    void Admit(int32 Seq)
    {
        if (!Enabled()) return;
        if (Actions.Num()>=SurviveTraceBudget::Actions)
        {
            bBad=true;
            UE_LOG(LogTemp,Display,TEXT("Decision trace action capacity exceeded after %d actions"),Actions.Num());
            return;
        }
        if (!bArmed) Pending=FAction{-1,-1,Now(),TEXT("unknown"),false,{}};
        Timing.Bind(Seq);
        Pending.Seq=Seq;
        Actions.Add(Pending);
        bArmed=false;
    }
    void ClearPending() { bArmed=false; }

    // Synthetic clock check in the local scripted test only. Uses the prior
    // submitted warning. No world threat state is queried by this probe.
    bool ProbeDue()
    {
        if (!Enabled() || Views.IsEmpty() || Views.Last().Count!=1) return false;
        const FCue& C=Cues[Views.Last().First];
        if (C.Flight || C.Key==LastProbe) return false;
        int32 StartIndex=Views.Num()-1;
        while (StartIndex>0)
        {
            const FView& Prior=Views[StartIndex-1];
            if (Prior.Count!=1 || Cues[Prior.First].Key!=C.Key || Cues[Prior.First].Flight ||
                Views[StartIndex].At-Prior.At>.100) break;
            --StartIndex;
        }
        if (Now()-Views.Last().At>.100 || Now()-Views[StartIndex].At < ((ProbeNumber%2)==0?.120:.240))
            return false;
        LastProbe=C.Key;
        ++ProbeNumber;
        return true;
    }
    void Save(const FString& RawPath, bool bComplete)
    {
        if (!bEnabled) return;
        Timing.Finish(RawPath,bComplete && !bBad && !bDrawing);
        bEnabled=false;
        if (bBad || bDrawing || !bComplete)
        {
            UE_LOG(LogTemp, Error, TEXT("Incomplete decision trace; no timing analysis."));
            return;
        }
        FString Data=FString::Printf(TEXT("decision-v1,%d,%d,%d,%d\n"),int32(bOffscreen),Views.Num(),Cues.Num(),Actions.Num());
        for (int32 I=0;I<Views.Num();++I)
        {
            const auto& V=Views[I];
            Data+=FString::Printf(TEXT("F,%d,%llu,%.9f,%.9f,%d,%d,%d,%d,%d,%.6f,%.6f,%d\n"),
                I,(unsigned long long)V.Tick,V.At,V.Game,V.Width,V.Height,int32(V.Focus),V.Dash,V.Shield,V.X,V.Y,V.Count);
            for (int32 J=0;J<V.Count;++J)
            {
                const auto& C=Cues[V.First+J];
                Data+=FString::Printf(TEXT("C,%d,%s,%.6f,%.6f,%d,%d\n"),I,*C.Key,C.X,C.Y,int32(C.Flight),int32(C.Circle));
            }
        }
        for (const auto& A:Actions)
            Data+=FString::Printf(TEXT("A,%d,%d,%.9f,%s,%d\n"),A.Seq,A.View,A.At,A.Origin,int32(A.Focus));
        const FString Path=RawPath+TEXT(".view.csv");
        if (Data.Len()>SurviveTraceBudget::ViewBytes || FPaths::FileExists(Path) ||
            !FFileHelper::SaveStringToFile(Data,*Path,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
            UE_LOG(LogTemp,Error,TEXT("Unable to persist decision trace."));

        // Reuse bounded view/action slots and the exact clocks and IDs written
        // above. No per-frame serialization or file IO on the play path.
        FString Samples=FString::Printf(TEXT("cursor-v1,%d,%d,%d\n"),int32(bHumanCursor),Views.Num(),Actions.Num());
        Samples.Reserve(96*Views.Num()+144*Actions.Num()+64);
        for (int32 I=0;I<Views.Num();++I)
        {
            const auto& V=Views[I];
            const auto& C=V.Cursor;
            Samples+=FString::Printf(TEXT("F,%d,%llu,%.9f,%d,%d,%d,%.6f,%.6f\n"),
                I,(unsigned long long)V.Tick,V.At,int32(V.Focus),C.Width,C.Height,C.X,C.Y);
        }
        for (const auto& A:Actions)
        {
            const auto& C=A.Cursor;
            Samples+=FString::Printf(TEXT("A,%d,%d,%.9f,%d,%d,%d,%.6f,%.6f,%s,%d,%.9f,%.9f\n"),
                A.Seq,A.View,A.At,int32(A.Focus),C.Width,C.Height,C.X,C.Y,A.Origin,
                int32(C.HasGoal),C.GoalX,C.GoalY);
        }
        const FString CursorPath=RawPath+TEXT(".cursor.csv");
        if (Samples.Len()>2*1024*1024 || FPaths::FileExists(CursorPath) ||
            !FFileHelper::SaveStringToFile(Samples,*CursorPath,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
            UE_LOG(LogTemp,Error,TEXT("Unable to persist cursor trace."));
    }
};
