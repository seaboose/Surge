#include "SurviveAttackDirector.h"
#include "LabCharacter.h"
#include "SurviveThreat.h"
#include "SurviveArena.h"
#include "Engine/World.h"
#include "SurviveProfile.h"

ASurviveAttackDirector::ASurviveAttackDirector()
{
    PrimaryActorTick.bCanEverTick = false;
}
void ASurviveAttackDirector::Initialize(ALabCharacter* InUnit, int32 InSeed)
{
    check(HasAuthority());
    Unit = InUnit;
    Schedule = BuildSchedule(InSeed, *Unit->GetDrill()->Pace);
}
// The pressure stream proposes non-tracking crossings independently of primary casts.
// Candidate IDs survive rejection, keeping a stabilizing change from shifting later draws.
TArray<FSurviveAttackDescriptor> ASurviveAttackDirector::BuildSchedule(int32 Seed, const SurviveProfile::FPace& Difficulty)
{
    TArray<FSurviveAttackDescriptor> Result;
    const double Chance=Difficulty.AttackChance;
    FRandomStream Timing(Seed ^ 0x154ad9), Spells(Seed ^ 0x223bf), Aim(Seed ^ 0x75e349);
    FRandomStream Lanes(Seed ^ 0x595272), Layout(Seed ^ 0x4dc21);
    const auto Gap=SurviveProfile::CrossingGap(Chance);
    const double Intensity=-FMath::Loge(1.-Chance);
    FRandomStream Pulse(Seed ^ 0x411a2b), Variety(Seed ^ 0x14107);
    double Primary=1.6, Crossing=1.6;
    // Seeded changes of pace. The phase varies by round, and shot timings remain independent.
    const double Phase=Pulse.FRand()*2.*PI;
    auto Pace=[&](double At) {
        return SurviveProfile::EnemySpacing(At)*(1.17-.30*At/60.)*(1.+.28*FMath::Sin(At*.52+Phase));
    };
    auto NextMain=[&]() { Primary+=Pace(Primary)*(.8+FMath::Sqrt(-FMath::Loge(1.-Timing.FRand())/Intensity)); };
    auto NextLane=[&]() { Crossing+=Pace(Crossing)*(Gap.X+Lanes.FRand()*(Gap.Y-Gap.X)); };
    NextMain(); NextLane();
    for (;;)
    {
        const bool Lane=Crossing<Primary;
        const double Time=Lane?Crossing:Primary;
        if (Time>=SurviveProfile::RoundSeconds-2.15) break;
        auto& A=Result.AddDefaulted_GetRef();
        A.ScheduledSeconds=Time;
        A.Spell=SurviveProfile::ESpell(Lane ? Variety.RandRange(0,2) : Spells.RandRange(0,2));
        A.bAimed=!Lane && Aim.FRand()<SurviveProfile::DirectAimChance;
        A.bLane=Lane;
        const double Angle=Layout.FRandRange(0.f,2.f*PI);
        const double Distance=A.bAimed?Layout.FRandRange(765.f,840.f):Layout.FRandRange(620.f,810.f);
        A.Source=FVector(FMath::Cos(Angle)*Distance,FMath::Sin(Angle)*Distance,0);
        // A crossing is offset from the current position once, then committed.
        // No correction during the warning, cast, flight or bounces.
        const float OffsetAngle=Layout.FRandRange(0.f,2.f*PI);
        const double Offset=Layout.FRandRange(185.f,540.f);
        A.RandomTarget=FVector(FMath::Cos(OffsetAngle)*Offset,FMath::Sin(OffsetAngle)*Offset,0.);
        if (Lane) NextLane(); else NextMain();
    }
    return Result;
}

// The hypothetical walker waits 180 ms then travels along a clear ray at base speed.
// Check continuous relative motion before AND after that transition. This is an
// admission test, never a guarantee about a player's next command or an active dash.
static int32 WalkingExit(const FVector& Start,double Now,const TArray<FSpillwayWindow>& Added,
                         const TArray<FSpillwayWindow>& Prior)
{
    const auto Walls=ASurviveArena::RoundLayout();
    const double Begin=Now+.18;
    double Until=Added.Last().End;
    for (const auto& W:Prior) Until=FMath::Max(Until,W.End);
    for (int32 I=0;I<24;++I)
    {
        const double Angle=I*2.*PI/24.;
        const FVector V=FVector(FMath::Cos(Angle),FMath::Sin(Angle),0)*SurviveProfile::WalkSpeed;
        auto At=[&](double T){return Start+V*FMath::Max(0.,T-Begin);};
        const FVector Finish=At(Until);
        if (!SurviveSim::SegmentClear({Start.X,Start.Y},{Finish.X,Finish.Y},SurviveProfile::PathRadius,Walls)) continue;
        auto Clear=[&](const FSpillwayWindow& W) {
            if (W.End<Now) return true;
            const double R=W.Radius+SurviveProfile::HitRadius+5.;
            const double T=FMath::Max(Now,W.Fire);
            const double Cut=FMath::Clamp(Begin,T,W.End);
            auto Segment=[&](double A,double B) {
                const FVector P=W.Source+W.Velocity*(A-W.Fire),Q=W.Source+W.Velocity*(B-W.Fire);
                const FVector X=At(A),Y=At(B);
                return SurviveSim::RelativeClearance({P.X,P.Y},{Q.X,Q.Y},{X.X,X.Y},{Y.X,Y.Y},R)>0.;
            };
            return Segment(T,Cut) && Segment(Cut,W.End);
        };
        bool Safe=true;
        for (const auto& W:Added) if (!Clear(W)) { Safe=false; break; }
        if (!Safe) continue;
        for (const auto& W:Prior) if (!Clear(W)) { Safe=false; break; }
        if (Safe) return I;
    }
    return -1;
}

