#include "SurviveThreat.h"
#include "LabCharacter.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "SurviveProfile.h"
#include "SurviveSim.h"
#include "SurviveArena.h"
#include "SurviveHUD.h"
#include "LabPlayerController.h"

ASurviveThreat::ASurviveThreat()
{
    PrimaryActorTick.bCanEverTick = false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
    bReplicates = true;
    SetReplicateMovement(true);
    SetNetUpdateFrequency(30.f);
    // The HUD draws each shape from this actor's simulation position.
}
void ASurviveThreat::Initialize(ALabCharacter* InUnit, int32 InId, const FVector& Source, const FVector& Target, bool bInCircle, bool bInAimed, SurviveProfile::ESpell Skill,bool Friendly)
{
    Spell=Skill;
    bFriendly=Friendly;
    Unit = InUnit;
    ThreatId = InId;
    Goal = Target;
    LaunchSource = bInCircle ? Target : Source;
    bCircle = bInCircle;
    bAimed = bInAimed;
    const auto& Spec = bFriendly ? SurviveProfile::Spells[uint8(Spell)] : SurviveProfile::EnemySpells[uint8(Spell)];
    Radius = Spec.Radius;
    Speed = Spec.Speed;
    WarningSeconds = Spec.Delay;
    TravelRange = Spec.Range;
    if (!bFriendly && !bCircle) WarningSeconds += SurviveProfile::TellSeconds;
    Direction = (Target - Source).GetSafeNormal2D();
    if (Direction.IsNearlyZero()) Direction = FVector(1, 0, 0);
    CreatedSeconds = Unit->GetRoundElapsed();
    PreviousUnitLocation = Victim();
    const float CombinedRadius = Radius + SurviveProfile::HitRadius;
    if (bCircle) BaselineThreat = FVector::DistSquared2D(Goal, PreviousUnitLocation) <= FMath::Square(CombinedRadius) ? TEXT("yes") : TEXT("no");
    else if (IsBomb())
    {
        // Would the stationary player have been hit? Airborne legs are harmless.
        BaselineThreat=TEXT("no");
        for (int32 Index=0; Index<3; ++Index)
        {
            const FVector Point=BombPoint(LaunchSource,Goal,Index);
            const bool Stop=Index==2 || !ASurviveArena::IsWalkable(Point,0.f);
            const float Threshold=BombRadius(Stop ? 2 : Index)+SurviveProfile::HitRadius;
            if (FVector::Dist2D(Point,PreviousUnitLocation)<=Threshold)
            {
                BaselineThreat=TEXT("yes");
                break;
            }
            if (Stop) break;
        }
    }
    else
    {
        const FVector End = Source + Direction * TravelRange;
        const FVector Clipped=FMath::Lerp(Source,End,WallFraction(Source,End));
        const FVector Closest = FMath::ClosestPointOnSegment(PreviousUnitLocation, Source, Clipped);
        BaselineThreat = FVector::DistSquared2D(Closest, PreviousUnitLocation) <= FMath::Square(CombinedRadius) ? TEXT("yes") : TEXT("no");
    }
    Record(TEXT("threat_warning"));
}
void ASurviveThreat::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ASurviveThreat, bCircle);
    DOREPLIFETIME(ASurviveThreat, bAimed);
    DOREPLIFETIME(ASurviveThreat, bFired);
    DOREPLIFETIME(ASurviveThreat, Goal);
    DOREPLIFETIME(ASurviveThreat, Radius);
}
bool ASurviveThreat::IsExpanded() const { return Unit && Unit->IsSpillway(); }
FString ASurviveThreat::Key() const
{
    return FString::Printf(TEXT("%s%s.%d"),bFriendly?TEXT("cast."):TEXT(""),SurviveProfile::Spells[uint8(Spell)].Name,ThreatId);
}
FVector ASurviveThreat::Victim() const { return bFriendly ? Unit->DronePosition() : Unit->GetActorLocation(); }
float ASurviveThreat::WarningProgress() const
{
    if (WarningSeconds<=0.f) return 1.f;
    return FMath::Clamp(float((Unit->GetRoundElapsed() - CreatedSeconds) / WarningSeconds), 0.f, 1.f);
}
FVector ASurviveThreat::DisplayCenter() const
{
    FVector P=GetActorLocation();
    if (Unit) P.Z=ASurviveArena::OnFloor(P).Z-SurviveSim::PawnCenterAboveFloor+(bCircle?4.:68.);
    return P;
}
double ASurviveThreat::WallFraction(FVector From,FVector To) const
{
    if (Spell!=SurviveProfile::ESpell::Anchor) return 1.;
    return SurviveSim::WallContact({From.X,From.Y},{To.X,To.Y},0.,ASurviveArena::RoundLayout());
}

