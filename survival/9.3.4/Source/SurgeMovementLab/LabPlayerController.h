#pragma once
#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Engine/NetSerialization.h"
#include "LabPlayerController.generated.h"
class ALabCharacter;
struct FSurviveCursor;
UCLASS()
class SURGEMOVEMENTLAB_API ALabPlayerController : public APlayerController
{
    GENERATED_BODY()
public:
    ALabPlayerController();
    virtual void BeginPlay() override;
    virtual void SetupInputComponent() override;
    bool SampleDecisionView();
    void MarkDecision(const TCHAR* Origin,int32 Kind=-1,const FVector* Goal=nullptr);
    virtual bool InputKey(const FInputKeyEventArgs& Params) override;
    virtual void PostProcessInput(const float DeltaTime,const bool bGamePaused) override;
    virtual void PlayerTick(float DeltaTime) override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    void AssignUnit(ALabCharacter* InUnit);
    ALabCharacter* GetUnit() const { return Unit; }
    // Trial scripts use the gameplay handlers directly, without generating input events.
    void SetStudyAutomation(bool bEnabled);
    bool AimAtPixel(const FVector2D& Pixel, FVector& Point) const;
    void RunStudyAction(int32 Action, const FVector* Goal);
    void StopSurgeRecording();
    void StartReadyRound();
    bool AttackMoveArmed() const { return bAttackMoveArmed; }
protected:
    UPROPERTY(ReplicatedUsing=OnRep_Unit) TObjectPtr<ALabCharacter> Unit;
    UFUNCTION() void OnRep_Unit();
    UFUNCTION(Server, Reliable) void ServerCommand(FVector_NetQuantize Destination, bool bStop);
    UFUNCTION(Server, Reliable) void ServerAbility(uint8 Ability, FVector_NetQuantize Destination);
private:
    // Lab input cadence; this is not a claim about League's command rate.
    static constexpr double HeldMoveIntervalSeconds = 1. / 30.;
    static constexpr double UnchangedGoalRetrySeconds = .15;
    static constexpr float HeldGoalToleranceCm = 5.f;
    double LastCommandSeconds = -1.;
    double NextHeldUpdateSeconds = 0.;
    double LastCursorCommandSeconds = -1.;
    bool bMoveHeld = false;
    bool bStudyAutomation = false;
    bool bHasLastCursorGoal = false;
    FVector LastCursorGoal = FVector::ZeroVector;
    FDelegateHandle ApplicationActivationHandle;
    void BindApplicationActivation();
    void HandleApplicationActivationChanged(bool bIsActive);
    void ClickMove();
    bool CursorGround(FVector& Point, bool bWalk) const;
    bool bAttackMoveArmed = false;
    void ArmAttackMove();
    void AttackAtCursor();
    void ReleaseMove();
    void SendCursorMove(bool bForce);
    FSurviveCursor SampleCursor(bool bFocused,const FVector* Goal) const;
    bool HasMovementInputFocus() const;
    void Stop();
    void Dash();
    void Shield();
    void Anchor();
    void Bolt();
    void AbilityAtCursor(uint8 Ability);
};
