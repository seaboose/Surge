#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SurviveProfile.h"
#include "SurviveAttackDirector.generated.h"
class ALabCharacter;
class ASurviveThreat;

struct FSpillwayWindow
{
    TWeakObjectPtr<ASurviveThreat> Actor;
    FVector Source, Velocity;
    double Fire=0., End=0., Radius=0.;
};

struct FSurviveAttackDescriptor
{
    double ScheduledSeconds = 0;
    bool bAimed = false;
    bool bLane = false;
    SurviveProfile::ESpell Spell = SurviveProfile::ESpell::Anchor;
    FVector Source;
    FVector RandomTarget;
};

// One authority-owned, seedable threat schedule per unit. No hidden tracking.
UCLASS()
class SURGEMOVEMENTLAB_API ASurviveAttackDirector : public AActor
{
    GENERATED_BODY()
public:
    ASurviveAttackDirector();
    void Initialize(ALabCharacter* InUnit, int32 InSeed);
    void CancelThreats();
    bool CastPlayerSpell(SurviveProfile::ESpell Spell,FVector From,FVector To,int32 Id);
    static TArray<FSurviveAttackDescriptor> BuildSchedule(int32 Seed, const SurviveProfile::FPace& Difficulty);
    void AdvanceSimulation(float DeltaSeconds);
private:
    UPROPERTY() TObjectPtr<ALabCharacter> Unit;
    TArray<FSurviveAttackDescriptor> Schedule;
    int32 ThreatSequence = 0;
    TArray<TWeakObjectPtr<ASurviveThreat>> ActiveThreats;
    TArray<FSpillwayWindow> Windows;
    void TryCrossing(const FSurviveAttackDescriptor& Attack);
};