FVector ASurviveThreat::BombPoint(const FVector& Source,const FVector& Target,int32 Index)
{
    const auto& Spec=SurviveProfile::EnemySpells[uint8(SurviveProfile::ESpell::Bolt)];
    const double First=FMath::Min(double(Spec.Range),FVector::Dist2D(Source,Target));
    // Local arc calibration. The two hops add 40% and 24% of the first throw.
    const double Scale=Index==0 ? 1. : Index==1 ? 1.4 : 1.64;
    return ASurviveArena::OnFloor(Source+(Target-Source).GetSafeNormal2D()*(Scale*First));
}

double ASurviveThreat::BombTime(const FVector& Source,const FVector& Target,int32 Index)
{
    const auto& Spec=SurviveProfile::EnemySpells[uint8(SurviveProfile::ESpell::Bolt)];
    const double First=FMath::Min(double(Spec.Range),FVector::Dist2D(Source,Target));
    return SurviveProfile::TellSeconds+Spec.Delay+First/Spec.Speed+.495*Index;
}

float ASurviveThreat::BombRadius(int32 Index)
{
    return Index==2 ? 240.f : SurviveProfile::EnemySpells[uint8(SurviveProfile::ESpell::Bolt)].Radius;
}

void ASurviveThreat::ShowBurst(bool Rupture) const
{
    if (ALabPlayerController* PC=Cast<ALabPlayerController>(GetWorld()->GetFirstPlayerController()); PC && PC->GetUnit()==Unit.Get())
        if (ASurviveHUD* HUD=Cast<ASurviveHUD>(PC->GetHUD()))
            HUD->Burst(ASurviveArena::OnFloor(GetActorLocation()),Radius,Rupture);
}

bool ASurviveThreat::SampleArc(const FVector& Source,const FVector& Target,int32 Index,
                              double Age,FVector& Shadow,float& Lift)
{
    const double Due=BombTime(Source,Target,Index);
    const double Start=Index==0 ? SurviveProfile::TellSeconds+SurviveProfile::EnemySpells[uint8(SurviveProfile::ESpell::Bolt)].Delay
                                : BombTime(Source,Target,Index-1);
    if (Age<Start || Age>=Due) return false;
    const FVector From=Index==0 ? Source : BombPoint(Source,Target,Index-1);
    const double Alpha=(Age-Start)/(Due-Start);
    Shadow=ASurviveArena::OnFloor(FMath::Lerp(From,BombPoint(Source,Target,Index),Alpha));
    const double Peak=Index==0 ? 180. : Index==1 ? 112. : 70.;
    Lift=float(4.*Peak*Alpha*(1.-Alpha));
    return true;
}

