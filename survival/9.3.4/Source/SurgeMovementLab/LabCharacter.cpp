#include "LabCharacter.h"
#include "LabGameMode.h"
#include "HAL/PlatformProcess.h"
#include "Engine/World.h"
#include "AIController.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"
#include "Policies/CondensedJsonPrintPolicy.h"
#include "SurviveAttackDirector.h"
#include "Engine/Engine.h"
#include "SurviveArena.h"
#include "HAL/PlatformTime.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "SurviveSim.h"
#include "Misc/App.h"
#include "SurvivePaths.h"

#include "HAL/PlatformMemory.h"
#include "Engine/GameViewportClient.h"
#include "UnrealClient.h"
#include "Windows/WindowsHWrapper.h"

// One scripted practice world per fresh standalone development process.
// No file activity for the timing metrics until the last measured frame ends.
namespace WalkTiming
{
    struct FRow
    {
        double Elapsed, Wall, Step, GameCpu, ProcessCpu;
        uint64 WorkingSet;
        double EventMs = 0., AppendMs = 0., MaxEventMs = 0.;
        int32 Events = 0, Samples = 0;
        FVector2D Position = FVector2D::ZeroVector;
        FVector2D Velocity = FVector2D::ZeroVector;
    };
    static TArray<FRow> Rows;
    static bool bMute = false;
    static double Zero = 0.;
    static uint64 Rss = 0;
    static double ToSeconds(FILETIME Value)
    {
        return (double(Value.dwHighDateTime) * 4294967296. + double(Value.dwLowDateTime)) * 1.e-7;
    }
    static void Mark(double GameSeconds,double Step,const FVector& At)
    {
        if (Rows.Num() >= 10000) return;
        const double Wall = FPlatformTime::Seconds();
        if (Rows.IsEmpty())
        {
            Zero = Wall;
            bMute = FParse::Param(FCommandLine::Get(), TEXT("BaselineMuteV3"));
            Rows.Reserve(10000);
        }
        FILETIME Create{}, Exit{}, Kernel{}, User{};
        if (!::GetThreadTimes(::GetCurrentThread(), &Create, &Exit, &Kernel, &User)) return;
        const double GameCpu = ToSeconds(Kernel) + ToSeconds(User);
        if (!::GetProcessTimes(::GetCurrentProcess(), &Create, &Exit, &Kernel, &User)) return;
        if (Rows.Num()%60==0) Rss = FPlatformMemory::GetStats().UsedPhysical;
        Rows.Add(FRow{GameSeconds, Wall-Zero, Step, GameCpu, ToSeconds(Kernel) + ToSeconds(User), Rss});
        Rows.Last().Position = FVector2D(At.X, At.Y);
    }
    // Actual net displacement after the sweep, including stops, corners and clipped dashes.
    static void Moved(const FVector& At)
    {
        if (Rows.Num()<2) return;
        auto& R = Rows.Last();
        R.Position = FVector2D(At.X, At.Y);
        R.Velocity = (R.Position - Rows[Rows.Num()-2].Position) * FSurvivalClock::Hz;
    }
    struct FEventTimer
    {
        double Started;
        FEventTimer(const FString& Event) : Started(FPlatformTime::Seconds())
        {
            auto& R = Rows.Last();
            ++R.Events;
            R.Samples += Event == TEXT("sample") ? 1 : 0;
        }
        ~FEventTimer()
        {
            auto& R = Rows.Last();
            const double D = (FPlatformTime::Seconds()-Started)*1000.;
            R.EventMs += D;
            R.MaxEventMs = FMath::Max(R.MaxEventMs,D);
        }
    };
    static void Save()
    {
        if (Rows.IsEmpty() || Rows.Num()>=10000) return;
        FIntPoint Size(0,0);
        if (GEngine && GEngine->GameViewport && GEngine->GameViewport->Viewport)
            Size = GEngine->GameViewport->Viewport->GetSizeXY();
        UE_LOG(LogTemp,Display,TEXT("Surge baseline viewport %d x %d rendering %d mute %d"),
            Size.X, Size.Y, FApp::CanEverRender() ? 1 : 0, bMute ? 1 : 0);
        FString Text = TEXT("tick,game_s,wall_s,delta_s,gt_cpu_s,proc_cpu_s,rss,events,samples,event_ms,append_ms,largest_ms,player_x_cm,player_y_cm,player_vx_cm_s,player_vy_cm_s\n");
        for (int32 Index=0;Index<Rows.Num();++Index)
        {
            const auto& R = Rows[Index];
            Text += FString::Printf(TEXT("%d,%.9f,%.9f,%.9f,%.9f,%.9f,%llu,%d,%d,%.7f,%.7f,%.7f,%.9f,%.9f,%.9f,%.9f\n"),
                Index,R.Elapsed,R.Wall,R.Step,R.GameCpu,R.ProcessCpu,(unsigned long long)R.WorkingSet,
                R.Events,R.Samples,R.EventMs,R.AppendMs,R.MaxEventMs,R.Position.X,R.Position.Y,R.Velocity.X,R.Velocity.Y);
        }
        FFileHelper::SaveStringToFile(Text, *(SurvivePaths::SavedDirectory()/TEXT("ticks.csv")),
            FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_NoReplaceExisting);
    }
}


