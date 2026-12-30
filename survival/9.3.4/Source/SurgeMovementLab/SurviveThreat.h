#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SurviveProfile.h"
#include "SurviveThreat.generated.h"
class ALabCharacter;

UCLASS()
class SURGEMOVEMENTLAB_API ASurviveThreat : public AActor
{
    GENERATED_BODY()
public:
    ASurviveThreat();
    void Initialize(ALabCharacter* InUnit, int32 InId, const FVector& Source, const FVector& Target, bool bInCircle, bool bInAimed,
        SurviveProfile::ESpell Skill=SurviveProfile::ESpell::Anchor,bool Friendly=false);
    void AdvanceSimulation(float DeltaSeconds);
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    void Cancel();
    bool IsExpanded() const;
    FString Key() const;
    double FlownDistance() const { return DistanceTraveled; }
    bool VisibleCharge() const { return !bFriendly && !bFired && LastDrawn==1; }
    bool Fired() const { return bFired; }
    bool PlayerCast() const { return bFriendly; }
    bool IsRootShot() const { return bFriendly && Spell==SurviveProfile::ESpell::Anchor; }
    bool IsBomb() const { return !bFriendly && Spell==SurviveProfile::ESpell::Bolt; }
    // Shared with the director. Indices 0,1,2. Times are measured from the first tell.
    static FVector BombPoint(const FVector& Source,const FVector& Target,int32 Index);
    static double BombTime(const FVector& Source,const FVector& Target,int32 Index);
    static float BombRadius(int32 Index);
    // A shadow can cross a player or wall. Only a landing resolves contact.
    static bool SampleArc(const FVector& Source,const FVector& Target,int32 Index,
                          double Age,FVector& Shadow,float& Lift);
    float BombLift() const { return ArcLift; }
    int32 LandingIndex() const { return Leg + 1; }
    FVector DisplayCenter() const;
    FVector Heading() const { return Direction; }
    SurviveProfile::ESpell SpellKind() const { return Spell; }
    float WarningProgress() const;
    bool Circle() const { return bCircle; }
    float CueRadius() const { return Radius; }
    void SetCueDrawn(bool Drawn, const FVector2D& Pixel = FVector2D::ZeroVector, uint8 CueType=0);
    bool UpcomingLanding(FVector& Point,float& GroundRadius,double& Remaining) const;
protected:
    UPROPERTY(Replicated) bool bCircle = false;
    UPROPERTY(Replicated) bool bAimed = false;
    UPROPERTY(Replicated) bool bFired = false;
    UPROPERTY(Replicated) FVector Goal = FVector::ZeroVector;
    UPROPERTY(Replicated) float Radius = 24.f;
private:
    UPROPERTY() TObjectPtr<ALabCharacter> Unit;
    int32 ThreatId = 0;
    uint8 LastDrawn = 0;
    uint8 LastCueType = 0;
    SurviveProfile::ESpell Spell=SurviveProfile::ESpell::Anchor;
    bool bFriendly=false, bResolved=false;
    FVector Victim() const;
    double WallFraction(FVector From,FVector To) const;
    float TravelRange = 0.f;
    int32 Leg = 0;
    int32 LastOverflight = -1;
    float ArcLift = 0.f;
    void TickBomb(double Age);
    void ShowBurst(bool Rupture) const;
    FVector Direction = FVector::ZeroVector;
    FVector LaunchSource = FVector::ZeroVector;
    FVector PreviousUnitLocation = FVector::ZeroVector;
    double CreatedSeconds = 0;
    float WarningSeconds = .3f;
    float Speed = 1200.f;
    float DistanceTraveled = 0.f;
    double NearestClearance = 0.;
    bool bClearanceValid = false;
    FString BaselineThreat = TEXT("unknown");
    void Record(const FString& Event);
    void Hit();
};