void ASurviveThreat::TickBomb(double Age)
{
    // Deadlines use absolute simulation age. A hitch cannot skip a landing or add
    // a tick of idle time to each hop. Like Rupture, sample on the first due tick.
    while (Leg<3)
    {
        const FVector Point=BombPoint(LaunchSource,Goal,Leg);
        const double Due=BombTime(LaunchSource,Goal,Leg);
        FVector Shadow;
        if (SampleArc(LaunchSource,Goal,Leg,Age,Shadow,ArcLift))
        {
            SetActorLocation(Shadow);
            const double Distance=FVector::Dist2D(Shadow,Victim());
            if (LastOverflight!=Leg && ArcLift>0.f && Distance<=SurviveProfile::HitRadius)
            {
                LastOverflight=Leg;
                Unit->RecordEvent(TEXT("arc_over_player"),TEXT("airborne"),Key(),Leg+1,Age,ArcLift,Distance,
                    LaunchSource,FVector::ZeroVector,Shadow);
            }
            return;
        }
        if (Age<Due) return;
        SetActorLocation(Point);
        ArcLift=0.f;
        const FVector Player=Victim();
        const double Distance=FVector::Dist2D(Point,Player);
        if (!std::isfinite(Distance)) { Cancel(); return; }
        const bool Terrain=!ASurviveArena::IsWalkable(Point,0.f);
        const bool Forced=Leg==2 || Terrain;
        const float LandingRadius=BombRadius(Forced ? 2 : Leg);
        const double Gap=Distance-(LandingRadius+SurviveProfile::HitRadius);
        const TCHAR* Reason=Terrain ? TEXT("terrain") : Leg==2 ? TEXT("final") :
            Gap<=0. ? TEXT("contact") : TEXT("clear");
        Unit->RecordEvent(TEXT("bomb_landing"),Reason,Key(),Leg+1,Due,LandingRadius,Distance,
            LaunchSource,FVector::ZeroVector,Point,Gap,true,BaselineThreat);
        if (!Forced && Gap>0.)
        {
            Unit->RecordEvent(TEXT("bomb_bounce"),Reason,Key(),Leg+1,Due,LandingRadius,Distance,
                LaunchSource,FVector::ZeroVector,Point,Gap,true,BaselineThreat);
            if (ALabPlayerController* PC=Cast<ALabPlayerController>(GetWorld()->GetFirstPlayerController()); PC && PC->GetUnit()==Unit.Get())
                if (ASurviveHUD* HUD=Cast<ASurviveHUD>(PC->GetHUD()))
                    HUD->Bounce(Point);
            ++Leg;
            continue;
        }
        // A successful trigger, a terrain landing or the third landing detonates
        // exactly once. Only the explosion is recorded in the contact witness.
        Radius=BombRadius(2);
        const double Combined=Radius+SurviveProfile::HitRadius;
        NearestClearance=Distance-Combined;
        bClearanceValid=true;
        Unit->RecordEvent(TEXT("bomb_explode"),Reason,Key(),Leg+1,Due,Radius,Distance,
            LaunchSource,FVector::ZeroVector,Point,NearestClearance,true,BaselineThreat);
        Unit->TraceContact(Key(),Point,Point,Player,Player,Combined,NearestClearance,false);
        ShowBurst(false);
        if (NearestClearance<=0.) Hit();
        else { bResolved=true; Record(TEXT("threat_expired")); Destroy(); }
        return;
    }
}

bool ASurviveThreat::UpcomingLanding(FVector& Point,float& GroundRadius,double& Remaining) const
{
    if (!Unit || !IsBomb() || !bFired || bResolved || Leg>=3) return false;
    Point=BombPoint(LaunchSource,Goal,Leg);
    GroundRadius=BombRadius(Leg==2 || !ASurviveArena::IsWalkable(Point,0.f) ? 2 : Leg);
    Remaining=BombTime(LaunchSource,Goal,Leg)-(Unit->GetRoundElapsed()-CreatedSeconds);
    return Remaining>=0.;
}

void ASurviveThreat::SetCueDrawn(bool Drawn, const FVector2D& Pixel, uint8 CueType)
{
    if (bFriendly) return;
    const uint8 Stage = Drawn ? (bFired ? 2 : 1) : 0;
    if (!Drawn) CueType=0;
    if ((Stage == LastDrawn && LastCueType == CueType) || !Unit || !Unit->IsRoundActive()) return;
    LastDrawn = Stage;
    LastCueType = CueType;
    Unit->RecordEvent(TEXT("cue_view"), Stage == 2 ? TEXT("flight") : Stage == 1 ? TEXT("warning") : TEXT("hidden"),
        Key(), Pixel.X, Pixel.Y, CueType, 0., FVector::ZeroVector, FVector::ZeroVector, GetActorLocation());
}