ALabCharacter::ALabCharacter()
{
    PrimaryActorTick.bCanEverTick = true;
    bReplicates = true;
    SetReplicateMovement(true);
    AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
    AIControllerClass = AAIController::StaticClass();
    GetCharacterMovement()->MaxWalkSpeed = PolicySpeed;
    GetCapsuleComponent()->SetCapsuleRadius(SurviveProfile::PathRadius);
    GetCharacterMovement()->bOrientRotationToMovement = true;
    bUseControllerRotationYaw = false;
    auto* Arm = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraArm"));
    Arm->SetupAttachment(RootComponent);
    Arm->TargetArmLength = 1980.f;
    Arm->SetRelativeRotation(FRotator(-49.f, 32.f, 0.f));
    Arm->bDoCollisionTest = false;
    Arm->SetUsingAbsoluteRotation(true);
    auto* Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("TopDownCamera"));
    Camera->SetupAttachment(Arm);
    Camera->SetFieldOfView(53.f);
    auto& PP=Camera->PostProcessSettings;
    PP.bOverride_AutoExposureMethod=true; PP.AutoExposureMethod=AEM_Manual;
    PP.bOverride_AutoExposureApplyPhysicalCameraExposure=true; PP.AutoExposureApplyPhysicalCameraExposure=false;
    PP.bOverride_AutoExposureBias=true; PP.AutoExposureBias=0.f;
    PP.bOverride_MotionBlurAmount=true; PP.MotionBlurAmount=0.f;
}

void ALabCharacter::BeginPlay()
{
    Super::BeginPlay();
    if (!HasAuthority()) return;
    Session = FGuid::NewGuid().ToString(EGuidFormats::Digits);
    FParse::Value(FCommandLine::Get(), TEXT("SurviveSeed="), RunSeed);
    DummyStream.Initialize(0x0711cafe); // Warmup never previews the measured route.
    const FString& RequestedDrill = ASurviveArena::LaunchDrill();
    for (const auto& Candidate : SurviveProfile::Drills)
        if (RequestedDrill == Candidate.Id) Drill = &Candidate;
    if (!Drill || FParse::Param(FCommandLine::Get(), TEXT("SurviveReferenceCooldowns")))
    {
        UE_LOG(LogTemp, Error, TEXT("Expected a Survival difficulty."));
        bRoundEnded = true;
        FPlatformMisc::RequestExitWithStatus(false, 2);
        return;
    }
    bScriptedSteps = FParse::Param(FCommandLine::Get(),TEXT("SurviveTrialScript"));
    bWaitingForReady = FParse::Param(FCommandLine::Get(), TEXT("SurviveReadyGate"));
    if (FApp::CanEverRender() && !FParse::Param(FCommandLine::Get(),TEXT("NullRHI"))) Runner.Build(this);
    GetCharacterMovement()->SetMovementMode(MOVE_Custom);
}

void ALabCharacter::StartCapture()
{
    // BeginPlay may run before asset discovery and engine initialization finish.
    // The first gameplay tick defines the round; startup is not measured play.
    const FString Directory = FPaths::Combine(SurvivePaths::SavedDirectory(), TEXT("Telemetry"));
    if (!IFileManager::Get().MakeDirectory(*Directory, true))
    {
        bCaptureFailed = true;
        UE_LOG(LogTemp, Error, TEXT("Movement telemetry directory unavailable; capture disabled."));
    }
    CapturePath = FPaths::Combine(Directory, Session + TEXT(".jsonl"));
    DashLink.Start(Session,IsSpillway());
    MonotonicStartSeconds = FPlatformTime::Seconds();
    DummyStream.Initialize(RunSeed ^ 0x4b7e21);
    WalkTiming::Mark(0.,0.,GetActorLocation());
    Decision.Start(MonotonicStartSeconds,
        FParse::Param(FCommandLine::Get(),TEXT("SurviveDecisionTrace")),
        FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")));
    bCaptureStarted = true;
#if !UE_BUILD_SHIPPING
    if (!bCaptureFailed && FParse::Param(FCommandLine::Get(), TEXT("SurviveAsyncTelemetry")))
    {
        AsyncWriter = MakeUnique<FSurviveAsyncWriter>();
        if (!AsyncWriter->Start(CapturePath))
        {
            bCaptureFailed = true;
            UE_LOG(LogTemp, Error, TEXT("Async movement capture failed to start."));
        }
    }
#endif
    RecordEvent(TEXT("run_start"), Drill->Id, TEXT(""), RunSeed, SurviveProfile::DirectAimChance,
                SurviveProfile::RoundSeconds, SurviveProfile::SurvivalLives);
    for (const auto& Wall : ASurviveArena::RoundLayout())
        RecordEvent(TEXT("terrain_wall"), TEXT("solid"), TEXT(""), Wall.MinX, Wall.MinY, Wall.MaxX, Wall.MaxY);
    AdvanceDummy();
    Sample();
    Director = GetWorld()->SpawnActor<ASurviveAttackDirector>();
    if (Director) Director->Initialize(this, RunSeed);
}

void ALabCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!HasAuthority() || bRoundEnded) return;
    if (!bCaptureStarted && !bWaitingForReady) { StartCapture(); return; }
    if (bWaitingForReady && !Director)
    {
        Director = GetWorld()->SpawnActor<ASurviveAttackDirector>();
        if (Director) Director->Initialize(this, RunSeed);
    }
    const int32 Count = SimulationClock.Consume(DeltaSeconds);
    if (Count < 0)
    {
        UE_LOG(LogTemp,Error,TEXT("Survival clock overflow"));
        if (bCaptureStarted) FinishRound(TEXT("clock_overflow"));
        else FPlatformMisc::RequestExitWithStatus(false,2);
        return;
    }
    for (int32 I=0; I<Count && !bRoundEnded; ++I) AdvanceSimulation();
    if (!bRoundEnded) Runner.Animate(this,DeltaSeconds);
}

