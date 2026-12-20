#include "SurviveHUD.h"
#include "SurviveCapture.h"
#include "LabPlayerController.h"
#include "LabCharacter.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "BatchedElements.h"
#include "CanvasItem.h"
#include "CanvasTypes.h"
#include "Containers/StaticArray.h"
#include "Fonts/SlateFontInfo.h"
#include "Engine/Engine.h"
#include "SurviveProfile.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "SceneView.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "SurviveThreat.h"
#include "SurviveArena.h"
#include "Misc/App.h"
#include "Misc/Parse.h"
#include "Misc/CommandLine.h"

namespace
{
    const FLinearColor BoltGold(1.f,.74f,.15f), ShieldBlue(.26f,.77f,1.f),
        DashMint(.32f,1.f,.70f), RootLilac(.76f,.55f,1.f),
        Flame(1.f,.27f,.045f), Fissure(1.f,.15f,.58f), HookCyan(.08f,.78f,1.f);

    // Early, thin rim for the next landing only. Keep the final 200 ms
    // emphasis intact, including the same cue just beyond cover.
    constexpr double LandingPreviewSeconds=.40;
    float LandingStroke(double Remaining)
    {
        return Remaining<=.20 ? 1.6f+float(1.-Remaining/.20)*1.5f
            : 1.f+.6f*float((LandingPreviewSeconds-Remaining)/(LandingPreviewSeconds-.20));
    }

    enum class ESpillIcon { Hook, Bomb, Rupture, Bolt, Shield, Dash, Root };

    // UE's small/medium/large fallbacks are all 10 pt. Enlarging a Canvas
    // text item stretches those cached glyphs. Request the intended face
    // and size instead, then snap the text origin to the pixel grid.
    void PaintLabel(UCanvas* Target, const FString& Copy, double X, double MidY,
                    float Pixels, FLinearColor Ink, bool Strong=false, bool Center=false)
    {
        const UFont* Font=GEngine->GetMediumFont();
        if (!Font || Copy.IsEmpty()) return;
        static const FName Regular(TEXT("Regular")), Bold(TEXT("Bold"));
        const float Points=float(FMath::Max(1,FMath::RoundToInt(Pixels*.75f)));
        const FSlateFontInfo Face(Font,Points,Strong ? Bold : Regular);
        FCanvasTextStringViewItem Item(
            FVector2D(FMath::RoundToInt(X),FMath::RoundToInt(MidY)),FStringView(Copy),Face,Ink);
        Item.bCentreX=Center;
        Item.bCentreY=true;
        Target->DrawItem(Item);
    }

    // Menu-only stills of the field art. These use local display coordinates,
    // never a live actor or a future destination from the simulation.
    void PaintPreview(UCanvas* Target, ESpillIcon Icon, FVector2D Center, float K)
    {
        const FLinearColor Core(.98f,.98f,.89f), Iron(.008f,.043f,.08f), Brass(1.f,.56f,.12f);
        auto Point=[&](double X,double Y) { return Center+FVector2D(X,Y)*K; };
        auto Stroke=[&](double X,double Y,double A,double B,float Weight,FLinearColor Hue) {
            Target->K2_DrawLine(Point(X,Y),Point(A,B),FMath::Max(1.f,Weight*K),Hue);
        };
        auto Oval=[&](double X,double Y,double W,double H,float Weight,FLinearColor Hue,int N=32) {
            for (int I=0; I<N; ++I) {
                const double A=2.*PI*I/N, B=2.*PI*(I+1)/N;
                Stroke(X+W*FMath::Cos(A),Y+H*FMath::Sin(A),X+W*FMath::Cos(B),Y+H*FMath::Sin(B),Weight,Hue);
            }
        };
        if (Icon==ESpillIcon::Hook) {
            // The cyan contact rim surrounds the swept arms and brass eye.
            Oval(4,0,29,23,1.3f,HookCyan);
            const FLinearColor Steel(.035f,.33f,.48f);
            for (int S : {-1,1}) {
                const FLinearColor Edge=S<0 ? HookCyan : Steel;
                Stroke(-37,0,-19,S*2,1.7f,Steel);
                Stroke(27,0,22,S*8,6.5f,Edge);
                Stroke(22,S*8,15,S*14,6.f,Edge);
                Stroke(15,S*14,6,S*17,5.f,Edge);
                Stroke(6,S*17,-3,S*19,3.5f,Core);
                Stroke(-3,S*19,7,S*12,2.5f,HookCyan);
                Stroke(-5,0,-5,S*10,4.f,Brass);
            }
            Stroke(-14,0,26,0,7,Steel);
            Stroke(-14,0,26,0,1.7f,Core);
            Oval(-16,0,4.4,4.4,2.6f,Brass,16);
        } else if (Icon==ESpillIcon::Bomb) {
            Oval(4,14,29,9,1.6f,Flame);
            Stroke(-6,14,6,14,4.f,Iron);
            Stroke(-11,-9,4,-9,21.f,FLinearColor(.068f,.026f,.017f));
            Oval(-4,-9,12,12,2.6f,Flame);
            for (int S : {-1,1}) Stroke(-8,-9+S*6,2,-9,2.1f,Core);
            Stroke(3,-19,9,-24,2.3f,Core);
            Stroke(9,-24,16,-22,2.6f,BoltGold);
        } else if (Icon==ESpillIcon::Rupture) {
            Oval(0,0,32,21,2.f,Fissure);
            for (int I=0; I<7; ++I) {
                const double A=I*2.*PI/7., C=FMath::Cos(A), S=FMath::Sin(A);
                const double X=32*(.47*C-.15*S), Y=21*(.47*S+.15*C);
                Stroke(4*C,2.5*S,X,Y,1.7f,Fissure);
                Stroke(X,Y,27*C,17.6*S,1.6f,Fissure);
                Stroke(X,Y,27*C-8.6*S,17.6*S+5.7*C,1.2f,Fissure);
                Stroke(X,Y,X+3*C,Y+2*S,2.f,Core);
            }
        } else if (Icon==ESpillIcon::Bolt) {
            Oval(0,0,25,17,1.4f,BoltGold);
            Stroke(-27,0,21,0,4.8f,FLinearColor(.46f,.24f,.03f));
            for (int S : {-1,1}) {
                Stroke(-22,S*5,6,S*2,1.3f,BoltGold);
                Stroke(1,S*9,22,0,2.f,BoltGold);
            }
            Stroke(-2,0,20,0,6,BoltGold);
            Stroke(-6,0,24,0,2.6f,Core);
        } else if (Icon==ESpillIcon::Shield) {
            Oval(0,0,17,11,1.8f,ShieldBlue,12);
            Oval(0,6,8,4,1.3f,DashMint,16);
            for (int S : {-1,1}) {
                Stroke(S*17,0,S*9,-12,1.5f,ShieldBlue);
                Stroke(S*17,0,S*9,12,1.5f,ShieldBlue);
            }
            Stroke(-9,-12,9,-12,1.5f,ShieldBlue);
            Stroke(-9,12,9,12,1.5f,ShieldBlue);
        } else if (Icon==ESpillIcon::Dash) {
            for (int S : {-1,1}) Stroke(-25,S*2,12,S*9,1.6f,DashMint);
            Stroke(-25,0,16,0,2.8f,Core);
            Oval(16,0,8,7,1.8f,DashMint,16);
        } else {
            Oval(0,0,24,17,1.4f,RootLilac);
            for (int S : {-1,1}) {
                Stroke(-25,S*7,6,S*4,1.9f,FLinearColor(.28f,.17f,.49f));
                Stroke(-11,0,4,S*11,2.7f,RootLilac);
                Stroke(4,S*11,22,0,2.7f,RootLilac);
                Stroke(10,S*4,3,0,1.8f,Core);
            }
            Stroke(-5,0,13,0,2.5f,Core);
        }
    }

}

