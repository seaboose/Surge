#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "SurviveProfile.h"
#include "SpillwayArt.h"
#include "SurviveAsyncWriter.h"
#include "SurvivalClock.h"
#include "DecisionTrace.h"
#include "DashLink.h"
#include "LabCharacter.generated.h"

UCLASS()
class SURGEMOVEMENTLAB_API ALabCharacter : public ACharacter
{
    GENERATED_BODY()
public:
    ALabCharacter();
    FDecisionTrace Decision;
    void SubmitDecisionHUD(bool bFocus)
    {
        Decision.Complete(ServerTick,GetRoundElapsed(),GetDashCooldown(),float(ShieldCooldown()),bFocus);
    }
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    // Trusted game policy; telemetry never learns its speed limit from a client.
    static constexpr float PolicySpeed = SurviveProfile::WalkSpeed;
    bool TryAbility(uint8 Ability, const FVector& Destination);
    bool IsRoundActive() const { return bCaptureStarted && !bRoundEnded; }
    bool WaitingForReady() const { return bWaitingForReady; }
    bool CanPlay() const { return IsRoundActive() || bWaitingForReady; }
    void LeaveWarmup() { bWaitingForReady = false; }
    bool IsDashing() const { return bDashing; }
    bool MoveToGoal(const FVector& Goal);
    void StopWalking();
    int32 GetHits() const { return Hits; }
    const SurviveProfile::FDrill* GetDrill() const { return Drill; }
    bool IsSpillway() const { return Drill != nullptr; }
    int32 Lives() const { return FMath::Max(0,SurviveProfile::SurvivalLives-Hits); }
    FVector DashOrigin() const { return DashStart; }
    double AutoRange() const { return 450.; }
    double QLeft() const { return FMath::Max(0.,BoltReady-GetRoundElapsed()); }
    double RLeft() const { return FMath::Max(0.,AnchorReady-GetRoundElapsed()); }
    double ShieldLeft() const { return FMath::Max(0.,ShieldEnd-GetRoundElapsed()); }
    double ShieldCooldown() const { return FMath::Max(0.,ShieldReady-GetRoundElapsed()); }
    double ShieldFeedback() const { return FMath::Clamp(1.-(GetRoundElapsed()-LastBlock)/.55,0.,1.); }
    double RootLeft() const { return FMath::Max(0.,RootUntil-GetRoundElapsed()); }
    bool ConsumeShield(const FString& Key);
    void RootDummy();
    void AttackMove(const FVector& Goal, bool FollowDummy = false);
    void CancelAttackOrder();
    static constexpr float PlayerSightRadius = 850.f;
    bool HasSight(const FVector& Point) const;
    FVector DronePosition() const;
    int32 Tags = 0;
    void RegisterTag(int32 Damage=1);
    int32 TotalDamage = 0;
    bool HasAttackOrb() const { return OrbAttack != 0; }
    const FVector& AttackOrbPosition() const { return OrbPosition; }
    double TagFeedback() const { return FMath::Clamp(1.-(GetRoundElapsed()-LastTagTime)/.85,0.,1.); }
    void ShowWallImpact(FVector Point) { WallImpact=Point; WallImpactTime=GetRoundElapsed(); }
    bool RecentWallImpact(FVector& Point) const { Point=WallImpact; return GetRoundElapsed()-WallImpactTime < .65; }
    bool TagWindup() const { return AttackEnd >= 0.; }
    const FString& GetOperatorSessionId() const { return Session; }
    void FinishForRestart() { FinishRound(TEXT("restart")); }
    double GetRoundElapsed() const;
    double GetRecordingClock() const { return FPlatformTime::Seconds() - MonotonicStartSeconds; }
    float GetDashCooldown() const;
    void RegisterHit();
    double LastHitAt=-10.;
    float HitFeedback() const { return float(FMath::Clamp(1.-(FPlatformTime::Seconds()-LastHitAt)/.65,0.,1.)); }
    TArray<FString> ImpactRows;
    void TraceContact(const FString& Key,FVector P,FVector Q,FVector A,FVector B,double Radius,
                      double Clearance,bool Avoid);
    void SaveContacts();
    void RecordEvent(const FString& Event, const FString& Detail = TEXT(""), const FString& RelatedId = TEXT(""),
        double A = 0, double B = 0, double C = 0, double D = 0,
        const FVector& Source = FVector::ZeroVector, const FVector& Velocity = FVector::ZeroVector,
        const FVector& ThreatLocation = FVector::ZeroVector, double Clearance = 0., bool bClearanceValid = false,
        const FString& BaselineThreat = TEXT("unknown"));
private:
    SpillwayArt::FRunner Runner;
    FString Session;
    FString CapturePath;
    TUniquePtr<FSurviveAsyncWriter> AsyncWriter;
    double AttackEnd = -1., AttackReady = 0.;
    bool bAttackMove = false;
    bool bFollowDummy = false;
    bool bRecoveringRange = false;
    double NextChaseUpdate = 0.;
    bool bWaitingForReady = false;
    TOptional<FVector> QueuedMove;
    int32 AttackNumber = 0, OrbAttack = 0;
    FVector OrbPosition = FVector::ZeroVector;
    double LastTagTime = -10., WallImpactTime = -10.;
    FVector WallImpact = FVector::ZeroVector;
    bool CanTag(const FVector& Target) const;
    void TickSpillway();
    bool TryTerrainAbility(uint8 Ability,const FVector& Destination);
    double FinishedAt = -1.;
    double BoltReady=0., AnchorReady=0., ShieldReady=0., ShieldEnd=-1., LastBlock=-10.;
    FString ShieldId;
    void FinishShield(const FString& Reason);
    FRandomStream DummyStream;
    FVector DummyFrom = FVector(100,-200,90), DummyTo = FVector(100,-200,90);
    double DummyDepart=0., DummyArrive=0., DummyNext=0., RootUntil=-1., DummyPaused=0.;
    int32 DummyLeg=0;
    double DummyClock() const { return GetRoundElapsed()-DummyPaused+RootLeft(); }
    void AdvanceDummy();
    FSurvivalClock SimulationClock;
    bool bScriptedSteps = false;
    void AdvanceSimulation();
    double MonotonicStartSeconds = 0;
    uint64 ServerTick = 0;
    float LastDeltaSeconds = 0;
    int32 RunSeed = SurviveProfile::DefaultSeed;
    const SurviveProfile::FDrill* Drill = nullptr;
    int32 Sequence = 0;
    int64 WrittenBytes = 0;
    bool bCaptureFailed = false;
    bool bCaptureLimitReached = false;
    bool bCaptureStarted = false;
    bool bRoundEnded = false;
    bool bFinishingRound = false;
    bool bDashing = false;
    int32 AbilitySequence = 0;
    FDashLink DashLink;
    bool ResolveDash(const FString& Id,const FVector& Destination,bool bApproved);
    int32 Hits = 0;
    double NextDashSeconds = 0;
    double DashStartSeconds = 0;
    float DashDistance = 0;
    TArray<FVector> WalkPath;
    int32 WalkPathIndex = 0;
    FVector DashStart = FVector::ZeroVector;
    FVector DashDirection = FVector::ZeroVector;
    FString DashActivation;
    UPROPERTY() TObjectPtr<class ASurviveAttackDirector> Director;
    void StartCapture();
    void Sample();
    void FinishRound(const FString& Reason);
    void EndDash();
    void TickWalking(float DeltaSeconds);
};