void ALabCharacter::AdvanceSimulation()
{
    constexpr float DeltaSeconds = FSurvivalClock::Delta;
    ++ServerTick;
    LastDeltaSeconds = DeltaSeconds;
    const double Now = FSurvivalClock::Seconds(ServerTick);
    if (!bWaitingForReady) WalkTiming::Mark(Now,DeltaSeconds,GetActorLocation());
    if (!bWaitingForReady && Now >= SurviveProfile::RoundSeconds) { FinishRound(TEXT("completed")); return; }

    // A request made by the script during step N can only be admitted on N+1.
    // Keep the real server verdict and wall times. Only a scripted fixture can
    // wait for the loopback server. Gameplay never sleeps waiting for a grant.
    if (DashLink.Busy())
    {
        FString PendingAbility;
        FVector PendingGoal;
        bool bGrant=false;
        const double Deadline=GetRecordingClock()+.25;
        while (DashLink.Busy())
        {
            if (DashLink.Poll(GetRecordingClock(),PendingAbility,PendingGoal,bGrant))
            {
                if (bGrant) ResolveDash(PendingAbility,PendingGoal,true);
                else RecordEvent(TEXT("ability_denied"),TEXT("dash:cooldown"),PendingAbility);
                break;
            }
            if (!bScriptedSteps) break;
            if (GetRecordingClock()>=Deadline || !DashLink.Busy())
            {
                FinishRound(TEXT("authority_timeout"));
                return;
            }
            FPlatformProcess::SleepNoStats(.0002f);
        }
        if (bRoundEnded) return;
    }
    if (!bWaitingForReady)
    {
        if (auto* Mode=GetWorld()->GetAuthGameMode<ALabGameMode>()) Mode->AdvanceStudy();
        if (bRoundEnded) return;
    }
    if (bDashing)
    {
        const double Travel = SurviveSim::DashDistanceAt(Now - DashStartSeconds, DashDistance, SurviveProfile::DashSpeed);
        FHitResult Hit;
        SetActorLocation(ASurviveArena::OnFloor(DashStart + DashDirection * Travel), true, &Hit);
        if (Hit.bBlockingHit || Travel >= DashDistance) EndDash();
    }
    else TickWalking(DeltaSeconds);
    TickSpillway();
    if (!bWaitingForReady) WalkTiming::Moved(GetActorLocation());
    if (!bWaitingForReady && (ServerTick%2)==0 && !bRoundEnded) Sample();
    if (!bRoundEnded && IsValid(Director)) Director->AdvanceSimulation(DeltaSeconds);
}

// Only the current destination exists. A separate stream keeps target choices
// independent of attacks and user inputs. Times below are on a clock paused by roots.
void ALabCharacter::AdvanceDummy()
{
    const double Clock=DummyClock();
    const auto Walls=ASurviveArena::RoundLayout();
    while (Clock>=DummyNext)
    {
        DummyFrom=DummyTo;
        DummyDepart=DummyNext;
        for (int32 Attempt=0; Attempt<64; ++Attempt)
        {
            const double X=DummyStream.FRandRange(-720.f,820.f);
            const double Y=DummyStream.FRandRange(-880.f,550.f);
            const FVector Goal(X,Y,90.);
            const double Length=FVector::Dist2D(DummyFrom,Goal);
            if (Length<155. || Length>650. ||
                !SurviveSim::SegmentClear({DummyFrom.X,DummyFrom.Y},{X,Y},65.,Walls)) continue;
            DummyTo=Goal;
            break;
        }
        // An exhausted search waits in place before retrying. No teleport through walls.
        DummyArrive=DummyDepart+FVector::Dist2D(DummyFrom,DummyTo)/PolicySpeed;
        DummyNext=DummyArrive+DummyStream.FRandRange(.06f,.52f);
        ++DummyLeg;
        if (!IsRoundActive()) continue;
        UE_LOG(LogTemp,Display,TEXT("SurvivalTarget leg=%d depart=%.9f arrive=%.9f next=%.9f from_x=%.9f from_y=%.9f to_x=%.9f to_y=%.9f"),
            DummyLeg,DummyDepart,DummyArrive,DummyNext,DummyFrom.X,DummyFrom.Y,DummyTo.X,DummyTo.Y);
        RecordEvent(TEXT("dummy_leg"),TEXT("motion_clock"),FString::FromInt(DummyLeg),
                    DummyDepart,DummyArrive,DummyNext,PolicySpeed,DummyFrom,FVector::ZeroVector,DummyTo);
    }
}

FVector ALabCharacter::DronePosition() const
{
    const double Span=DummyArrive-DummyDepart;
    const double T=Span>0. ? FMath::Clamp((DummyClock()-DummyDepart)/Span,0.,1.) : 1.;
    return ASurviveArena::OnFloor(FMath::Lerp(DummyFrom,DummyTo,T));
}

void ALabCharacter::RootDummy()
{
    if (!HasAuthority() || !CanPlay() || RootLeft()>0.) return;
    const double Now=GetRoundElapsed();
    const FVector Target=DronePosition();
    RootUntil=Now+1.5;
    DummyPaused+=1.5;
    RecordEvent(TEXT("root_start"),TEXT("anchor"),TEXT("drone"),Target.X,Target.Y,RootUntil,DummyClock());
    if (IsRoundActive()) UE_LOG(LogTemp,Display,TEXT("SurvivalRoot at=%.9f until=%.9f x=%.9f y=%.9f motion=%.9f"),
           Now,RootUntil,Target.X,Target.Y,DummyClock());
}

void ALabCharacter::RegisterTag(int32 Damage)
{
    ++Tags;
    TotalDamage+=Damage;
    LastTagTime=GetRoundElapsed();
    if (IsRoundActive()) UE_LOG(LogTemp,Display,TEXT("SurvivalDamage at=%.9f amount=%d total=%d hits=%d"),LastTagTime,Damage,TotalDamage,Tags);
}