void ASurviveAttackDirector::TryCrossing(const FSurviveAttackDescriptor& A)
{
    const double Now=Unit->GetRoundElapsed();
    const FVector Start=Unit->GetActorLocation();
    auto Report=[&](const TCHAR* Why,int32 Ray) {
        UE_LOG(LogTemp,Display,TEXT("SpillwayPlan id=%d due=%.9f at=%.9f lane=%d decision=%s ray=%d x=%.9f y=%.9f"),
            ThreatSequence+1,A.ScheduledSeconds,Now,A.bLane?1:0,Why,Ray,Start.X,Start.Y);
    };
    Windows.RemoveAll([&](const FSpillwayWindow& W){return W.End<Now-.04 || !W.Actor.IsValid() || W.Actor->IsActorBeingDestroyed();});
    const auto& Rule=SurviveProfile::EnemySpells[uint8(A.Spell)];
    const bool Area=A.Spell==SurviveProfile::ESpell::Rupture;
    const bool Bomb=A.Spell==SurviveProfile::ESpell::Bolt;
    bool Visible=false;
    // Reuse capacity for all placement attempts; a bomb has at most three landings.
    TArray<FSpillwayWindow> Added;
    Added.Reserve(Bomb ? 3 : 1);
    for (int I=0;I<16;++I)
    {
        const FVector Target=ASurviveArena::OnFloor(A.bAimed ? Start : Start+A.RandomTarget.RotateAngleAxis((I%4)*90.,FVector::UpVector));
        const FVector Source=Area?Target:ASurviveArena::OnFloor(Target+A.Source.RotateAngleAxis(I*22.5,FVector::UpVector));
        if (!ASurviveArena::IsWalkable(Target,1.f) || !Unit->HasSight(Source) || (!Area &&
            (!ASurviveArena::IsWalkable(Source,12.f) || FVector::Dist2D(Source,Start)<530.))) continue;
        Visible=true;
        Added.Reset();
        if (Bomb) {
            for (int32 J=0;J<3;++J) {
                auto& Landing=Added.AddDefaulted_GetRef();
                Landing.Source=ASurviveThreat::BombPoint(Source,Target,J);
                const bool Solid=!ASurviveArena::IsWalkable(Landing.Source,0.f);
                Landing.Radius=ASurviveThreat::BombRadius(Solid ? 2 : J);
                Landing.Fire=Landing.End=Now+ASurviveThreat::BombTime(Source,Target,J);
                Landing.Velocity=FVector::ZeroVector;
                if (Solid) break;
            }
        } else {
            auto& W=Added.AddDefaulted_GetRef();
            W.Source=Source;
            W.Radius=Rule.Radius;
            W.Fire=Now+Rule.Delay+(Area?0.:SurviveProfile::TellSeconds);
            W.End=W.Fire;
            W.Velocity=FVector::ZeroVector;
            if (!Area) {
                const FVector Direction=(Target-Source).GetSafeNormal2D();
                const FVector Full=Source+Direction*Rule.Range;
                const double Fraction=SurviveSim::WallContact({Source.X,Source.Y},{Full.X,Full.Y},0.,ASurviveArena::RoundLayout());
                W.End+=Rule.Range*Fraction/Rule.Speed;
                W.Velocity=Direction*Rule.Speed;
            }
        }
        const int32 Ray=WalkingExit(Start,Now,Added,Windows);
        if (Ray<0) continue;
        auto* Shot=GetWorld()->SpawnActor<ASurviveThreat>(Source,FRotator::ZeroRotator);
        if (!Shot) { Report(TEXT("failed"),-1); return; }
        ActiveThreats.Add(Shot);
        for (auto& W:Added) { W.Actor=Shot; Windows.Add(W); }
        Shot->Initialize(Unit,ThreatSequence+1,Source,Target,Area,A.bAimed,A.Spell);
        Report(TEXT("cast"),Ray);
        return;
    }
    Report(Visible?TEXT("escape"):TEXT("sight"),-1);
}

void ASurviveAttackDirector::CancelThreats()
{
    for (auto& Threat : ActiveThreats) if (Threat.IsValid()) Threat->Cancel();
    ActiveThreats.Reset();
}
void ASurviveAttackDirector::AdvanceSimulation(float DeltaSeconds)
{
    if (!HasAuthority() || !Unit || !Unit->CanPlay()) return;
    ActiveThreats.RemoveAll([](const auto& Threat) { return !Threat.IsValid(); });
    if (Unit->IsRoundActive() && Schedule.IsValidIndex(ThreatSequence) &&
        Unit->GetRoundElapsed() >= Schedule[ThreatSequence].ScheduledSeconds)
    {
        TryCrossing(Schedule[ThreatSequence]);
        ++ThreatSequence;
    }
    // Stable spawn order. A lethal impact can synchronously cancel all others.
    for (int32 I=0; I<ActiveThreats.Num() && Unit->CanPlay(); ++I)
        if (auto* Shot = ActiveThreats[I].Get()) Shot->AdvanceSimulation(DeltaSeconds);
}
bool ASurviveAttackDirector::CastPlayerSpell(SurviveProfile::ESpell Spell,FVector From,FVector To,int32 Id)
{
    const bool Circle=Spell==SurviveProfile::ESpell::Rupture;
    auto* Cast=GetWorld()->SpawnActor<ASurviveThreat>(Circle?To:From,FRotator::ZeroRotator);
    if (!Cast) return false;
    ActiveThreats.Add(Cast);
    Cast->Initialize(Unit,Id,From,To,Circle,false,Spell,true);
    return true;
}
