#include "LabPlayerController.h"
#include "LabCharacter.h"
#include "SurviveArena.h"
#include "AIController.h"
#include "Net/UnrealNetwork.h"
#include "Components/InputComponent.h"
#include "InputCoreTypes.h"
#include "Navigation/PathFollowingComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Slate/SceneViewport.h"
#include "HAL/PlatformTime.h"
#include "LabGameMode.h"
#include "Framework/Application/SlateApplication.h"
#include "InputKeyEventArgs.h"

ALabPlayerController::ALabPlayerController()
{
    bShowMouseCursor = true;
    bEnableClickEvents = true; // HUD recording control; left-click never moves the character.
    bAutoManageActiveCameraTarget = false;
}
void ALabPlayerController::BeginPlay()
{
    Super::BeginPlay();
    BindApplicationActivation();
}
void ALabPlayerController::BindApplicationActivation()
{
    if (!IsLocalController() || ApplicationActivationHandle.IsValid() || !FSlateApplication::IsInitialized()) return;
    ApplicationActivationHandle = FSlateApplication::Get().OnApplicationActivationStateChanged().AddUObject(
        this, &ALabPlayerController::HandleApplicationActivationChanged);
    if (!FSlateApplication::Get().IsActive()) ReleaseMove();
}
void ALabPlayerController::HandleApplicationActivationChanged(bool bIsActive)
{
    if (!IsLocalController()) return;
    // A viewport may retain its internal keyboard focus while the desktop app
    // is inactive. Clear the latch at the event, even if background ticks pause.
    // Activation deliberately does not restore a held movement command.
    if (!bIsActive) { ReleaseMove(); bAttackMoveArmed = false; if (Unit) Unit->Decision.Timing.Clear(); }
}
void ALabPlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();
    BindApplicationActivation();
    InputComponent->BindKey(EKeys::RightMouseButton, IE_Pressed, this, &ALabPlayerController::ClickMove);
    InputComponent->BindKey(EKeys::RightMouseButton, IE_Released, this, &ALabPlayerController::ReleaseMove);
    InputComponent->BindKey(EKeys::S, IE_Pressed, this, &ALabPlayerController::Stop);
    InputComponent->BindKey(EKeys::Q, IE_Pressed, this, &ALabPlayerController::Bolt);
    InputComponent->BindKey(EKeys::E, IE_Pressed, this, &ALabPlayerController::Dash);
    InputComponent->BindKey(EKeys::W, IE_Pressed, this, &ALabPlayerController::Shield);
    InputComponent->BindKey(EKeys::R, IE_Pressed, this, &ALabPlayerController::Anchor);
    InputComponent->BindKey(EKeys::A, IE_Pressed, this, &ALabPlayerController::ArmAttackMove);
    InputComponent->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &ALabPlayerController::AttackAtCursor);
    InputComponent->BindKey(EKeys::F10, IE_Pressed, this, &ALabPlayerController::StopSurgeRecording);
}
void ALabPlayerController::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME_CONDITION(ALabPlayerController, Unit, COND_OwnerOnly);
}
void ALabPlayerController::AssignUnit(ALabCharacter* InUnit)
{
    if (!HasAuthority()) return;
    LastCommandSeconds = -1.;
    Unit = InUnit;
    OnRep_Unit();
}
void ALabPlayerController::OnRep_Unit()
{
    if (Unit && IsLocalController()) SetViewTarget(Unit);
}
void ALabPlayerController::StartReadyRound()
{
    if (!HasAuthority() || !Unit || !Unit->WaitingForReady()) return;
    ReleaseMove();
    bAttackMoveArmed = false;
    if (auto* Mode = GetWorld()->GetAuthGameMode<ALabGameMode>())
    {
        Mode->RestartSurviveRound(this);
        if (Unit) Unit->LeaveWarmup();
    }
}
void ALabPlayerController::ArmAttackMove()
{
    if (Unit && Unit->CanPlay() && HasMovementInputFocus()) bAttackMoveArmed = true;
}
void ALabPlayerController::AttackAtCursor()
{
    if (!bAttackMoveArmed) return;
    bAttackMoveArmed = false;
    FHitResult Hit;
    if (HasAuthority() && HasMovementInputFocus() && Unit && Unit->IsSpillway() &&
        GetHitResultUnderCursor(ECC_Visibility, false, Hit))
    {
        ReleaseMove();
        MarkDecision(TEXT("attack_move"),-1,&Hit.ImpactPoint);
        Unit->AttackMove(Hit.ImpactPoint);
    }
}
void ALabPlayerController::ClickMove()
{
    if (!HasMovementInputFocus()) return;
    bAttackMoveArmed = false;
    if (Unit && Unit->CanPlay() && Unit->IsSpillway() && Unit->HasSight(Unit->DronePosition()))
    {
        const FVector Dummy = Unit->DronePosition();
        FVector2D Feet, Top;
        float MouseX, MouseY;
        if (GetMousePosition(MouseX, MouseY) &&
            ProjectWorldLocationToScreen(Dummy - FVector(0,0,85), Feet, true) &&
            ProjectWorldLocationToScreen(Dummy + FVector(0,0,72), Top, true))
        {
            const float Radius = FMath::Max(9.f, float(FVector2D::Distance(Feet,Top)) * .31f);
            if (FMath::PointDistToSegment(FVector(MouseX,MouseY,0),FVector(Feet,0),FVector(Top,0)) <= Radius)
            {
                ReleaseMove();
                MarkDecision(TEXT("attack"),0,&Dummy);
                Unit->AttackMove(Dummy, true);
                return;
            }
        }
    }
    bMoveHeld = true;
    bHasLastCursorGoal = false;
    SendCursorMove(true);
    NextHeldUpdateSeconds = FPlatformTime::Seconds() + HeldMoveIntervalSeconds;
}
void ALabPlayerController::ReleaseMove()
{
    bMoveHeld = false;
    bHasLastCursorGoal = false;
}
bool ALabPlayerController::HasMovementInputFocus() const
{
    const UGameViewportClient* ViewportClient = GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
    return !bStudyAutomation && IsLocalController() && FSlateApplication::IsInitialized() && FSlateApplication::Get().IsActive() &&
        ViewportClient && ViewportClient->Viewport && ViewportClient->Viewport->HasFocus();
}
void ALabPlayerController::PlayerTick(float DeltaTime)
{
    Super::PlayerTick(DeltaTime);
    // Losing focus/releasing the physical key cancels the latch. Regaining focus
    // or keeping RMB down after S cannot restart updates without a new press.
    if (bMoveHeld)
    {
        if (!HasMovementInputFocus() || !IsInputKeyDown(EKeys::RightMouseButton)) ReleaseMove();
        else
        {
            const double Now = FPlatformTime::Seconds();
            if (Now >= NextHeldUpdateSeconds)
            {
                NextHeldUpdateSeconds = Now + HeldMoveIntervalSeconds;
                SendCursorMove(false); // No catch-up commands after a stalled frame.
            }
        }
    }
}
void ALabPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (ApplicationActivationHandle.IsValid())
    {
        if (FSlateApplication::IsInitialized())
            FSlateApplication::Get().OnApplicationActivationStateChanged().Remove(ApplicationActivationHandle);
        ApplicationActivationHandle.Reset();
    }
    Super::EndPlay(EndPlayReason);
}
bool ALabPlayerController::InputKey(const FInputKeyEventArgs& Params)
{
    if (Unit && Unit->Decision.Timing.Active() && !Params.bIsTouchEvent &&
        (Params.Event==IE_Pressed || Params.Event==IE_DoubleClick))
    {
        const uint64 Entry=FPlatformTime::Cycles64();
        const int32 Kind=Params.Key==EKeys::RightMouseButton?0:Params.Key==EKeys::S?1:
            Params.Key==EKeys::Q?2:Params.Key==EKeys::E?3:Params.Key==EKeys::W?4:Params.Key==EKeys::R?5:-1;
        const auto* Client=GetWorld()?GetWorld()->GetGameViewport():nullptr;
        if (Kind>=0 && !Params.IsSimulatedInput() && Client && Params.Viewport==Client->Viewport && HasMovementInputFocus())
            Unit->Decision.Timing.Edge(Kind,Params.EventTimestamp,Entry,false);
    }
    return Super::InputKey(Params);
}
void ALabPlayerController::PostProcessInput(const float DeltaTime,const bool bGamePaused)
{
    Super::PostProcessInput(DeltaTime,bGamePaused);
    if (Unit && Unit->Decision.Timing.Active()) Unit->Decision.Timing.Clear();
}
FSurviveCursor ALabPlayerController::SampleCursor(bool bFocused,const FVector* Goal) const
{
    FSurviveCursor Sample;
    if (!bFocused || !Unit || !Unit->IsRoundActive() || !Unit->Decision.CursorEnabled()) return Sample;
    float X,Y;
    int32 Width=0, Height=0;
    GetViewportSize(Width,Height);
    if (!GetMousePosition(X,Y) || !(X>=0.f && Y>=0.f && X<Width && Y<Height)) return Sample;
    Sample.Width=Width;
    Sample.Height=Height;
    Sample.X=X;
    Sample.Y=Y;
    if (Goal && !Goal->ContainsNaN())
    {
        // The selected dummy's center for a target click, otherwise the
        // original ground point before any wall, range or dash adjustment.
        Sample.HasGoal=true;
        Sample.GoalX=Goal->X;
        Sample.GoalY=Goal->Y;
    }
    return Sample;
}
bool ALabPlayerController::SampleDecisionView()
{
    const bool Focus=HasMovementInputFocus();
    if (Focus && Unit) Unit->Decision.CursorInView(SampleCursor(Focus,nullptr));
    return Focus;
}
void ALabPlayerController::MarkDecision(const TCHAR* Origin,int32 Kind,const FVector* Goal)
{
    if (Unit && Unit->Decision.Enabled())
    {
        const bool Focus=HasMovementInputFocus();
        Unit->Decision.Timing.Select(Kind,Focus);
        Unit->Decision.Dispatch(Origin,Focus,SampleCursor(Focus,Goal));
    }
}
bool ALabPlayerController::CursorGround(FVector& Point, bool bWalk) const
{
    FHitResult Hit;
    if (bWalk && GetHitResultUnderCursor(ECC_Visibility,false,Hit) && Hit.bBlockingHit)
    {
        Point=Hit.ImpactPoint;
        return true;
    }
    // Aimed casts use the ground plane even over actors. A mouse past the
    // edge of the floor still gives a steering direction.
    float X,Y;
    return GetMousePosition(X,Y) && AimAtPixel(FVector2D(X,Y),Point);
}
bool ALabPlayerController::AimAtPixel(const FVector2D& Pixel,FVector& Point) const
{
    FVector Eye,Ray;
    if (!DeprojectScreenPositionToWorld(Pixel.X,Pixel.Y,Eye,Ray) || Ray.Z>=-1.e-4) return false;
    double Height=0.;
    for (int32 I=0;I<4;++I)
    {
        Point=Eye+Ray*((Height-Eye.Z)/Ray.Z);
        Height=ASurviveArena::OnFloor(Point).Z-SurviveSim::PawnCenterAboveFloor;
    }
    return !Point.ContainsNaN();
}