bool ALabCharacter::HasSight(const FVector& Point) const
{
    const FVector From=GetActorLocation();
    return FVector::DistSquared2D(From,Point) <= FMath::Square(PlayerSightRadius) &&
           SurviveSim::SegmentClear({From.X,From.Y},{Point.X,Point.Y},0.,ASurviveArena::RoundLayout());
}

void ALabCharacter::CancelAttackOrder()
{
    if (AttackEnd >= 0.) RecordEvent(TEXT("attack_cancel"), TEXT("tag"), FString::FromInt(AttackNumber));
    AttackEnd = -1.;
    bAttackMove = false;
    bFollowDummy = false;
    bRecoveringRange = false;
}
bool ALabCharacter::CanTag(const FVector& Target) const
{
    return FVector::DistSquared2D(GetActorLocation(), Target) <= FMath::Square(AutoRange()) && HasSight(Target);
}
void ALabCharacter::AttackMove(const FVector& Goal, bool FollowDummy)
{
    if (!HasAuthority() || !CanPlay() || !IsSpillway()) return;
    const FVector Destination = FollowDummy ? DronePosition() : Goal;
    if (FollowDummy && !bDashing && CanTag(Destination))
    {
        // There is just one target. Reaffirming it must preserve any windup
        // and cooldown. Clear the path before this frame's walking update.
        StopWalking();
    }
    else
    {
        if (!MoveToGoal(Destination)) return;
        CancelAttackOrder();
    }
    bAttackMove = true;
    bFollowDummy = FollowDummy;
    bRecoveringRange = false; // A fresh click always gets the full range.
    NextChaseUpdate = 0.;
    // Every accepted click still has a decision row. C marks a direct order,
    // D identifies the retained windup (zero if no attack was pending).
    RecordEvent(TEXT("attack_order"), TEXT("attack_move"), TEXT("drone"),
                Destination.X, Destination.Y, FollowDummy ? 1. : 0., TagWindup() ? AttackNumber : 0);
}
void ALabCharacter::TickSpillway()
{
    const double Now = GetRoundElapsed();
    if (ShieldEnd>=0. && Now+1.e-9>=ShieldEnd) FinishShield(TEXT("expired"));
    if (RootUntil>=0. && Now+1.e-9>=RootUntil)
    {
        RecordEvent(TEXT("root_end"),TEXT("expired"),TEXT("drone"),RootUntil,DummyClock());
        RootUntil=-1.;
    }
    AdvanceDummy();
    const FVector Target = DronePosition();
    if (HasAttackOrb())
    {
        const FVector Chest = Target + FVector(0,0,8);
        const double Travel = 1000. * LastDeltaSeconds;
        if (FVector::Dist(OrbPosition,Chest) <= Travel)
        {
            RegisterTag();
            RecordEvent(TEXT("orb_hit"),TEXT("tag"),FString::FromInt(OrbAttack),Target.X,Target.Y,1,TotalDamage);
            OrbAttack=0;
        }
        else OrbPosition += (Chest-OrbPosition).GetSafeNormal()*Travel;
    }
    if (!bAttackMove || bDashing) return;
    const double DistanceSq = FVector::DistSquared2D(GetActorLocation(),Target);
    const bool WithinReach = DistanceSq <= FMath::Square(AutoRange());
    const bool ChaseDue = bFollowDummy && Now >= NextChaseUpdate;
    const bool Visible = (WithinReach || ChaseDue) && HasSight(Target);
    const bool InRange = WithinReach && Visible;
    const double ReacquireSq = FMath::Square(AutoRange()-20.f);
    // After losing a windup to range, keep chasing a little farther in.
    // Otherwise resetting at exactly 450 produces repeated stop/start cycles
    // when a retreating dummy moves a few units between updates.
    if (bRecoveringRange && InRange && DistanceSq<=ReacquireSq)
    {
        bRecoveringRange = false;
        RecordEvent(TEXT("attack_reacquire"),TEXT("pursuit"),TEXT("drone"),Target.X,Target.Y,20.);
    }
    const bool CanStart = InRange && !bRecoveringRange;
    // Finish an existing approach through a 20-unit buffer while the next
    // attack is unavailable. Fresh orders and eligible shots keep full range.
    const bool ContinueApproach = WalkPath.IsValidIndex(WalkPathIndex) && AttackEnd<0. &&
        (Now+1.e-9<AttackReady || HasAttackOrb()) &&
        DistanceSq>ReacquireSq;
    if (bFollowDummy && CanStart && !ContinueApproach)
    {
        if (WalkPath.IsValidIndex(WalkPathIndex)) StopWalking();
        NextChaseUpdate = 0.;
    }
    else if (ChaseDue && Visible)
    {
        MoveToGoal(Target);
        NextChaseUpdate = Now + .12;
    }
    if (AttackEnd >= 0.)
    {
        if (!InRange) {
            bRecoveringRange = bFollowDummy && !WithinReach;
            RecordEvent(TEXT("attack_cancel"), TEXT("tag"), FString::FromInt(AttackNumber));
            AttackEnd = -1.;
            return;
        }
        if (Now + 1.e-9 < AttackEnd) return;
        OrbAttack=AttackNumber;
        OrbPosition=GetActorLocation()+FVector(0,0,12);
        RecordEvent(TEXT("attack_release"), TEXT("tag"), FString::FromInt(AttackNumber), Target.X, Target.Y);
        AttackEnd = -1.;
        AttackReady = Now + SurviveProfile::TagCooldown;
    }
    if (CanStart && Now + 1.e-9 >= AttackReady && !HasAttackOrb())
    {
        StopWalking();
        AttackEnd = Now + .25;
        RecordEvent(TEXT("attack_start"), TEXT("tag"), FString::FromInt(++AttackNumber), Target.X, Target.Y);
    }
}
void ALabCharacter::Sample()
{
    if (WalkTiming::Rows.IsEmpty()) return;
    const FVector2D V = WalkTiming::Rows.Last().Velocity;
    RecordEvent(TEXT("sample"),TEXT(""),TEXT(""),0.,0.,0.,0.,FVector::ZeroVector,FVector(V.X,V.Y,0.));
}

