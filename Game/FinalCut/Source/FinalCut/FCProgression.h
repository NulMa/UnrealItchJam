#pragma once
#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "FCHitInfo.h"
#include "FCProgression.generated.h"

class UFCProgressSave;
class AFCDotWeapon;

/**
 * [H3] Progression: points, stat upgrades, core / part unlocks, challenges (docs/research_progression.md 2-3).
 * Data lives in UFCProgressSave::Prog (same slot as the pencil progress); the pencil's SaveProgress copies it in.
 * All numbers are in the tables in FCProgression.cpp.
 */
enum class EFCCore : uint8 { None, Dagger, Sword, Hammer, Axe, Spear, Count };
enum class EFCPart : uint8 { Thread, Launcher, Lead, Feather, Echo, Booster, Count };
enum class EFCUpgrade : uint8 { Weight, SwingSpeed, ChargeSpeed, ParryWindow, DotBudget, MaxHP, Count };
enum class EFCChallenge : uint8 { Rapid, Haymaker, Giant, Toothpick, CoreMaster, ParryAdept, Bloodletter, PerfectSlam, Flurry, Riposte, Lancer, LooseEnds, Count };

struct FFCCoreDef { const TCHAR* Key; const TCHAR* Name; const TCHAR* Desc; int32 UnlockCost; };
/** Special part = one grid cell. Art = character in weapon art rows; WeaponVal = AFCDotWeapon cell value. */
struct FFCPartDef { const TCHAR* Key; const TCHAR* Name; TCHAR Art; int32 WeaponVal; float MassKg; int32 MaxCount; int32 UnlockCost; const TCHAR* Desc; const TCHAR* Downside; };
struct FFCUpgradeDef { const TCHAR* Key; const TCHAR* Name; int32 MaxLevel; int32 Cost[4]; const TCHAR* Desc; };
struct FFCChallengeDef { const TCHAR* Key; const TCHAR* Name; const TCHAR* Desc; float Threshold; int32 RewardSP; int32 RewardPart; /* EFCPart or -1 */ };

namespace FCProg
{
	constexpr int32 NumCores = (int32)EFCCore::Count;
	constexpr int32 NumParts = (int32)EFCPart::Count;
	constexpr int32 NumUpgrades = (int32)EFCUpgrade::Count;
	constexpr int32 NumChallenges = (int32)EFCChallenge::Count;
	constexpr int32 StartPoints = 2, Boss1Points = 4, Boss2Points = 4;
	constexpr float BaseWeightLimit = 115.f;  // kg (hammer preset = 114.5)
	constexpr int32 BaseMaxDots = 140;

	const FFCCoreDef& Core(int32 I);
	const FFCPartDef& Part(int32 I);
	const FFCUpgradeDef& Upgrade(int32 I);
	const FFCChallengeDef& Challenge(int32 I);
	/** Case-insensitive key or display name lookup; -1 if unknown. */
	int32 FindCore(const FString& Name);
	int32 FindPart(const FString& Name);
	int32 FindUpgrade(const FString& Name);
	/** Part index for a weapon-art character, -1 otherwise. */
	int32 PartFromArt(TCHAR C);
	/** Number of cells of part P in weapon art rows. */
	int32 CountPart(const TArray<FString>& Art, int32 P);
	/** Non-empty cells in weapon art rows (handle included). */
	int32 CountCells(const TArray<FString>& Art);
}

