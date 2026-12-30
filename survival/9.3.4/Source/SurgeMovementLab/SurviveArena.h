#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SurviveSim.h"
#include "SurviveArena.generated.h"

// Seeded arena: authority pathfinding uses the same rectangle geometry
// as the generated static collision. No installed/editor-authored navmesh needed.
UCLASS()
class SURGEMOVEMENTLAB_API ASurviveArena : public AActor
{
    GENERATED_BODY()
public:
    ASurviveArena();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    static constexpr float HalfExtent = float(SurviveSim::ArenaHalfExtent);
    static const FString& LaunchDrill();
    static SurviveSim::Layout RoundLayout();
    static FVector OnFloor(FVector To);
    static bool IsWalkable(const FVector& Point, float PathRadius);
    // Only replace an active route after a successful search. Reuse its waypoint storage.
    static bool FindPath(const FVector& From, const FVector& To, float PathRadius, TArray<FVector>& OutPath);
private:
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> LandscapePaint;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> MistPaint;
};