double ALabCharacter::GetRoundElapsed() const
{
    if (FinishedAt >= 0.) return FinishedAt;
    return FSurvivalClock::Seconds(ServerTick);
}
float ALabCharacter::GetDashCooldown() const
{
    return GetWorld() ? FMath::Max(0., NextDashSeconds - GetRoundElapsed()) : 0.f;
}
bool ALabCharacter::MoveToGoal(const FVector& Goal)
{
    if (!HasAuthority() || !CanPlay()) return false;
    if (bDashing)
    {
        if (!ASurviveArena::IsWalkable(Goal, SurviveProfile::PathRadius)) return false;
        QueuedMove = Goal;
        return true;
    }
    if (!ASurviveArena::FindPath(GetActorLocation(), Goal, SurviveProfile::PathRadius, WalkPath)) return false;
    WalkPathIndex = 0;
    return true;
}
void ALabCharacter::StopWalking()
{
    QueuedMove.Reset();
    WalkPath.Reset();
    WalkPathIndex = 0;
    GetCharacterMovement()->StopMovementImmediately();
}
void ALabCharacter::TickWalking(float DeltaSeconds)
{
    const FVector Before = GetActorLocation();
    float Remaining = SurviveProfile::WalkSpeed * DeltaSeconds;
    while (Remaining > KINDA_SMALL_NUMBER && WalkPath.IsValidIndex(WalkPathIndex))
    {
        const FVector Delta = WalkPath[WalkPathIndex] - GetActorLocation();
        const float Distance = Delta.Size2D();
        if (Distance < .1f) { ++WalkPathIndex; continue; }
        const float Step = FMath::Min(Remaining, Distance);
        FHitResult Hit;
        SetActorLocation(ASurviveArena::OnFloor(GetActorLocation() + Delta.GetSafeNormal2D() * Step), true, &Hit);
        SetActorRotation(FRotator(0, Delta.Rotation().Yaw, 0));
        Remaining -= Step;
        if (Hit.bBlockingHit) { StopWalking(); break; }
        if (Step >= Distance) ++WalkPathIndex;
    }
    if (!WalkPath.IsValidIndex(WalkPathIndex))
    {
        StopWalking();
    }
    GetCharacterMovement()->Velocity = DeltaSeconds > SMALL_NUMBER ? (GetActorLocation() - Before) / DeltaSeconds : FVector::ZeroVector;
}

