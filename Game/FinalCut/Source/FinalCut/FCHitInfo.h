#pragma once
#include "CoreMinimal.h"

class AActor;

/**
 * [H3] Per-attack metadata for hits sent by the player weapon (swing, bleed ticks, launcher shots, echo replays).
 *
 * BOSS-SIDE CONTRACT (no signature change to IFCHittable):
 *   Inside your ReceiveFCHit(Damage, Stage, Dir), call FCHit::Current().
 *   - nullptr  -> not a player-weapon hit (cat reflect, ForceBossDefeat, friendly cat ...): treat as before.
 *   - non-null -> valid only for the duration of that ReceiveFCHit call (do not store the pointer).
 *   Damage passed to ReceiveFCHit == Info->Damage (raw, uncapped; the weapon side does NOT cap).
 *   Stage stays 0..2 (array-safe). DoT ticks always arrive with Stage 0 and bDoT = true:
 *   apply the damage, but skip hit reactions / stagger / consecutive-hit decay for them if you like.
 *   Suggested caps (docs/research_bosses.md 4.2): bCharged ? 8% : 3% of MaxHP per hit; bDoT / Echo / Launcher
 *   are separate small sources (bleed total = 35% of the triggering axe slam's *raw* damage spread over 6 ticks;
 *   cap it at 35% of the capped slam if you cap slams).
 */
enum class EFCAttackKind : uint8
{
	Tap,         // light swing (tap)
	Slam,        // charged overhead slam (no core / hammer / axe)
	DaggerCombo, // dagger core charged: 3 fast hits, ComboIndex 0..2
	Counter,     // sword core: automatic counter slash after a parry in counter stance
	Thrust,      // spear core tap: thrust toward the mouse
	DashThrust,  // spear core charged: dash thrust
	Bleed,       // axe bleed tick (bDoT)
	Echo,        // echo part: delayed 50% replay of a swing hit
	Launcher,    // launcher part projectile
};

struct FFCHitInfo
{
	EFCAttackKind Kind = EFCAttackKind::Tap;
	bool bCharged = false;     // came from a hold (slam, dagger combo, counter, dash thrust); bleed ticks inherit true
	bool bDoT = false;         // damage-over-time tick (bleed)
	int32 ComboIndex = 0;      // dagger combo hit 0..2, otherwise 0
	int32 Stage = 0;           // same value as the ReceiveFCHit Stage argument
	uint8 Core = 0;            // EFCCore (FCProgression.h): 0 none, 1 dagger, 2 sword, 3 hammer, 4 axe, 5 spear
	float BaseDamage = 0.f;    // physics damage before core / part multipliers
	float Damage = 0.f;        // final raw damage sent (== ReceiveFCHit Damage)
	float Charge = 0.f;        // 0..1 charge at release (charged attacks)
	TWeakObjectPtr<AActor> Instigator;  // the player pawn
};

namespace FCHit
{
	inline const FFCHitInfo*& CurrentRef() { static const FFCHitInfo* P = nullptr; return P; }
	/** Non-null only while the player weapon is inside a ReceiveFCHit call. */
	inline const FFCHitInfo* Current() { return CurrentRef(); }

	/** RAII: publishes Info for the duration of one ReceiveFCHit call (nest-safe). */
	struct FScope
	{
		const FFCHitInfo* Prev;
		explicit FScope(const FFCHitInfo& Info) : Prev(CurrentRef()) { CurrentRef() = &Info; }
		~FScope() { CurrentRef() = Prev; }
	};

	inline const TCHAR* KindName(EFCAttackKind K)
	{
		static const TCHAR* N[] = { TEXT("Tap"), TEXT("Slam"), TEXT("DaggerCombo"), TEXT("Counter"), TEXT("Thrust"), TEXT("DashThrust"), TEXT("Bleed"), TEXT("Echo"), TEXT("Launcher") };
		return N[FMath::Clamp((int32)K, 0, 8)];
	}
}