void ASurviveThreat::Record(const FString& Event)
{
    if (bFriendly) {
        Unit->RecordEvent(TEXT("cast_")+Event.Mid(7),SurviveProfile::Spells[uint8(Spell)].Name,Key(),
            Goal.X,Goal.Y,Radius,bCircle?WarningSeconds:Speed,LaunchSource,Direction*Speed,GetActorLocation(),
            NearestClearance,bClearanceValid,BaselineThreat);
        return;
    }
    if (Unit) Unit->RecordEvent(Event, FString::Printf(TEXT("%s_%s"), bCircle ? TEXT("circle") : TEXT("projectile"),
        bAimed ? TEXT("aimed") : TEXT("random")), Key(), Goal.X, Goal.Y, Radius, bCircle ? WarningSeconds : Speed,
        LaunchSource, bCircle ? FVector::ZeroVector : Direction * Speed, GetActorLocation(), NearestClearance, bClearanceValid, BaselineThreat);
}
void ASurviveThreat::Cancel() { if (!bResolved && !IsActorBeingDestroyed()) { Record(TEXT("threat_cancelled")); Destroy(); } }
void ASurviveThreat::Hit()
{
    bResolved=true;
    if (!bFriendly && Unit && Unit->ConsumeShield(Key()))
    {
        Record(TEXT("threat_shielded"));
        Destroy();
        return;
    }
    Record(TEXT("threat_hit"));
    if (IsRootShot()) { Unit->RegisterTag(20); Unit->RootDummy(); }
    else if (bFriendly) Unit->RegisterTag(Spell==SurviveProfile::ESpell::Bolt ? 10 : 1);
    else if (Unit) Unit->RegisterHit();
    Destroy();
}
void ASurviveThreat::AdvanceSimulation(float DeltaSeconds)
{
    if (!HasAuthority()) return;
    if (!Unit || !Unit->CanPlay()) { Destroy(); return; }
    const double Age = Unit->GetRoundElapsed() - CreatedSeconds;
    if (Age + 1.e-9 < WarningSeconds)
    {
        PreviousUnitLocation = Victim();
        return;
    }
    if (!bFired)
    {
        bFired = true;
        Record(TEXT("threat_fire"));
        if (!bCircle && !IsBomb())
        {
            PreviousUnitLocation = Victim();
            return;
        }
    }
    if (IsBomb()) { TickBomb(Age); return; }
    const FVector CurrentUnit = Victim();
    const float CombinedRadius = Radius + SurviveProfile::HitRadius;
    if (bCircle)
    {
        if (!bFriendly) ShowBurst(true);
        NearestClearance = FVector::Dist2D(CurrentUnit, GetActorLocation()) - CombinedRadius;
        bClearanceValid = true;
        Unit->TraceContact(Key(),GetActorLocation(),GetActorLocation(),CurrentUnit,CurrentUnit,
            CombinedRadius,NearestClearance,false);
        if (NearestClearance<=0.) Hit();
        else { Record(TEXT("threat_expired")); Destroy(); }
        return;
    }
    const FVector Before = GetActorLocation();
    const float Step = FMath::Min(Speed * DeltaSeconds, TravelRange - DistanceTraveled);
    const FVector After = Before + Direction * Step;
    // Hooks stop at the terrain centerline. Bolts cross terrain.
    const double Fraction=WallFraction(Before,After);
    const FVector SegmentEnd = FMath::Lerp(Before,After,Fraction);
    // Relative swept segment catches crossing motion between simulation samples.
    const FVector UnitBefore = PreviousUnitLocation;
    const float StepFraction = Speed * DeltaSeconds > SMALL_NUMBER ? Step / (Speed * DeltaSeconds) : 0.f;
    const FVector UnitEnd = FMath::Lerp(UnitBefore, CurrentUnit, StepFraction * Fraction);
    const double Clearance = SurviveSim::RelativeClearance({Before.X, Before.Y}, {SegmentEnd.X, SegmentEnd.Y},
        {UnitBefore.X, UnitBefore.Y}, {UnitEnd.X, UnitEnd.Y}, CombinedRadius);
    if (!std::isfinite(Clearance))
    {
        bClearanceValid = false;
        BaselineThreat = TEXT("unknown");
        UE_LOG(LogTemp, Error, TEXT("Invalid Survive collision geometry; threat cancelled without a hit verdict."));
        Cancel();
        return;
    }
    NearestClearance = bClearanceValid ? FMath::Min(NearestClearance, Clearance) : Clearance;
    bClearanceValid = true;
    DistanceTraveled += FVector::Dist2D(Before, SegmentEnd);
    SetActorLocation(SegmentEnd);
    if (Clearance <= 0.)
    {
        Unit->TraceContact(Key(),Before,SegmentEnd,UnitBefore,UnitEnd,CombinedRadius,Clearance,false);
        Hit(); return;
    }
    PreviousUnitLocation = CurrentUnit;
    if (Fraction<1.) {
        if (Unit->HasSight(Before) || Unit->HasSight(SegmentEnd-Direction*3.))
            Unit->ShowWallImpact(SegmentEnd);
        Record(TEXT("threat_blocked")); Destroy();
    }
    else if (DistanceTraveled >= TravelRange - .01f)
    {
        Record(TEXT("threat_expired"));
        Destroy();
    }
}