void ALabCharacter::RecordEvent(const FString& Event, const FString& Detail, const FString& RelatedId,
    double A, double B, double C, double D, const FVector& Source, const FVector& Velocity,
    const FVector& ThreatLocation, double Clearance, bool bClearanceValid, const FString& BaselineThreat)
{
    if (!HasAuthority() || !bCaptureStarted || bCaptureFailed || (bRoundEnded && Event != TEXT("run_end"))) return;
    if (WalkTiming::Rows.IsEmpty()) return;
    WalkTiming::FEventTimer EventTimer(Event);
    if (WalkTiming::bMute) return;
    const FVector P = GetActorLocation();
    const double Elapsed = GetRoundElapsed();
    const double MonotonicElapsed = GetRecordingClock();
    // Preserve a visibly failed prefix rather than append invalid JSON numbers
    // or substitute a fabricated position into measured evidence.
    if (P.ContainsNaN() || Source.ContainsNaN() || Velocity.ContainsNaN() || ThreatLocation.ContainsNaN() ||
        !FMath::IsFinite(A) || !FMath::IsFinite(B) || !FMath::IsFinite(C) || !FMath::IsFinite(D) ||
        !FMath::IsFinite(Clearance) || !FMath::IsFinite(Elapsed) || !FMath::IsFinite(MonotonicElapsed) ||
        !FMath::IsFinite(LastDeltaSeconds) || Elapsed < 0. || MonotonicElapsed < 0. || LastDeltaSeconds < 0.f)
    {
        bCaptureFailed = true;
        UE_LOG(LogTemp, Error, TEXT("Non-finite Survive telemetry value; capture stopped without appending the invalid record."));
        return;
    }
    // Reserve one record and 2 KiB for a terminal event instead of silently
    // presenting a limit-truncated stream as a complete round.
    if (Event != TEXT("run_end") && !SurviveSim::CaptureBudget::CanWrite(false, Sequence, WrittenBytes, 0))
    {
        bCaptureLimitReached = true;
        FinishRound(TEXT("capture_limit"));
        return;
    }
    auto Row = MakeShared<FJsonObject>();
    Row->SetStringField(TEXT("schema"), TEXT("survive-v3"));
    Row->SetStringField(TEXT("session_id"), Session);
    Row->SetNumberField(TEXT("seq"), Sequence);
    Row->SetNumberField(TEXT("elapsed_s"), FMath::Min(SurviveProfile::RoundSeconds, Elapsed));
    Row->SetNumberField(TEXT("x_cm"), P.X);
    Row->SetNumberField(TEXT("y_cm"), P.Y);
    Row->SetNumberField(TEXT("z_cm"), P.Z);
    Row->SetStringField(TEXT("event"), Event);
    Row->SetStringField(TEXT("movement_mode"), bDashing ? TEXT("dash") :
        bRoundEnded ? TEXT("ended") : TEXT("walking"));
    Row->SetStringField(TEXT("related_id"), RelatedId);
    Row->SetStringField(TEXT("detail"), Detail);
    Row->SetNumberField(TEXT("a"), A);
    Row->SetNumberField(TEXT("b"), B);
    Row->SetNumberField(TEXT("c"), C);
    Row->SetNumberField(TEXT("d"), D);
    Row->SetNumberField(TEXT("source_x_cm"), Source.X);
    Row->SetNumberField(TEXT("source_y_cm"), Source.Y);
    Row->SetNumberField(TEXT("velocity_x_cm_s"), Velocity.X);
    Row->SetNumberField(TEXT("velocity_y_cm_s"), Velocity.Y);
    Row->SetNumberField(TEXT("server_tick"), ServerTick);
    Row->SetNumberField(TEXT("delta_s"), LastDeltaSeconds);
    Row->SetNumberField(TEXT("monotonic_s"), MonotonicElapsed);
    Row->SetStringField(TEXT("profile_id"), Drill->Id);
    Row->SetNumberField(TEXT("path_radius_cm"), SurviveProfile::PathRadius);
    Row->SetNumberField(TEXT("hit_radius_cm"), SurviveProfile::HitRadius);
    Row->SetNumberField(TEXT("visual_radius_cm"), SurviveProfile::VisualRadius);
    Row->SetNumberField(TEXT("threat_x_cm"), ThreatLocation.X);
    Row->SetNumberField(TEXT("threat_y_cm"), ThreatLocation.Y);
    Row->SetNumberField(TEXT("nearest_clearance_cm"), Clearance);
    Row->SetBoolField(TEXT("clearance_valid"), bClearanceValid);
    Row->SetStringField(TEXT("baseline_threat"), BaselineThreat);
    FString Line;
    auto Writer = TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&Line);
    if (!FJsonSerializer::Serialize(Row, Writer)) { bCaptureFailed = true; return; }
    Line += TEXT("\n");
    const FTCHARToUTF8 Encoded(*Line);
    const int64 Bytes = Encoded.Length();
    if (Event != TEXT("run_end") && !SurviveSim::CaptureBudget::CanWrite(false, Sequence, WrittenBytes, Bytes))
    {
        bCaptureLimitReached = true;
        FinishRound(TEXT("capture_limit"));
        return;
    }
    if (!SurviveSim::CaptureBudget::CanWrite(Event == TEXT("run_end"), Sequence, WrittenBytes, Bytes))
    { bCaptureFailed = true; return; }
    const double WriteStart = FPlatformTime::Seconds();
    const bool bAccepted = AsyncWriter
        ? AsyncWriter->Enqueue(reinterpret_cast<const uint8*>(Encoded.Get()), Encoded.Length())
        : FFileHelper::SaveStringToFile(Line, *CapturePath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
            &IFileManager::Get(), FILEWRITE_Append | FILEWRITE_AllowRead);
    if (!bAccepted)
    {
        bCaptureFailed = true;
        UE_LOG(LogTemp, Error, TEXT("Movement telemetry write failed; capture stopped."));
        return;
    }
    WalkTiming::Rows.Last().AppendMs += 1000.*(FPlatformTime::Seconds()-WriteStart);
    // Charge admission immediately, including rows still queued.
    if (Decision.Enabled() && (Event==TEXT("command_request") || Event==TEXT("ability_request") || Event==TEXT("attack_order")))
        Decision.Admit(Sequence);
    WrittenBytes += Bytes;
    ++Sequence;
}

void ALabCharacter::EndPlay(const EEndPlayReason::Type Reason)
{
    if (HasAuthority() && bCaptureStarted && !bRoundEnded) FinishRound(TEXT("disconnect"));
    if (Director) { Director->CancelThreats(); Director->Destroy(); }
    if (HasAuthority()) UE_LOG(LogTemp, Display, TEXT("Movement capture ended: rows=%d bytes=%lld failed=%d"), Sequence, WrittenBytes, bCaptureFailed);
    Super::EndPlay(Reason);
}

void ALabCharacter::FinishRound(const FString& Reason)
{
    if (!bCaptureStarted || bRoundEnded || bFinishingRound) return;
    bFinishingRound = true;
    FinishedAt = GetRoundElapsed();
    if (ShieldEnd>=0.) FinishShield(TEXT("cancelled"));
    CancelAttackOrder();
    if (bDashing) EndDash();
    if (Director) Director->CancelThreats();
    bRoundEnded = true;
    StopWalking();
    if (auto* AI = Cast<AAIController>(GetController())) AI->StopMovement();
    GetCharacterMovement()->StopMovementImmediately();
    // Cancellation/ability terminal events can consume the remaining budget
    // while finishing. Preserve that truncation even if the timer fired first.
    const FString TerminalReason = bCaptureLimitReached ? TEXT("capture_limit") : Reason;
    RecordEvent(TEXT("run_end"), TerminalReason,
        TEXT(""), Hits, Sequence, WrittenBytes, GetRoundElapsed());
#if !UE_BUILD_SHIPPING
    if (AsyncWriter)
    {
        // All exits reach this point, including a recording that already failed.
        const bool bClosed = AsyncWriter->Close();
        const FSurviveAsyncWriter::FStats S = AsyncWriter->Snapshot();
        if (!bClosed || S.Written != Sequence || S.WrittenBytes != WrittenBytes) bCaptureFailed = true;
        UE_LOG(LogTemp, Display, TEXT("Async v3 accepted=%d written=%d acceptedBytes=%lld writtenBytes=%lld batches=%d peakRows=%d peakBytes=%d rejected=%d overflow=%d fault=%d drainMs=%.6f failed=%d"),
            S.Accepted,S.Written,S.AcceptedBytes,S.WrittenBytes,S.Batches,S.PeakRows,S.PeakBytes,
            S.Rejected,int32(S.bOverflow),int32(S.bWriteError),S.DrainMs,int32(bCaptureFailed));
        if (bCaptureFailed)
            UE_LOG(LogTemp, Error, TEXT("Async capture incomplete. Preserve the prefix for diagnosis."));
        AsyncWriter.Reset();
    }
#endif
    DashLink.Finish(CapturePath);
    WalkTiming::Save();
    Decision.Save(CapturePath,(TerminalReason==TEXT("completed") || TerminalReason==TEXT("out_of_lives")) && !bCaptureFailed);
    SaveContacts();
    // The HUD already owns round feedback. Debug toasts overlap its controls and
    // can linger into a fresh round, so retain this detail only in the engine log.
    UE_LOG(LogTemp, Display, TEXT("Survive round ended: session=%s reason=%s hits=%d capture_failed=%d"),
        *Session, *TerminalReason, Hits, bCaptureFailed);
}