void ALabPlayerController::SendCursorMove(bool bForce)
{
    FVector Point;
    if (CursorGround(Point,true))
    {
        const double Now = FPlatformTime::Seconds();
        const bool bSameGoal = bHasLastCursorGoal && FVector::DistSquared2D(Point, LastCursorGoal) <= FMath::Square(HeldGoalToleranceCm);
        // Occasional unchanged-goal retry permits recovery from a throttled or
        // initially unreachable press without issuing a new path every tick.
        if (!bForce && bSameGoal && Now - LastCursorCommandSeconds < UnchangedGoalRetrySeconds) return;
        MarkDecision(bForce ? TEXT("press") : bSameGoal ? TEXT("retry") : TEXT("held"),bForce?0:-1,&Point);
        ServerCommand(Point, false);
        LastCursorGoal = Point;
        bHasLastCursorGoal = true;
        LastCursorCommandSeconds = Now;
    }
}
void ALabPlayerController::Stop()
{
    if (bStudyAutomation) return;
    bAttackMoveArmed = false;
    ReleaseMove();
    MarkDecision(TEXT("stop"),1);
    ServerCommand(FVector::ZeroVector, true);
}
void ALabPlayerController::StopSurgeRecording()
{
    // Recording control is separate from movement and remains available during
    // scripted study windows. It cannot stop gameplay or another game process.
    if (!IsLocalController() || !HasAuthority()) return;
    if (auto* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<ALabGameMode>() : nullptr) Mode->StopRecorder();
}
void ALabPlayerController::Shield() { AbilityAtCursor(4); }
void ALabPlayerController::Anchor() { AbilityAtCursor(5); }
void ALabPlayerController::Bolt() { AbilityAtCursor(6); }
void ALabPlayerController::Dash() { AbilityAtCursor(0); }
void ALabPlayerController::SetStudyAutomation(bool bEnabled)
{
    if (!HasAuthority() || !IsLocalController() || bStudyAutomation == bEnabled) return;
    bStudyAutomation = bEnabled;
    ReleaseMove();
    bAttackMoveArmed = false;
    if (bEnabled)
    {
        MarkDecision(TEXT("boundary"));
        ServerCommand(FVector::ZeroVector, true);
    }
}
void ALabPlayerController::RunStudyAction(int32 Action, const FVector* Goal)
{
    if (!Unit || !Unit->IsRoundActive() || !bStudyAutomation || !HasAuthority() || !IsLocalController()) return;
    MarkDecision(TEXT("script"));
    switch (Action)
    {
    case 0: if (Goal) ServerCommand(*Goal, false); break;
    case 2: ServerAbility(0, Goal ? *Goal : FVector(900,700,90)); break;
    case 4: ServerCommand(FVector::ZeroVector, true); break;
    case 6: Unit->AttackMove(Goal ? *Goal : Unit->DronePosition(), !Goal); break;
    case 8: case 9: case 10:
        ServerAbility(uint8(Action-4), Goal ? *Goal : Unit->DronePosition());
        break;
    }
}
void ALabPlayerController::AbilityAtCursor(uint8 Ability)
{
    if (!HasMovementInputFocus()) return;
    bAttackMoveArmed = false;
    FVector Point=FVector::ZeroVector;
    if (Ability!=4 && !CursorGround(Point,false)) return;
    // Edge kinds identify the physical key, independently of the server ability ID.
    MarkDecision(TEXT("ability"),Ability==6 ? 2 : Ability==0 ? 3 : Ability,Ability==4 ? nullptr : &Point);
    ServerAbility(Ability, Point);
    if (Ability==0) bHasLastCursorGoal=false;
}
void ALabPlayerController::ServerAbility_Implementation(uint8 Ability, FVector_NetQuantize Destination)
{
    if (Unit && Unit->HasAuthority()) Unit->TryAbility(Ability, FVector(Destination));
    if (Unit) Unit->Decision.ClearPending();
}
void ALabPlayerController::ServerCommand_Implementation(FVector_NetQuantize Destination, bool bStop)
{
    if (!Unit || !Unit->HasAuthority() || !Unit->CanPlay()) return;
    auto* AI = Cast<AAIController>(Unit->GetController());
    if (!AI) return;
    const FVector Goal(Destination);
    const bool bInvalidGoal = !bStop && (Goal.ContainsNaN() || FMath::Abs(Goal.X) > 5000.f ||
        FMath::Abs(Goal.Y) > 5000.f || FMath::Abs(Goal.Z) > 2000.f);
    // A rejected non-finite request must not poison the entire JSONL capture.
    // Stop ignores the destination. Denials preserve why no move was granted.
    Unit->RecordEvent(TEXT("command_request"), bStop ? TEXT("stop") : TEXT("move"), TEXT(""),
        bStop || bInvalidGoal ? 0. : Goal.X, bStop || bInvalidGoal ? 0. : Goal.Y);
    if (bInvalidGoal) { Unit->RecordEvent(TEXT("command_denied"), TEXT("invalid_destination")); return; }
    // Stops remain available even when movement requests are throttled.
    if (bStop)
    {
        Unit->CancelAttackOrder();
        AI->StopMovement();
        Unit->StopWalking();
        Unit->RecordEvent(TEXT("command_stop"), TEXT("stop"));
        return;
    }
    const double Now = Unit->GetRoundElapsed();
    if (Now - LastCommandSeconds < .015) { Unit->RecordEvent(TEXT("command_denied"), TEXT("throttled")); return; }
    LastCommandSeconds = Now;
    FVector Accepted=Goal;
    bool bAccepted = Unit->MoveToGoal(Goal);
    if (!bAccepted && !ASurviveArena::IsWalkable(Goal,SurviveProfile::PathRadius))
    {
        const FVector Start=Unit->GetActorLocation();
        constexpr double Limit=ASurviveArena::HalfExtent-SurviveProfile::PathRadius-1.;
        Accepted.X=FMath::Clamp(Goal.X,-Limit,Limit);
        Accepted.Y=FMath::Clamp(Goal.Y,-Limit,Limit);
        if (!ASurviveArena::IsWalkable(Accepted,SurviveProfile::PathRadius))
        {
            const double Fraction=SurviveSim::WallContact({Start.X,Start.Y},{Accepted.X,Accepted.Y},
                SurviveProfile::PathRadius,ASurviveArena::RoundLayout());
            const double Travel=FVector::Dist2D(Start,Accepted)*Fraction;
            Accepted=Start+(Accepted-Start).GetSafeNormal2D()*FMath::Max(0.,Travel-1.);
        }
        Accepted=ASurviveArena::OnFloor(Accepted);
        bAccepted=FVector::DistSquared2D(Start,Accepted)>1. && Unit->MoveToGoal(Accepted);
        if (bAccepted)
            Unit->RecordEvent(TEXT("command_adjust"),TEXT("terrain"),TEXT(""),Goal.X,Goal.Y,Accepted.X,Accepted.Y);
        else Accepted=Goal;
    }
    if (bAccepted) Unit->CancelAttackOrder();
    Unit->RecordEvent(bAccepted ? TEXT("command_grant") : TEXT("command_denied"),
        bAccepted ? TEXT("move") : TEXT("unreachable"), TEXT(""), Accepted.X, Accepted.Y);
}
