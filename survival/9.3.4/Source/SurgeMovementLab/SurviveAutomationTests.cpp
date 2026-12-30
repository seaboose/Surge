#include "SurviveArena.h"
#include "SurviveThreat.h"
#include "SurvivalClock.h"
#include "SurviveProfile.h"
#include "SurviveAttackDirector.h"
#include "SurviveRecorderStatus.h"
#include "SurvivePaths.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "SurviveStudyActions.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSurviveFileActionTest, "Survive.Study.IsolatedActionFile",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FSurviveFileActionTest::RunTest(const FString& Parameters)
{
    for (int32 Rate : {30, 60, 120, 144})
    {
        FSurvivalClock Clock;
        int32 Steps=0;
        for (int32 Frame=0; Frame<Rate*60; ++Frame) Steps+=Clock.Consume(1./Rate);
        TestEqual(TEXT("Same step count across render rates"),Steps,3600);
    }
    FSurvivalClock Stalled;
    TestEqual(TEXT("Bound a half-second stall"),Stalled.Consume(.5),16);
    TestEqual(TEXT("Keep the remaining time"),Stalled.Consume(0.),14);
    TestEqual(TEXT("Reject clock overflow"),Stalled.Consume(1.1),-1);
    const FVector S(0.,0.,0.), T(850.,0.,0.);
    TestTrue(TEXT("Landing radii"), ASurviveThreat::BombRadius(0)==180 && ASurviveThreat::BombRadius(1)==180 && ASurviveThreat::BombRadius(2)==240);
    TestTrue(TEXT("Bounce time"), FMath::Abs(ASurviveThreat::BombTime(S,T,2)-2.1)<.0001);
    FVector Shadow;
    float Lift=0.f;
    for (int32 Hop=0; Hop<3; ++Hop)
    {
        const double End=ASurviveThreat::BombTime(S,T,Hop);
        const double Begin=Hop ? ASurviveThreat::BombTime(S,T,Hop-1) : .61;
        const double ExpectedX=Hop==0 ? 425. : Hop==1 ? 1020. : 1292.;
        const FVector Player(ExpectedX,0.,0.);
        TestTrue(TEXT("A unit directly under each arc is passed over"),
            ASurviveThreat::SampleArc(S,T,Hop,(Begin+End)*.5,Shadow,Lift) &&
            FVector::Dist2D(Shadow,Player)<.001 && Lift>0.f);
        TestFalse(TEXT("Landing must take the collision branch"),
            ASurviveThreat::SampleArc(S,T,Hop,End,Shadow,Lift));
    }
    TestTrue(TEXT("Three footprints"), FMath::Abs(ASurviveThreat::BombPoint(S,T,0).X-850.)<.001 &&
        FMath::Abs(ASurviveThreat::BombPoint(S,T,1).X-1190.)<.001 && FMath::Abs(ASurviveThreat::BombPoint(S,T,2).X-1394.)<.001);
    int Actions[SurviveStudyActions::MaxActions], Count = 0;
    TestTrue(TEXT("Read an isolated sequence"), SurviveStudyActions::Parse("dash\r\nwalk_a\nstop", Actions, Count));
    TestEqual(TEXT("Count"), Count, 3);
    if (Count == 3)
    {
        TestEqual(TEXT("Dash"), Actions[0], 2);
        TestEqual(TEXT("Walk"), Actions[1], 0);
        TestEqual(TEXT("Stop"), Actions[2], 4);
    }
    TestTrue(TEXT("Survival kit"), SurviveStudyActions::Parse("bolt\nshield\ndash\nroot", Actions, Count));
    TestTrue(TEXT("Ability IDs"),Count==4 && Actions[0]==10 && Actions[1]==8 && Actions[2]==2 && Actions[3]==9);
    TestFalse(TEXT("No vault"),SurviveStudyActions::Parse("vault",Actions,Count));
    TestFalse(TEXT("No blink"),SurviveStudyActions::Parse("blink",Actions,Count));
    TestFalse(TEXT("Reject unknown actions"), SurviveStudyActions::Parse("dash\nunknown", Actions, Count));
    TestEqual(TEXT("Reject the whole file"), Count, 0);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSurvivePathTest, "Survive.Movement.FixedArenaPaths",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FSurvivePathTest::RunTest(const FString& Parameters)
{
    TestEqual(TEXT("South ramp spawn height"), SurviveSim::SpillwayFloorHeight(-650.) + SurviveSim::PawnCenterAboveFloor, 123.);
    TestEqual(TEXT("Channel floor"), SurviveSim::SpillwayFloorHeight(0.), 0.);
    TestEqual(TEXT("South deck"), SurviveSim::SpillwayFloorHeight(-800.), 48.);
    TestEqual(TEXT("North ramp midpoint"), SurviveSim::SpillwayFloorHeight(470.), 24.);
    TestEqual(TEXT("North deck"), SurviveSim::SpillwayFloorHeight(620.), 48.);
    TArray<FVector> Path;
    TestTrue(TEXT("Open route"), ASurviveArena::FindPath(FVector(0, -650, 90), FVector(0, 650, 90), SurviveProfile::PathRadius, Path));
    TestEqual(TEXT("Open route is direct"), Path.Num(), 1);
    TestTrue(TEXT("Route around west obstacle"), ASurviveArena::FindPath(FVector(-700, -250, 90), FVector(-100, -250, 90), SurviveProfile::PathRadius, Path));
    TestTrue(TEXT("Obstacle route has corners"), Path.Num() >= 3);
    for (const auto& Point : Path) TestTrue(TEXT("Path corners respect path radius"), ASurviveArena::IsWalkable(Point, SurviveProfile::PathRadius));
    const auto AcceptedPath = Path;
    TestFalse(TEXT("Obstacle destination rejected"), ASurviveArena::FindPath(FVector(0, -650, 90), FVector(-400, -250, 90), SurviveProfile::PathRadius, Path));
    TestFalse(TEXT("Outside destination rejected"), ASurviveArena::IsWalkable(FVector(1300, 0, 90), SurviveProfile::PathRadius));
    TestTrue(TEXT("Rejected orders preserve the active route"), Path==AcceptedPath);
    TestTrue(TEXT("Hit/path radii differ deliberately"), SurviveProfile::HitRadius > SurviveProfile::PathRadius);
    TestTrue(TEXT("Damage radius exceeds visible body radius"), SurviveProfile::HitRadius > SurviveProfile::VisualRadius);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSurvivePairedDrillTest, "Survive.Attacks.PairedDrills",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FSurvivePairedDrillTest::RunTest(const FString& Parameters)
{
    // Each difficulty shares the same seeded stream of primary attacks.
    // Lane crossings may interleave differently, but cannot change kind or aim.
    const auto Primary = [](const SurviveProfile::FPace& Difficulty) {
        auto Shots = ASurviveAttackDirector::BuildSchedule(3401, Difficulty);
        Shots.RemoveAll([](const auto& Shot){ return Shot.bLane; });
        return Shots;
    };
    const auto EasyShots = Primary(SurviveProfile::Easy);
    const auto FastShots = Primary(SurviveProfile::Inhumane);
    if (!TestTrue(TEXT("Faster pace admits more primary candidates"), !EasyShots.IsEmpty() && FastShots.Num()>EasyShots.Num()))
        return false;
    for (int32 I=0; I<EasyShots.Num(); ++I)
    {
        TestTrue(TEXT("Matched primary spell and aim streams"),
                 EasyShots[I].Spell == FastShots[I].Spell && EasyShots[I].bAimed == FastShots[I].bAimed);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSurviveScheduleTest, "Survive.Attacks.SeedIndependence",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FSurviveScheduleTest::RunTest(const FString& Parameters)
{
    for (const auto& Drill : SurviveProfile::Drills)
    {
        const auto First = ASurviveAttackDirector::BuildSchedule(1337, *Drill.Pace);
        const auto Repeat = ASurviveAttackDirector::BuildSchedule(1337, *Drill.Pace);
        const auto Other = ASurviveAttackDirector::BuildSchedule(42, *Drill.Pace);
        if (!TestTrue(TEXT("Nonempty reproducible schedule"), !First.IsEmpty() && !Other.IsEmpty() &&
                      First.Num()==Repeat.Num())) return false;
        TestFalse(TEXT("Another seed changes geometry"), First[0].Source.Equals(Other[0].Source));
        double Previous = 0.;
        bool HasLane = false;
        for (int32 I=0; I<First.Num(); ++I)
        {
            const auto& A=First[I];
            const auto& B=Repeat[I];
            TestTrue(TEXT("Same seed repeats candidates"), A.ScheduledSeconds==B.ScheduledSeconds &&
                     A.bLane==B.bLane && A.bAimed==B.bAimed && A.Spell==B.Spell &&
                     A.Source.Equals(B.Source) && A.RandomTarget.Equals(B.RandomTarget));
            TestTrue(TEXT("Ordered candidates leave time to resolve"), A.ScheduledSeconds>Previous &&
                     A.ScheduledSeconds<SurviveProfile::RoundSeconds-2.15);
            TestFalse(TEXT("Crossing lanes cannot track the player"), A.bLane && A.bAimed);
            Previous=A.ScheduledSeconds;
            HasLane |= A.bLane;
        }
        TestTrue(TEXT("Exercised lane crossings"), HasLane);
    }
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSurviveRecorderStatusTest, "Survive.Recording.StatusIdentityAndBounds",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FSurviveRecorderStatusTest::RunTest(const FString& Parameters)
{
    const FString Trial = TEXT("aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa");
    const FString Session = TEXT("BBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBB");
    const FString Json = TEXT("{\"schema\":\"survive-recorder-status-v1\",\"trial_id\":\"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa\",\"recording_id\":\"cccccccccccccccccccccccccccccccc\",\"session_id\":\"BBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBB\",\"state\":\"recording\",\"heartbeat\":1,\"elapsed_s\":5,\"source_elapsed_s\":3,\"records\":90,\"stale_s\":0.1,\"sequence_gaps\":0,\"parse_errors\":0,\"pending_bytes\":0,\"error\":null,\"stop_requested\":false,\"analysis_state\":\"pending\"}");
    FSurviveRecorderStatus Status;
    TestTrue(TEXT("Bound recording status accepted"), FSurviveRecorderStatus::Parse(Json, Trial, Session, Status));
    TestEqual(TEXT("Recorder elapsed stays distinct from game elapsed"), Status.Elapsed, 5.);
    TestEqual(TEXT("Source time remains game clock"), Status.SourceElapsed, 3.);
    TestEqual(TEXT("Received count"), Status.Records, 90);
    TestFalse(TEXT("No invented health warning"), Status.bHealthWarning);
    TestFalse(TEXT("Other trial rejected"), FSurviveRecorderStatus::Parse(Json, TEXT("dddddddddddddddddddddddddddddddd"), Session, Status));
    TestFalse(TEXT("Other game session rejected"), FSurviveRecorderStatus::Parse(Json, Trial, Trial, Status));
    TestFalse(TEXT("Unrecognized state rejected"), FSurviveRecorderStatus::Parse(Json.Replace(TEXT("\"recording\""), TEXT("\"healthy\"")), Trial, Session, Status));
    TestFalse(TEXT("Out of bound counters rejected"), FSurviveRecorderStatus::Parse(Json.Replace(TEXT("\"records\":90"), TEXT("\"records\":10001")), Trial, Session, Status));
    TestFalse(TEXT("Missing required health field rejected"), FSurviveRecorderStatus::Parse(Json.Replace(TEXT("\"stale_s\":0.1,"), TEXT("")), Trial, Session, Status));
    TestTrue(TEXT("Warning stays visible"), FSurviveRecorderStatus::Parse(Json.Replace(TEXT("\"sequence_gaps\":0"), TEXT("\"sequence_gaps\":1")), Trial, Session, Status));
    TestTrue(TEXT("Gap cannot appear healthy"), Status.bHealthWarning);
    TestFalse(TEXT("Oversized status rejected"), FSurviveRecorderStatus::Parse(FString::ChrN(4097, 'x'), Trial, Session, Status));
    TestFalse(TEXT("Received rows require bound session"), FSurviveRecorderStatus::Parse(
        Json.Replace(TEXT("\"session_id\":\"BBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBB\""), TEXT("\"session_id\":null")), Trial, Session, Status));
    // Exercise the same native bounded reader and stop writer called by the HUD
    // and F10, using only this test's new GUID directory and exact filenames.
    const FString FileTrial = FGuid::NewGuid().ToString(EGuidFormats::Digits).ToLower();
    const FString Directory = SurvivePaths::SavedDirectory() / TEXT("StudyTrials") / FileTrial;
    const FString StatusPath = Directory / TEXT("recorder-status.json");
    const FString RequestPath = Directory / TEXT("recorder-stop.json");
    if (!TestFalse(TEXT("Test folder is new"), IFileManager::Get().DirectoryExists(*Directory))) return false;
    IFileManager::Get().MakeDirectory(*Directory, true);
    const FString FileJson = Json.Replace(*Trial, *FileTrial);
    TestTrue(TEXT("Test status writes"), FFileHelper::SaveStringToFile(FileJson, *StatusPath,
        FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_NoReplaceExisting));
    FSurviveRecorderDisplay Display;
    Display.Tick(FileTrial, Session);
    TestTrue(TEXT("Fresh owned recording enables control"), Display.CanStop());
    TestTrue(TEXT("Native HUD reads receipt state"), Display.Text().Contains(TEXT("90 received")));
    Display.RequestStop(FileTrial);
    TestFalse(TEXT("Pending stop prevents repeated submissions"), Display.CanStop());
    FString Request;
    TestTrue(TEXT("Native HUD/F10 handler writes stop request"), FFileHelper::LoadFileToString(Request, *RequestPath));
    TestTrue(TEXT("Request binds exact trial"), Request.Contains(FileTrial));
    TestTrue(TEXT("Request binds exact recording"), Request.Contains(TEXT("cccccccccccccccccccccccccccccccc")));
    TestTrue(TEXT("Request can only stop recorder"), Request.Contains(TEXT("\"command\":\"stop_recording\"")));
    TestTrue(TEXT("Request acknowledged as pending"), Display.Text().Contains(TEXT("gameplay continues")));
    IFileManager::Get().Delete(*StatusPath);
    IFileManager::Get().Delete(*RequestPath);
    IFileManager::Get().DeleteDirectory(*Directory, false, false);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSurviveSavedDirectoryTest, "Survive.Recording.LocalDataRoot",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FSurviveSavedDirectoryTest::RunTest(const FString& Parameters)
{
    FString Out;
    TestFalse(TEXT("Relative output rejected"), SurvivePaths::NormalizeSavedDirectory(TEXT("Saved/Other"), Out));
    TestFalse(TEXT("Empty output rejected"), SurvivePaths::NormalizeSavedDirectory(TEXT(""), Out));
    TestFalse(TEXT("Network output rejected"), SurvivePaths::NormalizeSavedDirectory(TEXT("//server/share/data"), Out));
    TestFalse(TEXT("Volume root rejected"), SurvivePaths::NormalizeSavedDirectory(TEXT("C:/"), Out));
    TestTrue(TEXT("Local existing project saved directory accepted"), SurvivePaths::NormalizeSavedDirectory(
        FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()), Out));
    return true;
}
#endif


#if WITH_DEV_AUTOMATION_TESTS
#include "SurviveAsyncWriter.h"
#include "DecisionTrace.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSurviveWriterBoundTest, "Survive.Recording.AsyncBounds",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FSurviveWriterBoundTest::RunTest(const FString& Parameters)
{
    FDecisionTrace Trace;
    Trace.Start(FPlatformTime::Seconds(),true,false);
    for (int32 I=0; I<4096; ++I)
    {
        Trace.Dispatch(TEXT("held"),true,FSurviveCursor{});
        Trace.Admit(I);
    }
    TestTrue(TEXT("Trace accepts 4096 requests"),Trace.Enabled());
    Trace.Admit(4096);
    TestFalse(TEXT("Trace rejects rather than truncating at 4097"),Trace.Enabled());
    using FCap = SurviveSim::CaptureBudget;
    TestTrue(TEXT("Room for a minute of busy play"),FCap::CanWrite(false,16000,16000*1024,1024));
    TestFalse(TEXT("Reserve the final row"),FCap::CanWrite(false,FCap::MaxRows-1,0,1));
    TestTrue(TEXT("Admit the terminal event"),FCap::CanWrite(true,FCap::MaxRows-1,
        FCap::MaxBytes-FCap::TerminalReserve,FCap::TerminalReserve));
    TestFalse(TEXT("Reject writes over the byte limit"),FCap::CanWrite(true,0,FCap::MaxBytes,1));
    using FWriter = FSurviveAsyncWriter;
    for (const int32 Bytes : {4, FWriter::MaxLineBytes})
    {
        FEvent* Gate = FPlatformProcess::GetSynchEventFromPool(true);
        FEvent* Entered = FPlatformProcess::GetSynchEventFromPool(true);
        TArray<uint8> Sink, Line;
        Line.Init('a',Bytes);
        Line.Last() = '\n';
        FWriter W;
        W.TestSink = [&](const TArray<uint8>& Part)
        {
            Entered->Trigger();
            if (!Gate->Wait(5000)) return false;
            Sink.Append(Part);
            return true;
        };
        if (!W.Start(TEXT("in-memory"))) return false;
        TestTrue(TEXT("Initial event"), W.Enqueue(Line.GetData(),Bytes));
        TestTrue(TEXT("Consumer entered delayed sink"),Entered->Wait(3000));
        const int32 N = FMath::Min(FWriter::BankRows,FWriter::BankBytes/Bytes);
        for (int32 I=0;I<N;++I)
        {
            Line[0]=uint8(I+1);
            TestTrue(TEXT("Bounded acceptance during disk stall"), W.Enqueue(Line.GetData(),Bytes));
        }
        TestFalse(TEXT("Overflow seals the stream"), W.Enqueue(Line.GetData(),Bytes));
        TestFalse(TEXT("No terminal after a gap"),W.Enqueue(Line.GetData(),Bytes));
        Gate->Trigger();
        TestFalse(TEXT("Overflow cannot finalize"), W.Close());
        const auto S = W.Snapshot();
        TestTrue(TEXT("Preserve the accepted prefix"), S.bOverflow && !S.bWriteError && S.Rejected==1 &&
            S.Written==N+1 && S.Accepted==N+1 && S.WrittenBytes==Sink.Num() && Sink.Num()==(N+1)*Bytes);
        for (int32 I=0;I<N;++I)
            if (Sink.IsValidIndex((I+1)*Bytes)) TestEqual(TEXT("FIFO"), int32(Sink[(I+1)*Bytes]),I+1);
        FPlatformProcess::ReturnSynchEventToPool(Gate);
        FPlatformProcess::ReturnSynchEventToPool(Entered);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSurviveWriterFailureTest, "Survive.Recording.AsyncFailure",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FSurviveWriterFailureTest::RunTest(const FString& Parameters)
{
    using FWriter = FSurviveAsyncWriter;
    const uint8 Line[]={'a','\n'};
    int32 Calls=0;
    FWriter Bad;
    Bad.TestSink = [&](const TArray<uint8>& Part) { ++Calls; return false; };
    if (!Bad.Start(TEXT("in-memory"))) return false;
    TestTrue(TEXT("Accepted before failure"),Bad.Enqueue(Line,2));
    TestFalse(TEXT("Failure reported"),Bad.Close());
    TestFalse(TEXT("Repeated close stays failed"),Bad.Close());
    TestTrue(TEXT("No retry"),Calls==1 && Bad.Snapshot().bWriteError && Bad.Snapshot().Written==0);
    TestFalse(TEXT("Closed cannot admit"),Bad.Enqueue(Line,2));
    int32 Received=0;
    {
        FWriter Prefix;
        Prefix.TestSink = [&](const TArray<uint8>& Part) { Received+=Part.Num(); return true; };
        if (!Prefix.Start(TEXT("in-memory"))) return false;
        TestTrue(TEXT("Prefix"), Prefix.Enqueue(Line,2));
        TestFalse(TEXT("Incomplete row"), Prefix.Enqueue(Line,1));
    }
    TestEqual(TEXT("Scope exit drains prefix only"),Received,2);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSurviveWriterParityTest, "Survive.Recording.AsyncParity",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FSurviveWriterParityTest::RunTest(const FString& Parameters)
{
    const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/TEXT("../parity"));
    if (!IFileManager::Get().DirectoryExists(*(Root/TEXT("input"))))
    {
        AddError(TEXT("Missing private parity inputs."));
        return false;
    }
    const FString Folder=Root/TEXT("output");
    if (IFileManager::Get().DirectoryExists(*Folder) || !IFileManager::Get().MakeDirectory(*Folder,true)) return false;
    for (int32 Index=0;Index<30;++Index)
    {
        const FString Name=FString::Printf(TEXT("%02d.jsonl"),Index);
        const FString In=Root/TEXT("input")/Name, Out=Folder/Name;
        TArray<uint8> Buffer, Check;
        if (!FFileHelper::LoadFileToArray(Buffer,*In) || Buffer.IsEmpty() || Buffer.Num()>4*1024*1024) return false;
        FSurviveAsyncWriter W;
        if (!W.Start(Out)) return false;
        int32 Start=0, Rows=0;
        for (int32 J=0;J<Buffer.Num();++J)
        {
            if (Buffer[J]!='\n') continue;
            // Only the unpaced test feeder waits. Live producer admission never sleeps.
            const double Deadline=FPlatformTime::Seconds()+3.;
            for (;;)
            {
                const auto S=W.Snapshot();
                if (S.bWriteError || FPlatformTime::Seconds()>Deadline) return false;
                if (S.Accepted-S.Written<56 && S.AcceptedBytes-S.WrittenBytes<120*1024) break;
                W.FlushForTest();
                FPlatformProcess::SleepNoStats(.001f);
            }
            if (!W.Enqueue(Buffer.GetData()+Start,J-Start+1)) return false;
            Start=J+1;
            ++Rows;
        }
        if (Start!=Buffer.Num() || !W.Close() || !W.Close() || W.Snapshot().Written!=Rows ||
            !FFileHelper::LoadFileToArray(Check,*Out) || Buffer!=Check) return false;
        if (Index==0)
        {
            // A second writer must fail without touching the completed file.
            FSurviveAsyncWriter Duplicate;
            const uint8 Line[]={'x','\n'};
            if (!Duplicate.Start(Out) || !Duplicate.Enqueue(Line,2) || Duplicate.Close() ||
                !Duplicate.Snapshot().bWriteError || !FFileHelper::LoadFileToArray(Check,*Out) || Buffer!=Check)
                return false;
        }
    }
    return true;
}
#endif