void ASurviveHUD::DrawCooldowns(ALabCharacter* Unit)
{
    // A fixed two-column block leaves more floor visible below the player.
    // Keep the reviewer's occlusion mask in sync with these exact bounds.
    const float Cell=FMath::Clamp((Canvas->SizeX-32.f)/2.f,40.f,96.f);
    const float K=Cell/96.f;
    const FLinearColor Idle(.014f,.031f,.043f,.95f), Ink(.005f,.018f,.025f);
    const FLinearColor Muted(.56f,.67f,.72f), Track(.057f,.104f,.117f);
    auto Slot=[&](int32 I,const TCHAR* Key,const TCHAR* Name,FLinearColor Tint,
                  double CD,double Duration,double Active=0.) {
        const float X=Canvas->SizeX-16.f+(I%2-2)*Cell;
        const float Top=Canvas->SizeY-104.f+(I/2)*48.f;
        const bool Live=Active>0., Ready=CD<=0.;
        const FLinearColor Accent=Ready || Live ? Tint : Muted;
        DrawRect(Live ? FLinearColor(.023f,.134f,.23f,.98f) : Idle,X,Top,Cell-3,44);
        DrawRect(Ready || Live ? Tint : Track,X+6*K,Top+7,25*K,25);
        PaintLabel(Canvas,Key,X+18.5*K,Top+19,16*K,Ready || Live ? Ink : Muted,true,true);
        PaintLabel(Canvas,Live ? TEXT("Active") : Name,X+38*K,Top+11,14*K,Accent,true);
        const double Remaining=Live ? Active : CD;
        const FString State=Live || !Ready ?
            FString::Printf(TEXT("%.1f s"),FMath::CeilToInt(Remaining*10.)/10.) : FString(TEXT("Ready"));
        PaintLabel(Canvas,State,X+38*K,Top+28,13*K,FLinearColor::White,!Ready);
        DrawRect(Track,X,Top+41,Cell-3,3);
        DrawRect(Tint,X,Top+41,(Cell-3)*float(FMath::Clamp(1.-CD/Duration,0.,1.)),3);
    };
    using namespace SurviveProfile;
    Slot(0,TEXT("Q"),TEXT("Bolt"),BoltGold,Unit->QLeft(),Spells[uint8(ESpell::Bolt)].Cooldown);
    Slot(1,TEXT("W"),TEXT("Shield"),ShieldBlue,Unit->ShieldCooldown(),8.,Unit->ShieldLeft());
    Slot(2,TEXT("E"),TEXT("Dash"),DashMint,Unit->GetDashCooldown(),DashPracticeCooldown);
    Slot(3,TEXT("R"),TEXT("Root"),RootLilac,Unit->RLeft(),Spells[uint8(ESpell::Anchor)].Cooldown);
}

void ASurviveHUD::Burst(FVector Center,double Radius,bool Rupture)
{
    // A landing inside terrain can still touch the player. Snapshot the impact
    // here, so moving after the server check cannot reveal a hidden miss.
    const auto* PC=Cast<ALabPlayerController>(PlayerOwner);
    const auto* Unit=PC ? PC->GetUnit() : nullptr;
    const bool Contact=Unit && FVector::Dist2D(Unit->GetActorLocation(),Center)<=Radius+SurviveProfile::HitRadius;
    if (GetWorld()) Pops.Add(FPop{Center,Radius,GetWorld()->GetTimeSeconds(),Rupture,Contact,false});
}

void ASurviveHUD::Bounce(FVector Center)
{
    const auto* PC=Cast<ALabPlayerController>(PlayerOwner);
    const auto* Unit=PC ? PC->GetUnit() : nullptr;
    if (Unit && GetWorld() && Unit->HasSight(Center))
        Pops.Add(FPop{Center,0.,GetWorld()->GetTimeSeconds(),false,false,true});
}

