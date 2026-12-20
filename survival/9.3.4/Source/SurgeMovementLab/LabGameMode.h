#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "SurviveRecorderStatus.h"
#include "SurviveStudyActions.h"
#include "LabGameMode.generated.h"
UCLASS()
class SURGEMOVEMENTLAB_API ALabGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ALabGameMode();
    virtual void PostLogin(APlayerController* NewPlayer) override;
    virtual void Logout(AController* Exiting) override;
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    void RestartSurviveRound(APlayerController* Player);
    // Called by the active character once per simulation step before movement.
    void AdvanceStudy();
    bool IsStudyActive() const { return !StudyMode.IsEmpty(); }
    FString GetStudyControlText() const;
    FString GetRecorderText() const { return RecorderDisplay.Text(); }
    bool CanStopRecorder() const { return IsStudyActive() && RecorderDisplay.CanStop(); }
    void StopRecorder() { if (IsStudyActive()) RecorderDisplay.RequestStop(StudyTrial); }
private:
    FSurviveRecorderDisplay RecorderDisplay;
    void SpawnUnit(APlayerController* Player);
    int32 OffscreenCaptureMs = -1;
    FString StudyMode;
    FString StudyTrial;
    FString StudyLogPath;
    FString VisionInbox;
    FString VisionLog;
    uint32 LastObservation = 0;
    void ReadVisionAction(class ALabPlayerController* PC);
    FString StudySession;
    // All event names are static literals. Session and trial are fixed for the journal.
    struct FStudyEntry
    {
        const TCHAR* Event;
        double Elapsed;
        int32 Window;
        int32 Action;
    };
    TArray<FStudyEntry> StudyJournal;
    bool bExternalRecorder = false;
    bool SaveStudy();
    TArray<SurviveStudyActions::Step> FileActions;
    double StudyElapsed = 0.;
    int32 StudyActionIndex = 0;
    int32 StudyWindow = -1;
    bool bStudyStarted = false;
    bool bStudyEnded = false;
    bool bStudyLogFailed = false;
    double ExitAfterFeedback=-1.;
    bool bStudyExitAfterRound = false;
    void BeginStudy();
    void TickStudy();
    bool LogStudy(const TCHAR* Event, int32 Action = -1);
    UPROPERTY() TMap<TObjectPtr<AController>, TObjectPtr<class ALabCharacter>> Units;
};