USTRUCT()
struct FFCProgressionData
{
	GENERATED_BODY()
	UPROPERTY() int32 Version = 1;
	UPROPERTY() int32 PointsEarned = 0;   // total ever granted
	UPROPERTY() int32 UnlockSpent = 0;    // points spent on core / part unlocks (not refunded by respec)
	UPROPERTY() TArray<int32> UpgradeLevels;
	UPROPERTY() int32 CoreMask = 0;       // bit per EFCCore
	UPROPERTY() int32 PartMask = 0;       // bit per EFCPart
	UPROPERTY() int32 ChallengeDoneMask = 0;
	UPROPERTY() TArray<float> ChallengeProgress;
	UPROPERTY() int32 CoreHitMask = 0;    // Core Master progress
	UPROPERTY() uint8 EquippedCore = 0;   // EFCCore
	UPROPERTY() bool bStartGranted = false;
	UPROPERTY() bool bBoss1Rewarded = false;
	UPROPERTY() bool bBoss2Rewarded = false;
};

UCLASS()
class UFCProgression : public UGameInstanceSubsystem
{
	GENERATED_BODY()
public:
	static UFCProgression* Get(const UObject* WorldContext);
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	// ---- Queries ----
	int32 GetPoints() const { return Data.PointsEarned - Data.UnlockSpent - GetUpgradeSpent(); }
	int32 GetUpgradeSpent() const;
	int32 GetLevel(int32 U) const { return Data.UpgradeLevels.IsValidIndex(U) ? Data.UpgradeLevels[U] : 0; }
	int32 NextCost(int32 U) const;  // -1 = maxed
	bool IsCoreUnlocked(int32 C) const { return C == 0 || (Data.CoreMask & (1 << C)) != 0; }
	bool IsPartUnlocked(int32 P) const { return (Data.PartMask & (1 << P)) != 0; }
	bool IsChallengeDone(int32 C) const { return (Data.ChallengeDoneMask & (1 << C)) != 0; }
	EFCCore GetCore() const { return (EFCCore)FMath::Clamp((int32)Data.EquippedCore, 0, FCProg::NumCores - 1); }
	float WeightLimit() const { return FCProg::BaseWeightLimit * (1.f + 0.10f * GetLevel((int32)EFCUpgrade::Weight)); }
	int32 MaxDots() const { return FCProg::BaseMaxDots + 20 * GetLevel((int32)EFCUpgrade::DotBudget); }
	float SwingTimeMul() const { return 1.f - 0.05f * GetLevel((int32)EFCUpgrade::SwingSpeed); }
	float ChargeTimeMul() const { return 1.f - 0.08f * GetLevel((int32)EFCUpgrade::ChargeSpeed); }
	float ParryBonus() const { return 0.03f * GetLevel((int32)EFCUpgrade::ParryWindow); }
	int32 BonusHP() const { return GetLevel((int32)EFCUpgrade::MaxHP); }
	FString GetChallengeLine(int32 C) const;
	/** One line per challenge: "Key=DONE" or "Key=progress/threshold". */
	FString GetChallengeStates() const;
	FString GetUpgradeLine(int32 U) const;

	// ---- Actions (each saves) ----
	bool SetCore(int32 C);
	bool BuyUpgrade(int32 U);
	/** Free respec: all upgrade levels back to 0 (unlock purchases stay). */
	void Respec();
	bool BuyCore(int32 C);
	bool BuyPart(int32 P);
	void UnlockAll();  // debug: all cores / parts + 40 points

	// ---- Gameplay events ----
	void OnWeaponHit(const FFCHitInfo& Info, AActor* Target, const AFCDotWeapon* W);
	void OnParry();
	void OnDaggerComboAllHit();

	// ---- Save glue ----
	/** Boss-clear / start rewards from the pencil's save fields, then copy Data into S->Prog. Called by AFCPencilCharacter::SaveProgress. */
	void OnPencilSave(UFCProgressSave* S);
	/** Load-modify-write of the shared slot (never wipes the pencil fields). */
	void Save();

	FFCProgressionData Data;

private:
	void Normalize();
	bool SyncRewards(const UFCProgressSave* S);
	void AddProgress(int32 C, float Value, bool bMax);
	void Complete(int32 C);
	void Toast(const FString& Title, const FString& Sub);
	void StatsChanged();

	TArray<double> HitTimes, ParryTimes;
};