void ASurviveHUD::DrawSpillway(ALabCharacter* Unit)
{
    if ((!Unit->CanPlay() && Pops.IsEmpty()) || !FApp::CanEverRender() || FParse::Param(FCommandLine::Get(), TEXT("NullRHI"))) return;
    if (Unit->CanPlay() && Unit->Decision.Enabled()) Unit->Decision.Begin(Canvas->SizeX,Canvas->SizeY);
    if (Unit->CanPlay() && ViewSession != Unit->GetOperatorSessionId())
    {
        ViewSession = Unit->GetOperatorSessionId();
        Pops.Reset();
        DamageTicks.Reset();
        SeenDamage=0;
        ScoreGain=0;
        ScoreAt=-1.;
        Unit->RecordEvent(TEXT("view_begin"), TEXT("hud"), TEXT("viewport"), Canvas->SizeX, Canvas->SizeY);
    }
    // A single camera transform serves every vertex in this HUD submission.
    // Use the same constrained viewport and post-process as ProjectWorldLocationToScreen.
    const ULocalPlayer* Local=PlayerOwner->GetLocalPlayer();
    FSceneViewProjectionData Projection;
    // Still visit every active cue on a lost view so its visibility can end.
    const bool CanProject=Local && Local->ViewportClient &&
        Local->GetProjectionData(Local->ViewportClient->Viewport,Projection);
    const FMatrix ViewProjection=CanProject ? Projection.ComputeViewProjectionMatrix() : FMatrix::Identity;
    const FIntRect Rect=CanProject ? Projection.GetConstrainedViewRect() : FIntRect(0,0,0,0);
    const FVector2D OriginOffset(Rect.Min);
    auto ProjectPoint = [&](const FVector& World,FVector2D& Out) {
        if (!CanProject || !FSceneView::ProjectWorldToScreen(World,Rect,ViewProjection,Out)) return false;
        Out-=OriginOffset;
        return PlayerOwner->PostProcessWorldToScreen(World,Out,true);
    };
    auto Surface=[](FVector P,double Lift) {
        P.Z=ASurviveArena::OnFloor(P).Z-SurviveSim::PawnCenterAboveFloor+Lift;
        return P;
    };
    // Clip each submitted stroke. A visible fragment has a valid screen-space
    // witness even when the projected world center is outside the viewport.
    auto ClipStroke=[&](FVector2D A,FVector2D B,FVector2D& Start,FVector2D& Finish) {
        if (A.ContainsNaN() || B.ContainsNaN()) return false;
        // Most ring segments lie entirely inside the viewport.
        if (FMath::Min(A.X,B.X)>=.5 && FMath::Max(A.X,B.X)<=Canvas->SizeX-.5 &&
            FMath::Min(A.Y,B.Y)>=.5 && FMath::Max(A.Y,B.Y)<=Canvas->SizeY-.5) {
            Start=A;
            Finish=B;
            return (B-A).SizeSquared()>.0001;
        }
        double Enter=0., Leave=1.;
        for (int32 Axis=0;Axis<2;++Axis)
        {
            const double Low=.5, High=(Axis ? Canvas->SizeY : Canvas->SizeX)-.5;
            const double Origin=Axis ? A.Y : A.X;
            const double Step=Axis ? B.Y-A.Y : B.X-A.X;
            if (FMath::Abs(Step)<1.e-9) {
                if (Origin<Low || Origin>High) return false;
                continue;
            }
            const double P=(Low-Origin)/Step, Q=(High-Origin)/Step;
            Enter=FMath::Max(Enter,FMath::Min(P,Q));
            Leave=FMath::Min(Leave,FMath::Max(P,Q));
            if (Enter>=Leave) return false;
        }
        Start=A+(B-A)*Enter;
        Finish=A+(B-A)*Leave;
        return (Finish-Start).SizeSquared()>.0001;
    };
    // 64 and 96 segments share a 192-entry unit circle. Cache directions
    // only. World position and terrain height are still resolved per frame.
    static const auto Directions=[] {
        TStaticArray<FVector,192> Values;
        for (int32 I=0;I<192;++I) {
            const double A=2.*PI*I/192.;
            Values[I]=FVector(FMath::Cos(A),FMath::Sin(A),0.);
        }
        return Values;
    }();
    auto Ring = [&](FVector Center,double Radius,FLinearColor Color,float Stroke,
                    FVector2D* Witness=nullptr,bool Outline=false) {
        if (!CanProject || !Canvas->Canvas) return false;
        // Same batch and drawing order as FCanvasLineItem::Draw. Look up
        // the batch once for the ring instead of once per stroke.
        FBatchedElements* Lines=Canvas->Canvas->GetBatchedElements(FCanvas::ET_Line);
        const FHitProxyId Proxy=Canvas->Canvas->GetHitProxyId();
        // Drape each vertex over the ramp at its own XY, conserving the simulation radius.
        const double Lift=Center.Z-Surface(Center,0.).Z;
        const int32 Steps=Radius>120.?96:64;
        FVector2D Prev{};
        bool ValidPrev=false,Painted=false;
        for (int32 I=0;I<=Steps;++I)
        {
            const FVector Offset=Directions[(I%Steps)*(192/Steps)]*Radius;
            FVector2D Here{},A{},B{};
            const bool Valid=ProjectPoint(Surface(Center+Offset,Lift),Here);
            if (ValidPrev && Valid && ClipStroke(Prev,Here,A,B)) {
                const FVector From(A,0.), To(B,0.);
                if (Outline)
                    Lines->AddLine(From,To,FLinearColor(.01f,.06f,.07f),Proxy,Stroke+1.7f);
                Lines->AddLine(From,To,Color,Proxy,Stroke);
                if (!Painted && Witness) *Witness=(A+B)*.5;
                Painted=true;
            }
            if (Valid) Prev=Here;
            ValidPrev=Valid;
        }
        return Painted;
    };
    auto Segment=[&](FVector A,FVector B,float Width,FLinearColor Ink) {
        FVector2D P{},Q{},U{},V{};
        if (ProjectPoint(A,P) && ProjectPoint(B,Q) && ClipStroke(P,Q,U,V))
            Canvas->K2_DrawLine(U,V,Width,Ink);
    };
    auto DrawImpacts=[&]() {
        // Effects start on authoritative resolution, independent of render cadence.
        const double WorldTime=GetWorld()->GetTimeSeconds();
        Pops.RemoveAll([&](const FPop& P){ return WorldTime-P.Start>.30 || P.Start>WorldTime; });
        for (const auto& Pop : Pops) {
            if (!Pop.Contact && !Unit->HasSight(Pop.Center)) continue;
            if (Pop.Hop) {
                // Debris at the landing that just happened. This is not a blast.
                const double U=(WorldTime-Pop.Start)/.145;
                if (U<1.) {
                    for (int I=0; I<5; ++I) {
                        const double A=PI*.4*I;
                        const FVector V(FMath::Cos(A),FMath::Sin(A),0.);
                        Segment(Surface(Pop.Center+V*(15.+U*52.),6.),
                                Surface(Pop.Center+V*(34.+U*33.),8.+34.*FMath::Sin(U*PI)),
                                float(3.-U*2.),I%2 ? BoltGold : Flame);
                    }
                }
                continue;
            }
            const double T=FMath::Clamp((WorldTime-Pop.Start)/.30,0.,1.);
            const FLinearColor Hue=Pop.Rupture ? Fissure : Flame;
            const float Fade=float(1.-T);
            const FLinearColor Ink(Hue.R*Fade,Hue.G*Fade,Hue.B*Fade);
            if (!Pop.Rupture) Ring(Surface(Pop.Center,6.),Pop.Radius,Ink,3.f);
            for (int I=0;I<10;++I) {
                const double A=PI*.2*I;
                const FVector V(FMath::Cos(A),FMath::Sin(A),0.), Side(-V.Y,V.X,0.);
                if (Pop.Rupture) {
                    const FVector Base=Pop.Center+V*(Pop.Radius*(I%2?.75:.39));
                    const FVector Tip=Surface(Base+V*10.,(I%2?140.:196.)*FMath::Sin(PI*FMath::Sqrt(T)));
                    for (int S : {-1,1}) Segment(Surface(Base+Side*(16.*S),6.),Tip,3.6f,Ink);
                } else {
                    Segment(Surface(Pop.Center+V*(T*.79*Pop.Radius),8.),
                            Surface(Pop.Center+V*(Pop.Radius*(.6+.4*T)),18.+48.*Fade),3.5f,I%2?Ink:BoltGold);
                }
            }
        }
    };
    // Lethal contacts end play before the next draw. Retain their impact
    // briefly without generating any new observations after recording stops.
    if (!Unit->CanPlay()) { DrawImpacts(); return; }
    const double Now=Unit->GetRoundElapsed();
    const FVector SelfPos=Unit->GetActorLocation();
    const FVector Feet=Surface(SelfPos,4.);
    const FVector Dummy=Unit->DronePosition();
    FVector2D DummyLabel{};
    const bool SeeDummy=Unit->HasSight(Dummy) && ProjectPoint(Surface(Dummy,158),DummyLabel);
    const double Range=Unit->AutoRange();
    const bool CanReach=SeeDummy && FVector::DistSquared2D(Dummy,SelfPos)<=Range*Range;
    Ring(Feet,Range,CanReach ? FLinearColor(.19f,.51f,.43f) : FLinearColor(.12f,.24f,.26f),1.f);
    // Use the combat disk, independent of the model and navigation radii.
    Ring(Feet,SurviveProfile::HitRadius,FLinearColor(.65f,1.f,.84f),1.9f,nullptr,true);
    if (Unit->IsDashing()) {
        const FVector Tail=Unit->DashOrigin();
        const FVector Forward=(SelfPos-Tail).GetSafeNormal2D();
        const FVector Side(-Forward.Y,Forward.X,0.);
        for (int S : {-1,0,1}) {
            const FVector Start=Surface(Tail+Side*(S*12.),29.);
            const FVector End=Surface(SelfPos+Side*(S*44.),36.);
            Segment(Start,End,S==0?4.f:2.f,S==0?FLinearColor::White:DashMint);
        }
    }
    const double Shield=Unit->ShieldLeft();
    if (Shield>0.) {
        // The ward follows the body. The ground ring remains the true contact disk.
        for (int I=0;I<12;++I) {
            const double A=PI*I/6.+Now*2., B=A+PI/6.;
            const FVector U(FMath::Cos(A)*79.,FMath::Sin(A)*79.,0.);
            const FVector V(FMath::Cos(B)*79.,FMath::Sin(B)*79.,0.);
            Segment(SelfPos+U,SelfPos+V,2.4f,ShieldBlue);
            if (I%3==0) {
                Segment(SelfPos+U,SelfPos+U*.63+FVector(0,0,75),1.7f,ShieldBlue);
                Segment(SelfPos+U,SelfPos+U*.63-FVector(0,0,65),1.7f,ShieldBlue);
            }
        }
    }
    FVector2D Head;
    if (ProjectPoint(SelfPos+FVector(0,0,119.),Head)) {
        if (Unit->Decision.Enabled()) Unit->Decision.Self(Head);
        DrawRect(FLinearColor(.01f,.03f,.046f,.94f),Head.X-31,Head.Y-20,62,20);
        PaintLabel(Canvas,Shield>0.?TEXT("SHIELD"):TEXT("YOU"),Head.X,Head.Y-12,
                   12,Shield>0.?ShieldBlue:DashMint,true,true);
        DrawRect(Shield>0.?ShieldBlue:DashMint,Head.X-31,Head.Y-3,62*float(Shield>0.?Shield/.75:1.),3);
    }
    FVector2D Orb;
    if (Unit->HasAttackOrb() && Unit->HasSight(Unit->AttackOrbPosition()) && ProjectPoint(Unit->AttackOrbPosition(),Orb)) {
        auto Disc=[&](int Radius,FLinearColor Color) {
            for (int Y=-Radius;Y<=Radius;++Y) {
                const float Width=FMath::Sqrt(float(Radius*Radius-Y*Y));
                DrawRect(Color,Orb.X-Width,Orb.Y+Y,2*Width+1,1);
            }
        };
        Disc(9,FLinearColor(.08f,.8f,.54f,.5f));
        Disc(6,FLinearColor(.45f,1.f,.76f));
        Disc(3,FLinearColor(1.f,1.f,.95f));
    }
    if (Unit->ShieldFeedback()>0. && ProjectPoint(SelfPos+FVector(0,0,156),Head))
        PaintLabel(Canvas,TEXT("BLOCKED"),Head.X,Head.Y-18+12*Unit->ShieldFeedback(),14,ShieldBlue,true,true);
    // Preserve simultaneous scoring events as one summed tick. A later score
    // must not overwrite one still floating above the target.
    if (Unit->TotalDamage>SeenDamage) {
        ScoreGain=Unit->TotalDamage-SeenDamage;
        ScoreAt=Now;
        if (SeeDummy) DamageTicks.Add(FDamageTick{ScoreGain,Now,Unit->Tags%3,Dummy});
    }
    SeenDamage=Unit->TotalDamage;
    DamageTicks.RemoveAll([&](const FDamageTick& T){ return Now-T.Start>.72 || T.Start>Now; });
    if (SeeDummy) {
        const double Root=Unit->RootLeft();
        Ring(Surface(Dummy,4.),SurviveProfile::HitRadius,Root>0. ? RootLilac : FLinearColor(1.f,.70f,.44f),
             Root>0. ? 2.4f : 1.6f,nullptr,true);
        if (Root>0.) {
            const float X=DummyLabel.X-47, Y=DummyLabel.Y-26;
            const FLinearColor Dark(.018f,.01f,.045f,.94f);
            DrawRect(Dark,X,Y,94,26);
            PaintLabel(Canvas,FString::Printf(TEXT("ROOT  %.1fs"),FMath::CeilToInt(10.*Root)/10.),
                       X+47,Y+9,13,RootLilac,true,true);
            DrawRect(RootLilac,X+2,Y+18,90*float(Root/1.5),6);
            for (int I=1;I<6;++I) DrawRect(Dark,X+2+15*I,Y+18,1,6);
            for (int I=0;I<4;++I) {
                const FVector Radial(FMath::Cos(PI*I*.5),FMath::Sin(PI*I*.5),0.);
                Segment(Surface(Dummy+Radial*SurviveProfile::HitRadius,4.),Surface(Dummy+Radial*32.,66.),3.f,RootLilac);
            }
        }
        for (const auto& DamageTick : DamageTicks) {
            const double Age=Now-DamageTick.Start;
            // An impact stays where damage was dealt, even when the target
            // changes direction. A score popup continues to follow its label.
            if (Age<.18 && Unit->HasSight(DamageTick.Impact)) {
                const double U=Age/.18;
                const double Reach=DamageTick.Damage>=10 ? 94. : 58.;
                const FLinearColor Spark=DamageTick.Damage>=20 ? RootLilac : DamageTick.Damage>=10 ? BoltGold : DashMint;
                for (int I=0; I<6; ++I) {
                    const double A=PI*I/3.+.34;
                    const FVector Ray(FMath::Cos(A),FMath::Sin(A),0.);
                    const FVector Base=Surface(DamageTick.Impact,62.);
                    Segment(Base+Ray*(Reach*U),Base+Ray*(Reach*(.55+.45*U)),
                        float(3.-U*2.),I%2 ? Spark : FLinearColor::White);
                }
            }
            const float X=DummyLabel.X+(DamageTick.Lane-1)*36-16, Y=DummyLabel.Y-47-Age*43;
            const float Fade=float(FMath::Clamp((.72-Age)/.18,0.,1.));
            DrawRect(FLinearColor(.04f,.018f,.009f,.90f*Fade),X,Y,33,19);
            PaintLabel(Canvas,FString::Printf(TEXT("+%d"),DamageTick.Damage),X+16,Y+9,13,
                       (DamageTick.Damage>=20 ? RootLilac : DamageTick.Damage>=10 ? BoltGold : DashMint).CopyWithNewOpacity(Fade),true,true);
        }
    }
    DrawImpacts();
    FVector Impact; FVector2D ImpactPixel;
    const bool SeeImpact=Unit->RecentWallImpact(Impact) && ProjectPoint(Surface(Impact,52),ImpactPixel);
    if (SeeImpact) {
        const FLinearColor Amber(1.f,.68f,.22f);
        Ring(Surface(Impact,52),33.,Amber,3.f);
    }
    for (TActorIterator<ASurviveThreat> It(GetWorld()); It; ++It)
    {
        if (!It->IsExpanded() || It->IsActorBeingDestroyed()) continue;
        const FVector Pos=Surface(It->DisplayCenter(),4.);
        FVector2D Pixel{};
        bool Drawn=false;
        const bool SourceInSight=Unit->HasSight(Pos);
        bool LandingVisible=false;
        FVector2D LandingPixel{};
        if (It->IsBomb() && It->Fired())
        {
            // Bombs can land within reach around cover. Only draw the actual
            // upcoming ground disk at its projected position.
            FVector Landing{};
            float GroundRadius=0.f;
            double Remaining=0.;
            if (It->UpcomingLanding(Landing,GroundRadius,Remaining) &&
                Remaining>=0. && Remaining<=LandingPreviewSeconds &&
                (SourceInSight || FVector::Dist2D(Unit->GetActorLocation(),Landing)<=
                    GroundRadius+SurviveProfile::HitRadius+LandingPreviewSeconds*SurviveProfile::WalkSpeed))
            {
                LandingVisible=Ring(Surface(Landing,4.),GroundRadius,Flame,LandingStroke(Remaining),&LandingPixel);
                // Record every submitted rim. GFrameCounter links to FStudyTiming::Frame,
                // source_x_cm is the drawn radius and threat_xy is the landing center.
                if (LandingVisible && Unit->Decision.Enabled() && Unit->IsRoundActive())
                    Unit->RecordEvent(TEXT("rim_view"),TEXT("landing"),It->Key(),LandingPixel.X,LandingPixel.Y,
                        It->LandingIndex(),double(GFrameCounter),FVector(GroundRadius,0.,0.),FVector::ZeroVector,Landing);
            }
        }
        if (SourceInSight)
        {
            const bool Bolt=It->SpellKind()==SurviveProfile::ESpell::Bolt;
            const FLinearColor Color=It->IsRootShot() ? RootLilac : It->PlayerCast() ? BoltGold :
                It->Circle() ? Fissure : It->IsBomb() ? Flame : HookCyan;
            const double R=It->CueRadius();
            auto StrokeScreen=[&](FVector2D P,FVector2D Q,float Stroke,FLinearColor Ink) {
                FVector2D U{},V{};
                if (!ClipStroke(P,Q,U,V)) return;
                Canvas->K2_DrawLine(U,V,Stroke,Ink);
                if (!Drawn) Pixel=(U+V)*.5;
                Drawn=true;
            };
            auto GroundStroke=[&](FVector A,FVector B,float Stroke,FLinearColor Ink) {
                FVector2D P{},Q{};
                if (ProjectPoint(Surface(A,4.),P) && ProjectPoint(Surface(B,4.),Q))
                    StrokeScreen(P,Q,Stroke,Ink);
            };
            const bool Fired=It->Fired();
            const double Phase=It->WarningProgress();
            const double Pose=Fired ? 0. : FMath::Sin(PI*Phase);
            if (It->Circle()) {
                // The actual strike area stays fixed. Light runs outward along
                // the cracks without changing the gameplay radius.
                Drawn=Ring(Pos,R,Color,2.1f,&Pixel,true);
                for (int I=0;I<7;++I) {
                    const double A=I*2.*PI/7.;
                    const FVector Radial(FMath::Cos(A),FMath::Sin(A),0.);
                    const FVector Across(-Radial.Y,Radial.X,0.);
                    const FVector Joint=Pos+Radial*(.47*R)+Across*(.15*R);
                    const FVector End=Pos+Radial*(.84*R);
                    GroundStroke(Pos+Radial*(R*.12),Joint,2.f,Color);
                    GroundStroke(Joint,End,1.8f,Color);
                    GroundStroke(Joint,End+Across*(.27*R),1.3f,Color);
                    const double Glint=FMath::Clamp(Phase*1.23-(I%3)*.08,0.,1.);
                    const FVector Begin=Pos+Radial*(R*.12);
                    const FVector Spark=Glint<.5 ? FMath::Lerp(Begin,Joint,2.*Glint)
                                                 : FMath::Lerp(Joint,End,2.*Glint-1.);
                    GroundStroke(Spark-Radial*(R*.08),Spark,3.f,FLinearColor(1.f,.69f,.91f));
                }
            }
            else if (It->IsBomb()) {
                // Pull back during the throw. In flight both the sphere and its
                // shadow follow the current simulation point on every hop.
                const FVector Ball=It->DisplayCenter()-It->Heading()*(42.*Pose)
                    +FVector(0,0,It->BombLift()+36.*Pose);
                FVector2D BallPixel{}, Rim{};
                if (ProjectPoint(Ball,BallPixel) && ProjectPoint(Ball+FVector(0,38.,0),Rim)) {
                    const double Sphere=FMath::Clamp((Rim-BallPixel).Size(),7.,18.);
                    const double Spin=Now*8.;
                    auto Orbit=[&](double Angle,double Length){
                        return BallPixel+FVector2D(FMath::Cos(Angle),FMath::Sin(Angle))*(Sphere*Length);
                    };
                    const double Height=FMath::Clamp((It->BombLift()+36.*Pose)/180.,0.,1.);
                    const FVector Spread=It->Heading()*(34.-14.*Height);
                    GroundStroke(Ball-Spread,Ball+Spread,float(8.-4.*Height),FLinearColor(.036f,.02f,.013f));
                    StrokeScreen(Orbit(Spin,.38),Orbit(Spin+PI,.38),float(Sphere*1.72),FLinearColor(.068f,.026f,.017f));
                    for (int I=0;I<16;++I) {
                        const double A=PI*I/8.;
                        StrokeScreen(Orbit(A,1.),Orbit(A+PI/8.,1.),3.f,Color);
                    }
                    FVector2D Ahead{};
                    if (Fired && ProjectPoint(Ball+It->Heading()*40.,Ahead)) {
                        const FVector2D D=(Ahead-BallPixel).GetSafeNormal(), Side(-D.Y,D.X);
                        for (int S : {-1,1})
                            StrokeScreen(BallPixel+(-D*.32+Side*(S*.55))*Sphere,BallPixel+D*(Sphere*.50),2.7f,FLinearColor::White);
                    } else {
                        StrokeScreen(Orbit(Spin,.88),Orbit(Spin+PI,.88),2.4f,BoltGold);
                    }
                    StrokeScreen(Orbit(Spin,1.),Orbit(Spin,1.54),2.4f,FLinearColor::White);
                    StrokeScreen(Orbit(Spin,1.52),Orbit(Spin+.24,1.72+.13*FMath::Sin(Now*43.)),3.6f,BoltGold);
                }
            }
            else
            {
                const FVector F=It->Heading(), Side(-F.Y,F.X,0.);
                // Paint only a local silhouette and a short wake behind the
                // moving actor. No future travel or cursor target is sampled.
                const double Travel=It->FlownDistance();
                const double Ripple=FMath::Sin(Now*28.);
                auto Point=[&](double X,double Y) { return Pos+F*(X*R)+Side*(Y*R); };
                const FLinearColor Trail(Color.R*.40f,Color.G*.40f,Color.B*.40f);
                const FLinearColor Core(.99f,.98f,.86f);
                // Both player projectiles use their live contact radius.
                // Draw only the active disk and keep the wake dim outside it.
                if (It->PlayerCast() && Fired)
                    Ring(Pos,R,Color,1.6f,nullptr,true);
                if (Bolt) {
                    // Two sparks draw together at the muzzle, then part into
                    // the flanks of a needle with a tapered golden wake.
                    if (!Fired) {
                        for (int S : {-1,1}) {
                            const FVector Curl=Point(-.7*Pose,S*(1.-.74*Phase));
                            GroundStroke(Curl,Point(.68-.42*Pose,0.),3.f,BoltGold);
                            GroundStroke(Curl,Point(-.5*Pose,S*(.65-.54*Phase)),2.f,Core);
                        }
                    } else {
                        const double Tail=FMath::Min(Travel/R,3.35+.22*Ripple);
                        for (int I=4; I>0; --I) {
                            const double T=Tail*I*.25;
                            GroundStroke(Point(-T,0.),Point(-T+Tail*.28,0.),
                                float(11.-I*2.),T>1. ? Trail : Color);
                        }
                        for (int S : {-1,1}) {
                            GroundStroke(Point(-Tail*.66,S*(.42+.1*Ripple)),Point(.12,S*.17),1.6f,Trail);
                            GroundStroke(Point(-.41,S*.64),Point(.87,0.),2.3f,Color);
                        }
                    }
                    GroundStroke(Point(-.46,0.),Point(.64,0.),7.5f,Color);
                    GroundStroke(Point(-.6,0.),Point(.96,0.),3.4f,Core);
                } else if (It->IsRootShot()) {
                    // The root travels as a faceted seal. Opposing petals
                    // fold inward during the windup and spin after release.
                    const double Width=Fired ? .67+.2*Ripple : 1.-.36*Phase;
                    if (Fired) {
                        const double Tail=FMath::Min(Travel/R,1.63);
                        for (int S : {-1,1})
                            GroundStroke(Point(-Tail,S*.4),Point(0.,S*.24),2.6f,Trail);
                    }
                    for (int S : {-1,1}) {
                        const FVector Wing=Point(-.08,S*Width);
                        GroundStroke(Point(-.88,0.),Wing,3.5f,RootLilac);
                        GroundStroke(Wing,Point(.94,0.),3.5f,RootLilac);
                        GroundStroke(Point(.19,S*Width*.42),Point(-.2,0.),2.4f,Core);
                    }
                    GroundStroke(Point(-.56,0.),Point(.48,0.),3.4f,Core);
                } else {
                    // The rim follows the swept contact disk. Only the ironwork
                    // inside it draws back and opens during the windup.
                    Drawn=Ring(Pos,R,Fired ? HookCyan : Trail,1.6f,&Pixel,Fired);
                    if (Drawn) {
                        const FLinearColor Iron(.008f,.043f,.08f), Steel(.025f,.32f,.49f), Brass(1.f,.56f,.12f);
                        const double Pull=.08*Pose;
                        const double Open=Fired ? 1. : .62+.38*Phase*(2.-Phase);
                        // Cosmetic links stop at the launch point and never
                        // qualify a frame as visible on their own.
                        const double Tail=FMath::Min(Travel/R,2.10);
                        for (int I=0; Fired && I<3; ++I) {
                            const double A=.87+.41*I, B=FMath::Min(Tail,A+.41);
                            if (B<=A) break;
                            const double W=(I%2 ? .05 : .12)*(B-A)/.41;
                            for (int S : {-1,1}) {
                                const FVector Mid=Point(-.5*(A+B),S*W);
                                GroundStroke(Point(-A,0.),Mid,1.6f,Trail);
                                GroundStroke(Mid,Point(-B,0.),1.6f,Trail);
                            }
                        }
                        // A forged crown with two swept arms and inward barbs.
                        // All face coordinates are fractions of the actual radius.
                        TArray<FCanvasUVTri> Faces;
                        Faces.Reserve(24);
                        for (int S : {-1,1}) {
                            auto Metal=[&](double X,double Y) { return Point(X-Pull,S*Y*Open); };
                            auto Face=[&](FVector A,FVector B,FVector C,FLinearColor Tint) {
                                FCanvasUVTri Tri;
                                if (!ProjectPoint(Surface(A,4.),Tri.V0_Pos) ||
                                    !ProjectPoint(Surface(B,4.),Tri.V1_Pos) ||
                                    !ProjectPoint(Surface(C,4.),Tri.V2_Pos)) return;
                                Tri.V0_Color=Tri.V1_Color=Tri.V2_Color=Tint;
                                Faces.Add(Tri);
                            };
                            const FLinearColor Lit=S>0 ? HookCyan : Steel;
                            const FVector Heel=Metal(.91,0.), Keel=Metal(.48,0.);
                            const FVector Rim1=Metal(.76,.41), Edge1=Metal(.42,.27);
                            const FVector Rim2=Metal(.47,.73), Edge2=Metal(.26,.48);
                            const FVector Seat=Metal(.08,.87), Toe=Metal(.05,.65);
                            Face(Heel,Rim1,Edge1,Lit); Face(Heel,Edge1,Keel,Lit);
                            Face(Rim1,Rim2,Edge2,Lit); Face(Rim1,Edge2,Edge1,Lit);
                            Face(Rim2,Seat,Toe,Lit); Face(Rim2,Toe,Edge2,Lit);
                            const FVector Tip=Metal(-.30,.89), Ridge=Metal(.08,.75);
                            Face(Tip,Metal(.20,.94),Ridge,Core);
                            Face(Tip,Ridge,Metal(.09,.46),HookCyan);
                            Face(Keel,Metal(-.60,0.),Metal(-.60,.10),Lit);
                            Face(Keel,Metal(-.60,.10),Metal(.58,.16),Lit);
                            Face(Metal(-.40,0.),Metal(-.40,.46),Metal(-.25,.46),Brass);
                            Face(Metal(-.40,0.),Metal(-.25,.46),Metal(-.25,0.),Brass);
                            GroundStroke(Heel,Rim1,4.f,Iron);
                            GroundStroke(Rim1,Rim2,4.f,Iron);
                            GroundStroke(Rim2,Seat,4.f,Iron);
                        }
                        Canvas->K2_DrawTriangle(nullptr,MoveTemp(Faces));
                        GroundStroke(Point(-.59-Pull,0.),Point(.71-Pull,0.),1.8f,Core);
                        for (int I=0; I<12; ++I) {
                            auto Eye=[&](double A) { return Point(-.72-Pull+.15*FMath::Cos(A),.15*FMath::Sin(A)); };
                            GroundStroke(Eye(I*PI/6.),Eye((I+1)*PI/6.),3.2f,Brass);
                        }
                        if (!Fired) {
                            const double Glint=-.55-Pull+1.21*Phase;
                            GroundStroke(Point(Glint,-.16),Point(Glint,.16),3.f,FLinearColor::White);
                        }
                    }
                }
            }
        }
        // Only clipped, painted strokes qualify. Keep the moving cue witness
        // when both are visible and preserve the rim separately in rim_view.
        const bool LandingOnly=LandingVisible && !Drawn;
        if (LandingOnly) { Pixel=LandingPixel; Drawn=true; }
        if (Drawn && Unit->Decision.Enabled() && !It->PlayerCast())
            Unit->Decision.Shown(It->Key(),Pixel,It->Fired(),It->Circle());
        if (LandingVisible) It->SetCueDrawn(Drawn,Pixel,LandingOnly ? 2 : 3);
        else It->SetCueDrawn(Drawn, Pixel);
    }
}


