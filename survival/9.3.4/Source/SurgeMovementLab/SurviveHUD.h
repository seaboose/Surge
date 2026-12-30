#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "SurviveHUD.generated.h"

UCLASS()
class SURGEMOVEMENTLAB_API ASurviveHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
    void Burst(FVector Center,double Radius,bool Rupture);
    void Bounce(FVector Center);
    virtual void NotifyHitBoxClick(FName BoxName) override;
private:
    void DrawSpillway(class ALabCharacter* Unit);
    void DrawCooldowns(class ALabCharacter* Unit);
    FString ViewSession;
    bool bPractice=false;
    void DrawGuide(class ALabCharacter* Unit);
    struct FPop { FVector Center; double Radius,Start; bool Rupture,Contact,Hop; };
    TArray<FPop> Pops;
    struct FDamageTick { int32 Damage; double Start; int32 Lane; FVector Impact; };
    TArray<FDamageTick> DamageTicks;
    int32 SeenDamage=0, ScoreGain=0;
    double ScoreAt=-1.;
};
