#pragma once
#include "CoreMinimal.h"

// Versioned lab calibration, not a verified reproduction of League's engine.
// Distances use a chosen 1 cm / reference-unit scale. Research provenance and
// timing ambiguities are recorded in the project design documentation.
namespace SurviveProfile
{
    enum class ESpell : uint8 { Anchor, Bolt, Rupture };
    struct FSpell
    {
        const TCHAR* Name;
        float Range, Radius, Speed, Delay, Cooldown;
    };
    // One Unreal cm per reference unit. Missile radii are half their published widths.
    inline constexpr FSpell Spells[] = {
        {TEXT("anchor"), 1122.f, 90.f, 2000.f, .25f, 8.f},
        {TEXT("bolt"), 1200.f, 60.f, 2000.f, .25f, 2.f},
        {TEXT("rupture"), 950.f, 250.f, 0.f, .627f, 8.f}
    };
    inline constexpr int32 SurvivalLives = 3;
    // Cue pose precedes the cast for incoming missiles. Ground warning begins with the cast.
    inline constexpr float TellSeconds = .36f;
    inline constexpr FSpell EnemySpells[] = {
        {TEXT("anchor"), 1122.000000f, 90.000000f, 2000.000000f, 0.250000f, 0.f},
        {TEXT("bolt"), 850.000000f, 180.000000f, 1700.000000f, 0.250000f, 0.f},
        {TEXT("rupture"), 950.000000f, 125.000000f, 0.000000f, 1.127000f, 0.f}
    };
    struct FPace
    {
        const TCHAR* Label;
        double AttackChance; // Chance in the first eligible second after recovery.
    };
    inline constexpr FPace Easy = {TEXT("Easy"), 0.035};
    inline constexpr FPace Medium = {TEXT("Medium"), 0.075};
    inline constexpr FPace Hard = {TEXT("Hard"), 0.15};
    inline constexpr FPace Inhumane = {TEXT("Inhumane"), 0.32};
    inline constexpr double DirectAimChance = .60;
    inline FVector2D CrossingGap(double Chance)
    {
        if (Chance==Easy.AttackChance) return FVector2D(2.3,4.4);
        if (Chance==Medium.AttackChance) return FVector2D(1.25,2.4);
        if (Chance==Hard.AttackChance) return FVector2D(0.60,1.65);
        return FVector2D(0.30,1.05);
    }
    struct FDrill
    {
        const TCHAR* Id;
        const FPace* Pace;
    };
    inline constexpr FDrill Drills[] = {
        {TEXT("spillway-easy-v9"), &Easy},
        {TEXT("spillway-medium-v9"), &Medium},
        {TEXT("spillway-hard-v9"), &Hard},
        {TEXT("spillway-inhumane-v9"), &Inhumane}
    };
    inline constexpr float WalkSpeed = 335.f;
    inline constexpr float PathRadius = 41.f;
    inline constexpr float HitRadius = 65.f;
    inline constexpr float VisualRadius = 50.f;
    inline constexpr float DashMinRange = 200.f;
    inline constexpr float DashMaxRange = 425.f;
    inline constexpr float DashSpeed = 1350.f;
    inline constexpr double TagCooldown = .65;
    inline constexpr float DashPracticeCooldown = 4.f;
    inline constexpr double RoundSeconds = 60.;
    inline constexpr int32 Phase(double Seconds)
    {
        return Seconds < 15. ? 1 : Seconds < 40. ? 2 : 3;
    }
    // Apply to the next enemy interval. Never move an already announced attack.
    inline constexpr double EnemySpacing(double Seconds)
    {
        return Phase(Seconds)==1 ? 1. : Phase(Seconds)==2 ? .90 : .78;
    }
    inline constexpr int32 DefaultSeed = 1337;
}