void ASurviveHUD::DrawGuide(ALabCharacter* Unit)
{
    const float W=Canvas->SizeX, H=Canvas->SizeY;
    if (W<64 || H<64) return;
    const float K=FMath::Min((W-48.f)/872.f,(H-48.f)/566.f);
    const float Left=(W-872*K)*.5f, Top=bPractice ? 12.f : (H-566*K)*.5f;
    const FLinearColor Paper(.91f,.96f,1.f), Muted(.47f,.62f,.69f), Ink(.004f,.011f,.019f);
    const FLinearColor Tile(.012f,.029f,.043f), Line(.053f,.104f,.132f), Key(.042f,.083f,.11f);
    auto Box=[&](float X,float Y,float Width,float Height,FLinearColor Hue) {
        DrawRect(Hue,Left+X*K,Top+Y*K,Width*K,Height*K);
    };
    auto Label=[&](const FString& Copy,float X,float Y,float Size,FLinearColor Hue,bool Strong=false,bool Center=false) {
        PaintLabel(Canvas,Copy,Left+X*K,Top+Y*K,Size*K,Hue,Strong,Center);
    };
    auto Preview=[&](ESpillIcon Icon,float X,float Y) {
        PaintPreview(Canvas,Icon,FVector2D(Left+X*K,Top+Y*K),K);
    };
    auto Button=[&](float X,float Y,const TCHAR* Copy,FName Name,bool Primary) {
        const bool Hover=HitBoxesOver.Contains(Name);
        const FLinearColor Idle=Primary ? DashMint : Key;
        Box(X,Y,230,44,Hover ? (Primary ? Paper : Line) : Idle);
        if (Hover && !Primary) Box(X,Y+42,230,2,DashMint);
        Label(Copy,X+115,Y+22,17,Primary ? Ink : Paper,true,true);
        AddHitBox(FVector2D(Left+X*K,Top+Y*K),FVector2D(230*K,44*K),Name,true,10);
    };
    if (!bPractice) {
        DrawRect(FLinearColor(.002f,.006f,.011f,.68f),0,0,W,H);
        Box(0,0,872,566,Ink);
        Label(TEXT("Spillway"),26,31,29,Paper,true);
        Box(152,18,100,26,FLinearColor(.014f,.086f,.077f));
        Label(Unit->GetDrill()->Pace->Label,202,31,14,DashMint,true,true);
        Label(TEXT("60 seconds"),683,32,16,Paper,true,true);
        Box(754,22,1,20,Line);
        Label(TEXT("3 lives"),802,32,16,Paper,true,true);
        Label(TEXT("Deal as much damage as you can before time runs out or you lose all three lives."),27,61,15,Muted);
        auto Section=[&](const TCHAR* Heading,float Y) {
            Label(Heading,26,Y,16,Paper,true);
            Box(155,Y,691,1,Line);
        };
        Section(TEXT("Enemy attacks"),94);
        auto Danger=[&](float X,ESpillIcon Icon,FLinearColor Tint,const TCHAR* Name,const TCHAR* First,const TCHAR* Second) {
            Box(X,112,268,94,Tile);
            Preview(Icon,X+45,159);
            Label(Name,X+91,136,17,Tint,true);
            Label(First,X+91,161,14,Paper);
            Label(Second,X+91,182,14,Muted);
        };
        Danger(26,ESpillIcon::Hook,HookCyan,TEXT("Hook"),TEXT("Step sideways."),TEXT("Walls stop the hook."));
        Danger(302,ESpillIcon::Bomb,Flame,TEXT("Bouncing bomb"),TEXT("Clear the orange ring."),TEXT("Hits only on landing."));
        Danger(578,ESpillIcon::Rupture,Fissure,TEXT("Rupture"),TEXT("Leave the pink ring."),TEXT("Dodge before eruption."));
        Section(TEXT("Your abilities"),228);
        auto Ability=[&](float X,ESpillIcon Icon,FLinearColor Tint,const TCHAR* Letter,const TCHAR* Name,
                         const TCHAR* Effect,const TCHAR* Cooldown) {
            Box(X,246,199,101,Tile);
            Box(X+12,259,28,26,Key);
            Label(Letter,X+26,272,16,Paper,true,true);
            Label(Name,X+49,272,17,Tint,true);
            Preview(Icon,X+157,272);
            Label(Effect,X+13,303,14,Paper);
            Label(Cooldown,X+13,325,13,Muted);
        };
        Ability(26,ESpillIcon::Bolt,BoltGold,TEXT("Q"),TEXT("Bolt"),TEXT("10 damage on hit"),TEXT("2 s cooldown"));
        Ability(233,ESpillIcon::Shield,ShieldBlue,TEXT("W"),TEXT("Shield"),TEXT("Block 1 hit for 0.75 s"),TEXT("8 s cooldown"));
        Ability(440,ESpillIcon::Dash,DashMint,TEXT("E"),TEXT("Dash"),TEXT("Dash toward the cursor"),TEXT("4 s cooldown"));
        Ability(647,ESpillIcon::Root,RootLilac,TEXT("R"),TEXT("Root"),TEXT("20 damage + 1.5 s root"),TEXT("8 s cooldown"));
        Section(TEXT("Controls"),371);
        auto Control=[&](float X,float Width,const TCHAR* Input,const TCHAR* Action) {
            Box(X,391,Width,25,Key);
            Label(Input,X+Width*.5f,403,13,Paper,true,true);
            Label(Action,X+Width+9,403,14,Paper);
        };
        Control(26,88,TEXT("Right-click"),TEXT("Move or attack"));
        Control(266,118,TEXT("Hold right-click"),TEXT("Steer"));
        Control(472,109,TEXT("A then left-click"),TEXT("Attack-move"));
        Control(748,27,TEXT("S"),TEXT("Stop"));
        Label(TEXT("Inner ring = hit area     /     Outer ring = basic attack range     /     Basic attacks deal 1 damage"),
              436,439,13,Muted,false,true);
        Label(TEXT("Starting resets practice. Game images and focused cursor positions are saved locally."),436,538,13,Muted,false,true);
    }
    const float Y=bPractice ? 0.f : 468.f;
    Button(198,Y,bPractice ? TEXT("Show guide") : TEXT("Practice"),TEXT("TogglePractice"),false);
    Button(444,Y,TEXT("Start round"),TEXT("StartReadyRound"),true);
}

void ASurviveHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas || !PlayerOwner || !GEngine) return;
    auto* PC = Cast<ALabPlayerController>(PlayerOwner);
    auto* Unit = PC ? PC->GetUnit() : nullptr;
    if (Unit && Unit->WaitingForReady())
    {
        DrawSpillway(Unit);
        if (bPractice) DrawCooldowns(Unit);
        DrawGuide(Unit);
        return;
    }
    if (PC && PC->AttackMoveArmed())
    {
        DrawRect(FLinearColor(.012f,.036f,.042f,.94f),16,Canvas->SizeY-88,264,28);
        PaintLabel(Canvas,TEXT("Left-click to attack-move"),28,Canvas->SizeY-74,15,BoltGold,true);
    }
    if (Unit && Unit->IsSpillway())
    {

        const FLinearColor Panel(.012f,.036f,.042f,.91f), Gold(.91f,.70f,.35f), Text(.88f,.93f,.88f);
        DrawRect(Panel,16,16,288,61);
        DrawRect(Gold,16,16,3,61);
        const float Feedback=Unit->HitFeedback();
        if (Feedback>0.f)
        {
            const float W=Canvas->SizeX, H=Canvas->SizeY;
            for (int32 I=0; I<6; ++I)
            {
                const float D=I*3.f;
                const FLinearColor Alert(1.f,.014f,.025f,.61f*Feedback*(1.f-I/6.f));
                DrawRect(Alert,D,D,W-2*D,3); DrawRect(Alert,D,H-D-3,W-2*D,3);
                DrawRect(Alert,D,D+3,3,H-2*D-6); DrawRect(Alert,W-D-3,D+3,3,H-2*D-6);
            }
            const FString Notice=TEXT("HIT   -1 LIFE");
            const float Scale=FMath::Clamp(H/880.f,1.f,2.f);
            const float Width=FMath::Min(W-8.f,176.f*Scale),Y=34.f*Scale;
            DrawRect(FLinearColor(.23f,.008f,.01f,.94f),(W-Width)*.5f,Y-17*Scale,Width,34*Scale);
            PaintLabel(Canvas,Notice,W*.5f,Y,FMath::Min(17.f*Scale,Width/10.f),FLinearColor::White,true,true);
        }
        const double Elapsed=Unit->GetRoundElapsed();
        PaintLabel(Canvas,FString::Printf(TEXT("%02d s"),FMath::Max(0,FMath::CeilToInt(
                   SurviveProfile::RoundSeconds-Elapsed))),28,33,19,Text,true);
        PaintLabel(Canvas,FString::Printf(TEXT("Phase %d/3"),SurviveProfile::Phase(Elapsed)),95,33,14,Text,true);
        PaintLabel(Canvas,Unit->GetDrill()->Pace->Label,29,59,14,Gold,true);
        const int32 Lives=Unit->Lives();
        const FLinearColor LifeTint=Lives==1 ? FLinearColor(1.f,.35f,.22f) : DashMint;
        PaintLabel(Canvas,FString::Printf(TEXT("%d %s"),Lives,Lives==1 ? TEXT("life") : TEXT("lives")),95,58,13,LifeTint,true);
        for (int32 I=0; I<SurviveProfile::SurvivalLives; ++I)
            DrawRect(I<Lives ? LifeTint : FLinearColor(.1f,.15f,.16f),145+I*14,54,10,9);
        if (Unit->IsRoundActive())
        {
            DrawSpillway(Unit);
            DrawCooldowns(Unit);
            if (Unit->Decision.Enabled())
            {
                FSurviveCapture::Mark(Unit->Decision.Timing, Unit->GetWorld());
                auto& Timing=Unit->Decision.Timing;
                const bool Lit=Timing.Patch() && Timing.White();
                if (Timing.Patch()) DrawRect(Lit?FLinearColor::White:FLinearColor::Black,8,8,44,44);
                Timing.Frame(Lit);
                Unit->SubmitDecisionHUD(PC->SampleDecisionView());
            }
        }
        else
        {
            DrawSpillway(Unit);
            DrawRect(Panel,16,Canvas->SizeY-56,364,40);
            PaintLabel(Canvas,FString::Printf(TEXT("Round over      %d damage      %d hits taken"),
                       Unit->TotalDamage,Unit->GetHits()),30,Canvas->SizeY-36,15,Text,true);
        }
        // Never animate through invented totals. Pulse the live number and
        // lift the frame's gain separately, including simultaneous hits.
        const double ScoreAge=Elapsed-ScoreAt;
        const bool Recent=Unit->IsRoundActive() && ScoreGain>0 && ScoreAge>=0. && ScoreAge<.52;
        const float Pulse=Recent ? float(FMath::Max(0.,1.-ScoreAge/.23)) : 0.f;
        DrawRect(FLinearColor(.065f,.13f,.14f),196,24,1,45);
        PaintLabel(Canvas,TEXT("DAMAGE"),207,32,12,Gold,true);
        PaintLabel(Canvas,FString::FromInt(Unit->TotalDamage),206,55-Pulse*3.f,21,Pulse>0.f ? BoltGold : Text,true);
        if (Recent) {
            const float T=float(ScoreAge/.52);
            PaintLabel(Canvas,FString::Printf(TEXT("+%d"),ScoreGain),265,55-17*T,14,
                       FLinearColor(1.f,.79f,.24f,1.f-T*T),true);
        }
        return;
    }
}
void ASurviveHUD::NotifyHitBoxClick(FName BoxName)
{
    Super::NotifyHitBoxClick(BoxName);
    if (BoxName == TEXT("TogglePractice")) bPractice=!bPractice;
    if (BoxName == TEXT("StartReadyRound"))
        if (auto* PC = Cast<ALabPlayerController>(PlayerOwner)) PC->StartReadyRound();
}
