#include "LabGameMode.h"
#include "UnrealClient.h"
#include "LabCharacter.h"
#include "LabPlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "AIController.h"
#include "SurviveArena.h"
#include "SurviveHUD.h"
#include "SurvivePaths.h"
#include "SurviveStudyActions.h"
#include "Serialization/Archive.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/PlatformMisc.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Dom/JsonObject.h"
#include "Policies/CondensedJsonPrintPolicy.h"
#include "Serialization/JsonSerializer.h"
ALabGameMode::ALabGameMode()
{
    PlayerControllerClass = ALabPlayerController::StaticClass();
    DefaultPawnClass = nullptr; // Player owns commands/camera; AI owns character locomotion.
    bStartPlayersAsSpectators = true;
    HUDClass = ASurviveHUD::StaticClass();
    PrimaryActorTick.bCanEverTick = true;
}
void ALabGameMode::BeginPlay()
{
    Super::BeginPlay();
    GetWorld()->SpawnActor<ASurviveArena>();
#if UE_BUILD_SHIPPING
    // Shipping does not execute -ExecCmds; retain the launcher's 60 FPS cap.
    if (GEngine) GEngine->SetMaxFPS(60.f);
#endif
    if (FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
        FParse::Value(FCommandLine::Get(),TEXT("SurviveCaptureAtMs="),OffscreenCaptureMs);
    BeginStudy();
}
void ALabGameMode::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    TickStudy();
    if (OffscreenCaptureMs>=0) {
        for (const auto& Entry : Units) {
            if (Entry.Value && Entry.Value->IsRoundActive() && Entry.Value->GetRoundElapsed()*1000. >= OffscreenCaptureMs) {
                FScreenshotRequest::RequestScreenshot(SurvivePaths::SavedDirectory()/TEXT("SpillwayFrame.png"),false,false);
                OffscreenCaptureMs=-1;
                break;
            }
        }
    }
    if (bExternalRecorder && IsStudyActive()) RecorderDisplay.Tick(StudyTrial, StudySession);
}
void ALabGameMode::BeginStudy()
{
    const bool ScriptFile = FParse::Param(FCommandLine::Get(), TEXT("SurviveTrialScript"));
    if (!FParse::Value(FCommandLine::Get(), TEXT("SurviveStudyMode="), StudyMode) && !ScriptFile) return;
    FGuid TrialGuid;
    const bool ValidMode = ScriptFile ? StudyMode == TEXT("scripted") : StudyMode == TEXT("human");
    if (!ValidMode || !FParse::Value(FCommandLine::Get(), TEXT("SurviveStudyTrial="), StudyTrial) ||
        !FGuid::ParseExact(StudyTrial, EGuidFormats::Digits, TrialGuid))
    {
        UE_LOG(LogTemp, Error, TEXT("Survive study arguments are invalid."));
        StudyMode.Reset();
        FPlatformMisc::RequestExitWithStatus(false, 2);
        return;
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("SurviveVision")))
    {
        if (!ScriptFile || !FParse::Param(FCommandLine::Get(),TEXT("SurviveClips")) ||
            !FParse::Param(FCommandLine::Get(),TEXT("SurviveLocalRecording")) ||
            FParse::Param(FCommandLine::Get(),TEXT("NullRHI")))
        {
            StudyMode.Reset();
            FPlatformMisc::RequestExitWithStatus(false,2);
            return;
        }
        VisionInbox=SurvivePaths::SavedDirectory()/TEXT("vision.in");
    }
    else if (ScriptFile)
    {
        const FString Path = SurvivePaths::SavedDirectory() / TEXT("StudyActions") /
            (TrialGuid.ToString(EGuidFormats::Digits).ToLower()+TEXT(".txt"));
        TUniquePtr<FArchive> Input(IFileManager::Get().CreateFileReader(*Path));
        const int64 Size = Input ? Input->TotalSize() : 0;
        if (Size > 0 && Size <= SurviveStudyActions::MaxBytes)
        {
            char Bytes[SurviveStudyActions::MaxBytes];
            Input->Serialize(Bytes, Size);
            SurviveStudyActions::Step Actions[SurviveStudyActions::MaxActions];
            int Count = 0;
            if (!Input->IsError() && SurviveStudyActions::Parse({Bytes, static_cast<size_t>(Size)}, Actions, Count))
                FileActions.Append(Actions, Count);
        }
        if (FileActions.IsEmpty() || FileActions.ContainsByPredicate(
                [](const SurviveStudyActions::Step& Step) { return Step.AtMs < 0; }))
        {
            UE_LOG(LogTemp, Error, TEXT("Expected a trial file with timed study actions."));
            StudyMode.Reset();
            FPlatformMisc::RequestExitWithStatus(false, 2);
            return;
        }
    }
    StudyTrial = TrialGuid.ToString(EGuidFormats::Digits).ToLower();
    bStudyExitAfterRound = FParse::Param(FCommandLine::Get(), TEXT("SurviveStudyExitAfterRound"));
    const FString Directory = SurvivePaths::SavedDirectory() / TEXT("StudyActions");
    IFileManager::Get().MakeDirectory(*Directory, true);
    // Local recordings have no separate desktop status producer. Avoid probing
    // the file system every quarter second on the game thread in that case.
    bExternalRecorder = !FParse::Param(FCommandLine::Get(), TEXT("SurviveLocalRecording"));
    StudyJournal.Reserve((VisionInbox.IsEmpty() ? FileActions.Num() : 910) + 4);
    StudyLogPath = Directory / (StudyTrial + TEXT(".jsonl"));
    if (!FFileHelper::SaveStringToFile(TEXT(""), *StudyLogPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
        &IFileManager::Get(), FILEWRITE_NoReplaceExisting))
    {
        bStudyLogFailed = true;
        UE_LOG(LogTemp, Error, TEXT("Survive study could not create its external action journal; automation disabled."));
        FPlatformMisc::RequestExit(false);
    }
}
bool ALabGameMode::LogStudy(const TCHAR* Event, int32 Action)
{
    if (StudyMode.IsEmpty() || bStudyLogFailed || StudyLogPath.IsEmpty()) return false;
    // Two session boundaries and at most two window boundaries. Do not
    // format JSON, open files or wait on storage between a tick and its input.
    if (StudyJournal.Num() >= (VisionInbox.IsEmpty() ? FileActions.Num() : 910) + 4)
    {
        bStudyLogFailed = true;
        return false;
    }
    StudyJournal.Add(FStudyEntry{Event, StudyElapsed, StudyWindow, Action});
    return true;
}
bool ALabGameMode::SaveStudy()
{
    bStudyLogFailed = true;
    FString Body;
    Body.Reserve(StudyJournal.Num() * 320);
    for (const FStudyEntry& Entry : StudyJournal)
    {
        TSharedRef<FJsonObject> Row = MakeShared<FJsonObject>();
        Row->SetStringField(TEXT("schema"), TEXT("survive-study-actions-v1"));
        Row->SetStringField(TEXT("trial_id"), StudyTrial);
        Row->SetStringField(TEXT("session_id"), StudySession);
        Row->SetStringField(TEXT("mode"), StudyMode);
        Row->SetStringField(TEXT("event"), Entry.Event);
        Row->SetNumberField(TEXT("elapsed_s"), Entry.Elapsed);
        Row->SetNumberField(TEXT("window"), Entry.Window);
        Row->SetNumberField(TEXT("action"), Entry.Action);
        Row->SetStringField(TEXT("source_kind"), TEXT("owned-engine-study-driver"));
        FString Line;
        const TSharedRef<TJsonWriter<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>> Writer =
            TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&Line);
        if (!FJsonSerializer::Serialize(Row, Writer)) return false;
        Body += Line;
        Body += TEXT("\n");
    }
    if (!VisionInbox.IsEmpty() && !FFileHelper::SaveStringToFile(VisionLog,
        *(StudyLogPath+TEXT(".vision.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
        &IFileManager::Get(),FILEWRITE_NoReplaceExisting)) return false;
    // BeginStudy reserved a fresh trial file. A failed save invalidates the trial.
    if (IFileManager::Get().FileSize(*StudyLogPath) != 0 ||
        !FFileHelper::SaveStringToFile(Body, *StudyLogPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
            &IFileManager::Get(), FILEWRITE_Append)) return false;
    bStudyLogFailed = false;
    return true;
}
// Research runs accept only screen-space requests from an earlier sampled frame.
// A one-slot inbox is published atomically. Normal play never opens it.
void ALabGameMode::ReadVisionAction(ALabPlayerController* PC)
{
    IFileManager& Files=IFileManager::Get();
    if (!Files.FileExists(*VisionInbox)) return;
    uint32 Request[4]={};
    {
        TUniquePtr<FArchive> Input(Files.CreateFileReader(*VisionInbox));
        if (!Input || Input->TotalSize()!=sizeof(Request)) { bStudyLogFailed=true; return; }
        Input->Serialize(Request,sizeof(Request));
        if (Input->IsError()) { bStudyLogFailed=true; return; }
    }
    const uint32 Frame=Request[0], Code=Request[1], X=Request[2], Y=Request[3];
    int32 W=0,H=0;
    PC->GetViewportSize(W,H);
    if (!Files.Delete(*VisionInbox,true) || Frame<=LastObservation || Frame>=GFrameCounter ||
        W!=1280 || H!=720 || X>=640 || Y>=360 ||
        (Code!=0 && Code!=6 && Code!=8 && Code!=9 && Code!=10))
    {
        bStudyLogFailed=true;
        return;
    }
    LastObservation=Frame;
    FVector Goal=FVector::ZeroVector;
    const FVector2D Pixel(2*X+1,2*Y+1);
    bool Aimed=true;
    if (Code==0 || Code==6)
    {
        FHitResult Hit;
        Aimed=PC->GetHitResultAtScreenPosition(Pixel,ECC_Visibility,false,Hit);
        // Direct walks use the same ground fallback as CursorGround. Attack-move still requires a hit.
        if (Code==0 && (!Aimed || !Hit.bBlockingHit)) Aimed=PC->AimAtPixel(Pixel,Goal);
        else if (Aimed) Goal=Hit.ImpactPoint;
    }
    else if (Code!=8) Aimed=PC->AimAtPixel(Pixel,Goal);
    Aimed=Aimed && !Goal.ContainsNaN() && FMath::Abs(Goal.X)<=1300. && FMath::Abs(Goal.Y)<=1300.;
    const int32 GX=Aimed ? FMath::RoundToInt(Goal.X) : 0;
    const int32 GY=Aimed ? FMath::RoundToInt(Goal.Y) : 0;
    VisionLog+=FString::Printf(TEXT("%u,%llu,%d,%u,%u,%u,%d,%d,%d\n"),Frame,
        static_cast<unsigned long long>(GFrameCounter),FMath::RoundToInt(StudyElapsed*60.),Code,X,Y,GX,GY,int32(Aimed));
    if (!Aimed || !LogStudy(TEXT("action_requested"),int32(Code))) return;
    const FVector Target(GX,GY,90.);
    PC->RunStudyAction(int32(Code),&Target);
}

void ALabGameMode::AdvanceStudy()
{
    if (!IsStudyActive() || bStudyEnded || bStudyLogFailed) return;
    for (const auto& Entry : Units)
    {
        ALabCharacter* Unit = Entry.Value;
        auto* PC = Cast<ALabPlayerController>(Entry.Key);
        if (!Unit || !PC || !Unit->IsRoundActive()) return;
        if (bStudyStarted && StudySession != Unit->GetOperatorSessionId()) return;
        StudyElapsed = Unit->GetRoundElapsed();
        if (StudyElapsed <= 0.) return;
        if (!bStudyStarted)
        {
            StudySession = Unit->GetOperatorSessionId();
            if (!LogStudy(TEXT("session_start"))) return;
            bStudyStarted = true;
            if (StudyMode == TEXT("scripted"))
            {
                StudyWindow = 0;
                if (!LogStudy(TEXT("window_start"))) return;
                PC->SetStudyAutomation(true);
            }
        }
        if (!VisionInbox.IsEmpty()) { ReadVisionAction(PC); return; }
        // A late render frame can contain several simulation steps. Dispatch
        // only the first due command on each step, even for overdue actions.
        if (!FileActions.IsValidIndex(StudyActionIndex)) return;
        const auto& Step = FileActions[StudyActionIndex];
        const double Due = Step.AtMs / 1000.;
        if (StudyElapsed + 1.e-9 < Due) return;
        if (!LogStudy(TEXT("action_requested"), Step.Action)) return;
        const FVector Goal(Step.X, Step.Y, 90.);
        PC->RunStudyAction(Step.Action, Step.Aimed ? &Goal : nullptr);
        ++StudyActionIndex;
    }
}

void ALabGameMode::TickStudy()
{
    if (!IsStudyActive()) return;
    if (bStudyLogFailed)
    {
        FPlatformMisc::RequestExitWithStatus(false, 2);
        return;
    }
    if (bStudyEnded)
    {
        if (ExitAfterFeedback>0. && FPlatformTime::Seconds()>=ExitAfterFeedback) FPlatformMisc::RequestExit(false);
        return;
    }
    for (const auto& Entry : Units)
    {
        ALabCharacter* Unit = Entry.Value;
        auto* PC = Cast<ALabPlayerController>(Entry.Key);
        if (!Unit || !PC) continue;
        if (!bStudyStarted)
        {
            if (StudyMode==TEXT("scripted") && Unit->WaitingForReady() && Unit->GetRoundElapsed()>=.75)
            {
                UE_LOG(LogTemp,Display,TEXT("Terrain scripted Ready transition"));
                PC->StartReadyRound();
            }
            return;
        }
        const bool Changed = StudySession != Unit->GetOperatorSessionId();
        if (!Changed && Unit->IsRoundActive()) return;
        if (!Changed) StudyElapsed = Unit->GetRoundElapsed();
        if (StudyWindow >= 0 && !LogStudy(TEXT("window_end"))) return;
        PC->SetStudyAutomation(false);
        if (!LogStudy(Changed ? TEXT("session_changed") : TEXT("session_end"))) return;
        bStudyEnded = true;
        if (!SaveStudy())
        {
            UE_LOG(LogTemp, Error, TEXT("Study journal could not be saved at round end."));
            FPlatformMisc::RequestExitWithStatus(false, 2);
            return;
        }
        if (bStudyExitAfterRound)
        {
            if (StudyMode==TEXT("human")) ExitAfterFeedback=FPlatformTime::Seconds()+2.;
            else FPlatformMisc::RequestExit(false);
        }
        return;
    }
}
void ALabGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (bStudyStarted && !bStudyEnded && LogStudy(TEXT("process_or_world_end")) && !SaveStudy())
        UE_LOG(LogTemp, Error, TEXT("Partial study journal could not be saved."));
    Super::EndPlay(EndPlayReason);
}
FString ALabGameMode::GetStudyControlText() const
{
    if (StudyMode.IsEmpty()) return TEXT("");
    if (bStudyLogFailed) return TEXT("Study recording failed; automated commands stopped");
    if (bStudyEnded) return TEXT("Study ended; returning to Surge");
    return StudyMode == TEXT("human") ? TEXT("Human study | your controls") :
        TEXT("Scripted study | automated commands");
}
void ALabGameMode::PostLogin(APlayerController* NewPlayer)
{
    Super::PostLogin(NewPlayer);
    SpawnUnit(NewPlayer);
}
void ALabGameMode::SpawnUnit(APlayerController* NewPlayer)
{
    auto* PC = Cast<ALabPlayerController>(NewPlayer);
    if (!PC || Units.Num() >= 1) return; // First milestone is one-player practice.
    FVector Start(0, -650, SurviveSim::PawnCenterAboveFloor);
    Start.Y += Units.Num() * 150.f;
    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding;
    if (auto* Unit = GetWorld()->SpawnActor<ALabCharacter>(ASurviveArena::OnFloor(Start), FRotator::ZeroRotator, Params))
    {
        Units.Add(NewPlayer, Unit);
        PC->AssignUnit(Unit);
    }
}
void ALabGameMode::RestartSurviveRound(APlayerController* Player)
{
    if (!Player) return;
    if (auto* Found = Units.Find(Player))
    {
        if (*Found)
        {
            AController* AI = (*Found)->GetController();
            (*Found)->FinishForRestart();
            (*Found)->Destroy();
            if (AI) AI->Destroy();
        }
        Units.Remove(Player);
    }
    SpawnUnit(Player);
}
void ALabGameMode::Logout(AController* Exiting)
{
    if (auto* Found = Units.Find(Exiting))
    {
        if (*Found)
        {
            AController* AI = (*Found)->GetController();
            (*Found)->Destroy();
            if (AI) AI->Destroy();
        }
    }
    Units.Remove(Exiting);
    Super::Logout(Exiting);
}
