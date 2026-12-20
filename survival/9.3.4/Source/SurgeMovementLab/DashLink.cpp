#include "DashLink.h"
#include "SocketSubsystem.h"
#include "Sockets.h"
#include "IPAddress.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/PlatformMisc.h"

// Matches dash_server.MAX_REQUESTS. Denied attempts also consume a record.
namespace { constexpr int32 MaxDashRequests = 2048; }

void FDashLink::Start(const FString& Session,bool Supported)
{
    Enabled=FParse::Param(FCommandLine::Get(),TEXT("SurviveDashAuthority"));
    if (!Enabled) return;
    Failed=true;
    int32 Port=0;
    FString Trial;
    const FString Token=FPlatformMisc::GetEnvironmentVariable(TEXT("SURGE_DASH_TOKEN"));
    FGuid TestId;
    if (!Supported || !FParse::Param(FCommandLine::Get(),TEXT("SurviveStudyExitAfterRound")) ||
        !FParse::Value(FCommandLine::Get(),TEXT("SurviveDashPort="),Port) || Port<1024 || Port>65535 ||
        !FParse::Value(FCommandLine::Get(),TEXT("SurviveStudyTrial="),Trial) ||
        !FGuid::ParseExact(Trial,EGuidFormats::Digits,TestId) ||
        !FGuid::ParseExact(Token,EGuidFormats::Digits,TestId)) return;
    ISocketSubsystem* Net=ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
    if (!Net) return;
    Target=Net->CreateInternetAddr(FNetworkProtocolTypes::IPv4);
    auto Local=Net->CreateInternetAddr(FNetworkProtocolTypes::IPv4);
    Target->SetIp(0x7f000001u);
    Target->SetPort(Port);
    Local->SetIp(0x7f000001u);
    Local->SetPort(0);
    Socket=Net->CreateSocket(NAME_DGram,TEXT("Surge dash study"),FNetworkProtocolTypes::IPv4);
    if (!Socket || !Socket->Bind(*Local) || !Socket->SetNonBlocking(true)) return;
    Prefix=FString::Printf(TEXT("D1 %s %s %s "),*Token,*Trial,*Session);
    Entries.Reserve(MaxDashRequests);
    Failed=false;
}

bool FDashLink::Submit(const FString& Ability,const FVector& Goal,int32 Seq,double At)
{
    if (Failed || Waiting || !Socket || Entries.Num()>=MaxDashRequests) { Failed=true; return false; }
    const int32 N=Entries.Num()+1;
    Wire=Prefix+FString::Printf(TEXT("%d %d"),N,Seq);
    FTCHARToUTF8 Bytes(*Wire);
    int32 Sent=0;
    if (!Socket->SendTo(reinterpret_cast<const uint8*>(Bytes.Get()),Bytes.Length(),Sent,*Target) ||
        Sent!=Bytes.Length()) { Failed=true; return false; }
    Entries.Add({Ability,Goal,N,Seq,At,-1.,TEXT('?')});
    Waiting=true;
    return true;
}

bool FDashLink::Poll(double At,FString& Ability,FVector& Goal,bool& Grant)
{
    if (!Waiting) return false;
    auto& E=Entries.Last();
    if (At-E.Sent>=1.)
    {
        // Abort this link on an uncertain grant. No local fallback, no retried grant.
        Failed=true;
        Waiting=false;
        UE_LOG(LogTemp,Error,TEXT("Dash authority response timeout"));
        return false;
    }
    auto From=ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)->CreateInternetAddr(FNetworkProtocolTypes::IPv4);
    FTCHARToUTF8 Match(*Wire);
    for (int32 I=0;I<8;++I)
    {
        uint8 Data[192];
        int32 Count=0;
        if (!Socket->RecvFrom(Data,sizeof(Data),Count,*From)) break;
        if (!(*From==*Target) || Count!=Match.Length()+2 ||
            FMemory::Memcmp(Data,Match.Get(),Match.Length())!=0 || Data[Count-2]!=' ' ||
            (Data[Count-1]!='G' && Data[Count-1]!='C')) continue;
        E.Verdict=TCHAR(Data[Count-1]);
        E.Received=At;
        Grant=E.Verdict==TEXT('G');
        Ability=E.Ability;
        Goal=E.Goal;
        Waiting=false;
        return true;
    }
    return false;
}

void FDashLink::Finish(const FString& Path)
{
    if (!Enabled) return;
    if (Socket)
    {
        Socket->Close();
        ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)->DestroySocket(Socket);
        Socket=nullptr;
    }
    Prefix.Empty();
    Wire.Empty();
    if (Failed || Waiting) { UE_LOG(LogTemp,Error,TEXT("Incomplete dash authority trial")); return; }
    FString Rows=TEXT("n,seq,ability,sent_s,poll_s,verdict\n");
    for (const auto& E:Entries)
        Rows+=FString::Printf(TEXT("%d,%d,%s,%.9f,%.9f,%c\n"),E.N,E.Seq,*E.Ability,E.Sent,E.Received,E.Verdict);
    const FString Out=Path+TEXT(".dash.csv");
    if (FPaths::FileExists(Out) || !FFileHelper::SaveStringToFile(Rows,*Out,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
        UE_LOG(LogTemp,Error,TEXT("Unable to save dash responses"));
}