void ALabCharacter::RegisterHit()
{
    if (!HasAuthority() || bRoundEnded) return;
    LastHitAt=FPlatformTime::Seconds();
    ++Hits;
    if (Lives()==0) FinishRound(TEXT("out_of_lives"));
    UE_LOG(LogTemp, Verbose, TEXT("Survive hit: session=%s count=%d"), *Session, Hits);
}

void ALabCharacter::EndDash()
{
    if (!bDashing) return;
    bDashing = false;
    if (QueuedMove.IsSet())
    {
        const FVector Goal = QueuedMove.GetValue();
        QueuedMove.Reset();
        MoveToGoal(Goal);
    }
    GetCharacterMovement()->SetMovementMode(MOVE_Custom);
    GetCharacterMovement()->StopMovementImmediately();
    RecordEvent(TEXT("ability_end"), TEXT("dash"), DashActivation, SurviveProfile::DashMaxRange,
        DashDistance / SurviveProfile::DashSpeed, SurviveProfile::DashPracticeCooldown);
}

void ALabCharacter::FinishShield(const FString& Reason)
{
    const double Now=GetRoundElapsed();
    ShieldEnd=-1.;
    RecordEvent(TEXT("ability_end"),TEXT("shield"),ShieldId,0.,.75,8.);
    if (IsRoundActive()) UE_LOG(LogTemp,Display,TEXT("SurvivalShield id=%s at=%.9f state=%s"),*ShieldId,Now,*Reason);
}

bool ALabCharacter::ConsumeShield(const FString& Key)
{
    if (!HasAuthority() || !CanPlay() || ShieldLeft()<=0.) return false;
    LastBlock=GetRoundElapsed();
    RecordEvent(TEXT("shield_consume"),ShieldId,Key,ShieldLeft());
    if (IsRoundActive()) UE_LOG(LogTemp,Display,TEXT("SurvivalBlock id=%s at=%.9f threat=%s"),*ShieldId,LastBlock,*Key);
    FinishShield(TEXT("consumed"));
    return true;
}

bool ALabCharacter::TryTerrainAbility(uint8 Ability,const FVector& Destination)
{
    const bool bShield=Ability==4;
    const auto Spell=Ability==6 ? SurviveProfile::ESpell::Bolt : SurviveProfile::ESpell::Anchor;
    const auto& Rule=SurviveProfile::Spells[uint8(Spell)];
    const TCHAR* Name=bShield ? TEXT("shield") : Rule.Name;
    const FString Id=FString::Printf(TEXT("ability-%d"),++AbilitySequence);
    const double Range=bShield ? 0. : Rule.Range;
    const double Duration=bShield ? .75 : 0.;
    const double Cooldown=bShield ? 8. : Rule.Cooldown;
    double& Ready=bShield ? ShieldReady : (Ability==6 ? BoltReady : AnchorReady);
    const double Now=GetRoundElapsed();
    RecordEvent(TEXT("ability_request"),Name,Id,Range,Duration,Cooldown);
    if (bRoundEnded) return false;
    const FVector From=GetActorLocation();
    const TCHAR* Why=nullptr;
    if (Now+1.e-9<Ready) Why=TEXT("cooldown");
    else if (!bShield)
    {
        if (Destination.ContainsNaN() || FVector::DistSquared2D(Destination,From)<1. ||
            FVector::DistSquared2D(Destination,From)>1.e8) Why=TEXT("invalid_destination");
        else if (bDashing || DashLink.Busy()) Why=TEXT("busy");
        else if (!Director || !Director->CastPlayerSpell(Spell,From,
            ASurviveArena::OnFloor(From+(Destination-From).GetClampedToMaxSize2D(Range)),AbilitySequence))
            Why=TEXT("unavailable");
    }
    if (Why)
    {
        RecordEvent(TEXT("ability_denied"),FString(Name)+TEXT(":")+Why,Id);
        return false;
    }
    Ready=Now+Cooldown;
    RecordEvent(TEXT("ability_grant"),Name,Id,Range,Duration,Cooldown);
    if (bShield)
    {
        ShieldId=Id;
        ShieldEnd=Now+Duration;
        RecordEvent(TEXT("ability_start"),Name,Id,Range,Duration,Cooldown);
        if (IsRoundActive()) UE_LOG(LogTemp,Display,TEXT("SurvivalShield id=%s at=%.9f state=active until=%.9f ready=%.9f"),*Id,Now,ShieldEnd,Ready);
    }
    return true;
}

bool ALabCharacter::TryAbility(uint8 Ability, const FVector& Destination)
{
    if (!HasAuthority() || !CanPlay()) return false;
    if (Ability!=0) return Ability>=4 && Ability<=6 && TryTerrainAbility(Ability,Destination);
    const FString Id=FString::Printf(TEXT("ability-%d"),++AbilitySequence);
    RecordEvent(TEXT("ability_request"),TEXT("dash"),Id,SurviveProfile::DashMaxRange,
        SurviveProfile::DashMaxRange/SurviveProfile::DashSpeed,
        SurviveProfile::DashPracticeCooldown);
    return !bRoundEnded && ResolveDash(Id,Destination,false);
}

bool ALabCharacter::ResolveDash(const FString& Id,const FVector& Destination,bool bApproved)
{
    if (!HasAuthority() || !CanPlay()) return false;
    const FString Kind=TEXT("dash");
    const double Range=SurviveProfile::DashMaxRange;
    const double Duration=Range/SurviveProfile::DashSpeed;
    const double Cooldown=SurviveProfile::DashPracticeCooldown;
    const double Now=GetRoundElapsed();
    const bool bInvalidDestination = Destination.ContainsNaN() || FMath::Abs(Destination.X) > 5000. ||
        FMath::Abs(Destination.Y) > 5000. || FMath::Abs(Destination.Z) > 2000. || GetActorLocation().ContainsNaN();
    // The local countdown is display-only for a network-authorized dash.
    const bool bRemote=DashLink.Active();
    const FString Denial = (bDashing || DashLink.Busy()) ? TEXT("busy") :
        !bRemote && Now < NextDashSeconds ? TEXT("cooldown") :
        bInvalidDestination ? TEXT("invalid_destination") : TEXT("");
    if (!Denial.IsEmpty()) { RecordEvent(TEXT("ability_denied"), Kind + TEXT(":") + Denial, Id); return false; }
    FVector Delta = Destination - GetActorLocation();
    Delta.Z = 0;
    if (Delta.IsNearlyZero()) { RecordEvent(TEXT("ability_denied"), Kind + TEXT(":zero_direction"), Id); return false; }
    const float CursorDistance = float(Delta.Size2D());
    const float Distance = float(SurviveSim::ClampDashDistance(CursorDistance, SurviveProfile::DashMinRange, Range));
    if (!FMath::IsFinite(Distance) || Distance <= 0.f)
    { RecordEvent(TEXT("ability_denied"), Kind + TEXT(":invalid_destination"), Id); return false; }
    if (bRemote && !bApproved)
    {
        if (bCaptureFailed || !DashLink.Submit(Id,Destination,Sequence-1,GetRecordingClock()))
        {
            UE_LOG(LogTemp,Error,TEXT("Dash authority unavailable"));
            RecordEvent(TEXT("ability_denied"),TEXT("dash:unavailable"),Id);
        }
        // A pending request is not a grant. A matching G response revalidates
        // local geometry above before running the existing movement code.
        return false;
    }
    CancelAttackOrder();
    RecordEvent(TEXT("ability_grant"), Kind, Id, Range, Duration, Cooldown);
    if (bRoundEnded) return false;
    if (auto* AI = Cast<AAIController>(GetController())) AI->StopMovement();
    StopWalking();
    GetCharacterMovement()->StopMovementImmediately();
    NextDashSeconds = Now + Cooldown;
    DashActivation = Id;
    DashStartSeconds = Now;
    DashStart = GetActorLocation();
    DashDistance = Distance;
    DashDirection = Delta.GetSafeNormal2D();
    // A swept capsule has rounded corners, while the walk planner expands
    // rectangles. Also clip against that planner so a dash cannot strand us.
    const auto Walls=ASurviveArena::RoundLayout();
    auto Clear=[&](double Length) {
        const FVector To=DashStart+DashDirection*Length;
        return SurviveSim::SegmentClear({DashStart.X,DashStart.Y},{To.X,To.Y},SurviveProfile::PathRadius,Walls);
    };
    if (!Clear(Distance))
    {
        double Lo=0.,Hi=Distance;
        for (int32 I=0; I<16; ++I)
        {
            const double Mid=(Lo+Hi)*.5;
            if (Clear(Mid)) Lo=Mid; else Hi=Mid;
        }
        DashDistance=float(FMath::Max(0.,Lo-.25));
        RecordEvent(TEXT("dash_clip"),TEXT("terrain"),Id,Distance,DashDistance);
    }
    bDashing = true;
    GetCharacterMovement()->SetMovementMode(MOVE_Custom);
    RecordEvent(TEXT("ability_start"), Kind, Id, Range, Duration, Cooldown);
    return true;
}

// A contact witness records both relative-motion segments for independent replay.
void ALabCharacter::TraceContact(const FString& Key,FVector P,FVector Q,FVector A,FVector B,
                                double Radius,double Clearance,bool Avoid)
{
    if (!IsRoundActive() || ImpactRows.Num()>=256) return;
    ImpactRows.Add(FString::Printf(TEXT("%s,%llu,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%d\n"),
        *Key,(unsigned long long)ServerTick,GetRoundElapsed(),P.X,P.Y,Q.X,Q.Y,A.X,A.Y,B.X,B.Y,
        Radius,Clearance,int32(Avoid)));
}
void ALabCharacter::SaveContacts()
{
    FString Data=TEXT("key,tick,game_s,px,py,qx,qy,ax,ay,bx,by,radius,clearance,vault\n");
    for (const auto& Row:ImpactRows) Data+=Row;
    const FString Path=CapturePath+TEXT(".contacts.csv");
    if (FPaths::FileExists(Path) || !FFileHelper::SaveStringToFile(Data,*Path,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
        UE_LOG(LogTemp,Error,TEXT("Failed to write contact evidence"));
    UE_LOG(LogTemp,Display,TEXT("Terrain score damage=%d orbs_and_spells=%d hits=%d lives=%d"),TotalDamage,Tags,Hits,Lives());
}
