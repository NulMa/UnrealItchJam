#include "FCProgression.h"
#include "FCProgressSave.h"
#include "FCDotWeapon.h"
#include "FCHUDWidget.h"
#include "FCSound.h"
#include "FCPencilCharacter.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/PlatformTime.h"

// ------------------------------------------------------------------ data tables (docs/research_progression.md 3.x)
namespace
{
	const FFCCoreDef GCores[FCProg::NumCores] = {
		{ TEXT("None"),   TEXT("No core"), TEXT("Default swing physics."), 0 },
		{ TEXT("Dagger"), TEXT("Dagger core"), TEXT("Charged: 3 quick hits at 3x swing speed (60% damage each)."), 3 },
		{ TEXT("Sword"),  TEXT("Sword core"), TEXT("Parry window x1.5. Charged: counter stance (hold, max 1 s); a parry in stance fires a counter slash (x1.5)."), 3 },
		{ TEXT("Hammer"), TEXT("Hammer core"), TEXT("Charged slam damage x1.25."), 3 },
		{ TEXT("Axe"),    TEXT("Axe core"), TEXT("Charged slam bleeds the target: 35% of the slam damage over 3 s."), 3 },
		{ TEXT("Spear"),  TEXT("Spear core"), TEXT("Attacks thrust toward the mouse. Charged: short dash thrust."), 3 },
	};
	const FFCPartDef GParts[FCProg::NumParts] = {
		{ TEXT("Thread"),   TEXT("Thread"),   't', 5,  0.5f, 99, 2, TEXT("Links pieces up to 3 cells away (ignores the connection rule)."), TEXT("Pieces held only by thread deal -20% damage.") },
		{ TEXT("Launcher"), TEXT("Launcher"), 'l', 6,  6.0f, 1,  2, TEXT("Fires a shot at the nearest enemy every 4 s (25% of weapon mass as damage)."), TEXT("Heavy: 6 kg. Max 1.") },
		{ TEXT("Lead"),     TEXT("Lead"),     'p', 7,  7.0f, 1,  0, TEXT("Double-mass block: 7 kg in one cell."), TEXT("Slows the swing. Max 1.") },
		{ TEXT("Feather"),  TEXT("Feather"),  'f', 8,  0.3f, 99, 2, TEXT("Nearly weightless cell (0.3 kg): big shapes, light swing."), TEXT("Feather columns barely hurt.") },
		{ TEXT("Echo"),     TEXT("Echo"),     'e', 9,  2.0f, 1,  2, TEXT("Every swing hit replays 0.5 s later at 50% damage."), TEXT("+0.08 s recovery after every swing. Max 1.") },
		{ TEXT("Booster"),  TEXT("Booster"),  'r', 10, 4.0f, 1,  2, TEXT("Charged attacks swing 30% faster."), TEXT("Recoil shoves you backward on charged attacks. Max 1.") },
	};
	const FFCUpgradeDef GUpgrades[FCProg::NumUpgrades] = {
		{ TEXT("Weight"),      TEXT("Weight limit"), 4, { 2, 2, 3, 3 }, TEXT("+10% weight limit") },
		{ TEXT("SwingSpeed"),  TEXT("Swing speed"),  3, { 2, 2, 3, 0 }, TEXT("-5% swing time") },
		{ TEXT("ChargeSpeed"), TEXT("Charge speed"), 3, { 1, 2, 2, 0 }, TEXT("-8% charge time") },
		{ TEXT("Parry"),       TEXT("Parry window"), 2, { 2, 2, 0, 0 }, TEXT("+0.03 s parry window") },
		{ TEXT("Dots"),        TEXT("Dot budget"),   2, { 2, 3, 0, 0 }, TEXT("+20 dots") },
		{ TEXT("HP"),          TEXT("Max HP"),       2, { 2, 3, 0, 0 }, TEXT("+1 heart") },
	};
	// Thresholds are raw weapon damage (before any boss-side cap). Preset estimates: dagger tap ~45, hammer tap ~190, hammer full slam ~310 (x1.25 core = ~390).
	const FFCChallengeDef GChallenges[FCProg::NumChallenges] = {
		{ TEXT("Rapid"),       TEXT("Rapid Fire"),   TEXT("Land 5 hits within 1 s"), 5.f, 1, -1 },
		{ TEXT("Haymaker"),    TEXT("Haymaker"),     TEXT("Deal 250+ damage in one hit"), 250.f, 1, -1 },
		{ TEXT("Giant"),       TEXT("Giant Weapon"), TEXT("Hit with a weapon at 90%+ of your weight limit"), 1.f, 0, (int32)EFCPart::Booster },
		{ TEXT("Toothpick"),   TEXT("Toothpick"),    TEXT("Deal 300 total damage with a weapon of 6 dots or fewer"), 300.f, 0, (int32)EFCPart::Feather },
		{ TEXT("CoreMaster"),  TEXT("Core Master"),  TEXT("Land a hit with each of the 5 cores"), 5.f, 2, -1 },
		{ TEXT("ParryAdept"),  TEXT("Parry Adept"),  TEXT("Parry 3 times within 30 s"), 3.f, 1, -1 },
		{ TEXT("Bloodletter"), TEXT("Bloodletter"),  TEXT("Deal 150 total bleed damage (axe core)"), 150.f, 1, -1 },
		{ TEXT("PerfectSlam"), TEXT("Perfect Slam"), TEXT("Deal 350+ with one hammer-core slam"), 350.f, 1, -1 },
		{ TEXT("Flurry"),      TEXT("Flurry"),       TEXT("Land all 3 dagger-combo hits on one target"), 1.f, 1, -1 },
		{ TEXT("Riposte"),     TEXT("Riposte"),      TEXT("Land a sword-core counter slash"), 1.f, 0, (int32)EFCPart::Echo },
		{ TEXT("Lancer"),      TEXT("Lancer"),       TEXT("Hit with a spear-core dash thrust"), 1.f, 1, -1 },
		{ TEXT("LooseEnds"),   TEXT("Loose Ends"),   TEXT("Deal 300 total damage with a thread weapon"), 300.f, 1, -1 },
	};

	template<typename T> int32 FindByKey(const T* Arr, int32 N, const FString& S)
	{
		for (int32 i = 0; i < N; ++i)
			if (S.Equals(Arr[i].Key, ESearchCase::IgnoreCase) || S.Equals(Arr[i].Name, ESearchCase::IgnoreCase)) return i;
		return -1;
	}
}

namespace FCProg
{
	const FFCCoreDef& Core(int32 I) { return GCores[FMath::Clamp(I, 0, NumCores - 1)]; }
	const FFCPartDef& Part(int32 I) { return GParts[FMath::Clamp(I, 0, NumParts - 1)]; }
	const FFCUpgradeDef& Upgrade(int32 I) { return GUpgrades[FMath::Clamp(I, 0, NumUpgrades - 1)]; }
	const FFCChallengeDef& Challenge(int32 I) { return GChallenges[FMath::Clamp(I, 0, NumChallenges - 1)]; }
	int32 FindCore(const FString& S) { return FindByKey(GCores, NumCores, S); }
	int32 FindPart(const FString& S) { return FindByKey(GParts, NumParts, S); }
	int32 FindUpgrade(const FString& S) { return FindByKey(GUpgrades, NumUpgrades, S); }
	int32 PartFromArt(TCHAR C)
	{
		for (int32 i = 0; i < NumParts; ++i) if (GParts[i].Art == C) return i;
		return -1;
	}
	int32 CountPart(const TArray<FString>& Art, int32 P)
	{
		if (P < 0 || P >= NumParts) return 0;
		int32 N = 0;
		for (const FString& R : Art) for (TCHAR C : R) if (C == GParts[P].Art) ++N;
		return N;
	}
	int32 CountCells(const TArray<FString>& Art)
	{
		int32 N = 0;
		for (const FString& R : Art) for (TCHAR C : R) if (C != '.' && C != ' ') ++N;
		return N;
	}
}

// ------------------------------------------------------------------ subsystem
UFCProgression* UFCProgression::Get(const UObject* Ctx)
{
	if (!Ctx || !GEngine) return nullptr;
	const UWorld* W = GEngine->GetWorldFromContextObject(Ctx, EGetWorldErrorMode::ReturnNull);
	const UGameInstance* GI = W ? W->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UFCProgression>() : nullptr;
}

void UFCProgression::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	UFCProgressSave* S = nullptr;
	if (UGameplayStatics::DoesSaveGameExist(UFCProgressSave::SlotName(), 0))
		S = Cast<UFCProgressSave>(UGameplayStatics::LoadGameFromSlot(UFCProgressSave::SlotName(), 0));
	if (S) Data = S->Prog;
	Normalize();
	if (SyncRewards(S)) Save();
}

void UFCProgression::Normalize()
{
	Data.UpgradeLevels.SetNum(FCProg::NumUpgrades);
	for (int32 i = 0; i < FCProg::NumUpgrades; ++i) Data.UpgradeLevels[i] = FMath::Clamp(Data.UpgradeLevels[i], 0, GUpgrades[i].MaxLevel);
	Data.ChallengeProgress.SetNum(FCProg::NumChallenges);
	if (!IsCoreUnlocked(Data.EquippedCore)) Data.EquippedCore = 0;
}

bool UFCProgression::SyncRewards(const UFCProgressSave* S)
{
	bool bChanged = false;
	if (!Data.bStartGranted)
	{
		Data.bStartGranted = true;
		Data.PointsEarned += FCProg::StartPoints;
		Data.CoreMask |= (1 << (int32)EFCCore::Dagger) | (1 << (int32)EFCCore::Hammer);
		Data.PartMask |= (1 << (int32)EFCPart::Lead);
		bChanged = true;
	}
	if (S && S->BestTakeScene1 > 0 && !Data.bBoss1Rewarded)
	{
		Data.bBoss1Rewarded = true;
		Data.PointsEarned += FCProg::Boss1Points;
		Data.CoreMask |= 1 << (int32)EFCCore::Sword;
		Data.PartMask |= 1 << (int32)EFCPart::Launcher;
		Toast(TEXT("SCENE 1 WRAPPED"), FString::Printf(TEXT("+%d points  -  Sword core + Launcher part unlocked"), FCProg::Boss1Points));
		bChanged = true;
	}
	if (S && S->bScene2Cleared && !Data.bBoss2Rewarded)
	{
		Data.bBoss2Rewarded = true;
		Data.PointsEarned += FCProg::Boss2Points;
		Data.CoreMask |= 1 << (int32)EFCCore::Spear;
		Data.PartMask |= 1 << (int32)EFCPart::Thread;
		Toast(TEXT("SCENE 2 WRAPPED"), FString::Printf(TEXT("+%d points  -  Spear core + Thread part unlocked"), FCProg::Boss2Points));
		bChanged = true;
	}
	return bChanged;
}

void UFCProgression::OnPencilSave(UFCProgressSave* S)
{
	if (!S) return;
	Normalize();
	SyncRewards(S);
	S->Prog = Data;
}

void UFCProgression::Save()
{
	UFCProgressSave* S = nullptr;
	if (UGameplayStatics::DoesSaveGameExist(UFCProgressSave::SlotName(), 0))
		S = Cast<UFCProgressSave>(UGameplayStatics::LoadGameFromSlot(UFCProgressSave::SlotName(), 0));
	if (!S) S = Cast<UFCProgressSave>(UGameplayStatics::CreateSaveGameObject(UFCProgressSave::StaticClass()));
	if (!S) return;
	S->Prog = Data;  // only our field changes; pencil fields are whatever is on disk (the pencil saves on every change)
	UGameplayStatics::SaveGameToSlot(S, UFCProgressSave::SlotName(), 0);
}

int32 UFCProgression::GetUpgradeSpent() const
{
	int32 Sum = 0;
	for (int32 u = 0; u < FCProg::NumUpgrades; ++u)
		for (int32 l = 0; l < GetLevel(u) && l < 4; ++l) Sum += GUpgrades[u].Cost[l];
	return Sum;
}

int32 UFCProgression::NextCost(int32 U) const
{
	if (U < 0 || U >= FCProg::NumUpgrades) return -1;
	const int32 L = GetLevel(U);
	return L >= GUpgrades[U].MaxLevel ? -1 : GUpgrades[U].Cost[L];
}

void UFCProgression::StatsChanged()
{
	const UGameInstance* GI = GetGameInstance();
	if (AFCPencilCharacter* P = GI ? Cast<AFCPencilCharacter>(UGameplayStatics::GetPlayerPawn(GI->GetWorld(), 0)) : nullptr)
		P->H3ApplyProgression();
}

bool UFCProgression::SetCore(int32 C)
{
	if (C < 0 || C >= FCProg::NumCores || !IsCoreUnlocked(C)) return false;
	Data.EquippedCore = (uint8)C;
	Save(); StatsChanged();
	return true;
}

bool UFCProgression::BuyUpgrade(int32 U)
{
	const int32 Cost = NextCost(U);
	if (Cost < 0 || Cost > GetPoints()) return false;
	Data.UpgradeLevels[U] += 1;
	Save(); StatsChanged();
	return true;
}

void UFCProgression::Respec()
{
	for (int32& L : Data.UpgradeLevels) L = 0;
	Save(); StatsChanged();
}

bool UFCProgression::BuyCore(int32 C)
{
	if (C <= 0 || C >= FCProg::NumCores || IsCoreUnlocked(C) || GCores[C].UnlockCost > GetPoints()) return false;
	Data.UnlockSpent += GCores[C].UnlockCost;
	Data.CoreMask |= 1 << C;
	Save();
	return true;
}

bool UFCProgression::BuyPart(int32 P)
{
	if (P < 0 || P >= FCProg::NumParts || IsPartUnlocked(P) || GParts[P].UnlockCost > GetPoints()) return false;
	Data.UnlockSpent += GParts[P].UnlockCost;
	Data.PartMask |= 1 << P;
	Save();
	return true;
}

void UFCProgression::UnlockAll()
{
	Data.CoreMask = (1 << FCProg::NumCores) - 1;
	Data.PartMask = (1 << FCProg::NumParts) - 1;
	Data.PointsEarned += 40;
	Save(); StatsChanged();
}

void UFCProgression::Toast(const FString& Title, const FString& Sub)
{
	UFCHUDWidget::NotifyToast(Title, Sub);
	if (const UGameInstance* GI = GetGameInstance())
		if (UWorld* W = GI->GetWorld()) FFCSound::PlayOne2D(W, TEXT("sfx_sparkle"), 0.5f, 1.15f);
}

void UFCProgression::Complete(int32 C)
{
	if (C < 0 || C >= FCProg::NumChallenges || IsChallengeDone(C)) return;
	const FFCChallengeDef& D = GChallenges[C];
	Data.ChallengeDoneMask |= 1 << C;
	Data.ChallengeProgress[C] = D.Threshold;
	FString Reward;
	if (D.RewardSP > 0) { Data.PointsEarned += D.RewardSP; Reward = FString::Printf(TEXT("+%d point%s"), D.RewardSP, D.RewardSP > 1 ? TEXT("s") : TEXT("")); }
	if (D.RewardPart >= 0)
	{
		Data.PartMask |= 1 << D.RewardPart;
		Reward += (Reward.IsEmpty() ? TEXT("") : TEXT("  ")) + FString::Printf(TEXT("%s part unlocked"), GParts[D.RewardPart].Name);
	}
	UE_LOG(LogTemp, Log, TEXT("FC: challenge complete: %s (%s)"), D.Name, *Reward);
	Toast(FString::Printf(TEXT("CHALLENGE: %s"), D.Name), Reward);
	Save();
}

void UFCProgression::AddProgress(int32 C, float Value, bool bMax)
{
	if (IsChallengeDone(C)) return;
	float& P = Data.ChallengeProgress[C];
	P = bMax ? FMath::Max(P, Value) : P + Value;
	if (P >= GChallenges[C].Threshold - KINDA_SMALL_NUMBER) Complete(C);
}

void UFCProgression::OnWeaponHit(const FFCHitInfo& I, AActor* Target, const AFCDotWeapon* W)
{
	Normalize();
	const double Now = FPlatformTime::Seconds();
	const bool bDirect = !I.bDoT && I.Kind != EFCAttackKind::Echo && I.Kind != EFCAttackKind::Launcher;
	if (bDirect)
	{
		HitTimes.Add(Now);
		HitTimes.RemoveAll([Now](double T) { return Now - T > 1.0; });
		AddProgress((int32)EFCChallenge::Rapid, (float)HitTimes.Num(), true);
		AddProgress((int32)EFCChallenge::Haymaker, I.Damage, true);
		if (I.Core > 0 && I.Core < FCProg::NumCores)
		{
			Data.CoreHitMask |= 1 << I.Core;
			AddProgress((int32)EFCChallenge::CoreMaster, (float)FMath::CountBits((uint32)(Data.CoreHitMask & 0x3E)), true);
		}
		if (I.Kind == EFCAttackKind::Slam && I.Core == (uint8)EFCCore::Hammer) AddProgress((int32)EFCChallenge::PerfectSlam, I.Damage, true);
		if (I.Kind == EFCAttackKind::Counter) AddProgress((int32)EFCChallenge::Riposte, 1.f, true);
		if (I.Kind == EFCAttackKind::DashThrust) AddProgress((int32)EFCChallenge::Lancer, 1.f, true);
		if (W && W->Mass >= 0.9f * WeightLimit()) AddProgress((int32)EFCChallenge::Giant, 1.f, true);
	}
	if (I.Kind == EFCAttackKind::Bleed) AddProgress((int32)EFCChallenge::Bloodletter, I.Damage, false);
	if (W && W->Art.Num())
	{
		if (FCProg::CountCells(W->Art) <= 6) AddProgress((int32)EFCChallenge::Toothpick, I.Damage, false);
		if (FCProg::CountPart(W->Art, (int32)EFCPart::Thread) > 0) AddProgress((int32)EFCChallenge::LooseEnds, I.Damage, false);
	}
}

void UFCProgression::OnParry()
{
	Normalize();
	const double Now = FPlatformTime::Seconds();
	ParryTimes.Add(Now);
	ParryTimes.RemoveAll([Now](double T) { return Now - T > 30.0; });
	AddProgress((int32)EFCChallenge::ParryAdept, (float)ParryTimes.Num(), true);
}

void UFCProgression::OnDaggerComboAllHit()
{
	Normalize();
	AddProgress((int32)EFCChallenge::Flurry, 1.f, true);
}

FString UFCProgression::GetChallengeLine(int32 C) const
{
	const FFCChallengeDef& D = FCProg::Challenge(C);
	FString Reward = D.RewardSP > 0 ? FString::Printf(TEXT("+%d"), D.RewardSP) : FString();
	if (D.RewardPart >= 0) Reward += (Reward.IsEmpty() ? TEXT("") : TEXT(" ")) + FString(GParts[D.RewardPart].Name);
	if (IsChallengeDone(C)) return FString::Printf(TEXT("[x] %s - %s"), D.Name, D.Desc);
	const float P = Data.ChallengeProgress.IsValidIndex(C) ? Data.ChallengeProgress[C] : 0.f;
	return FString::Printf(TEXT("[ ] %s - %s  (%.0f/%.0f)  [%s]"), D.Name, D.Desc, FMath::Min(P, D.Threshold), D.Threshold, *Reward);
}

FString UFCProgression::GetChallengeStates() const
{
	FString Out;
	for (int32 c = 0; c < FCProg::NumChallenges; ++c)
	{
		const FFCChallengeDef& D = GChallenges[c];
		const float P = Data.ChallengeProgress.IsValidIndex(c) ? Data.ChallengeProgress[c] : 0.f;
		if (c) Out += TEXT("\n");
		Out += IsChallengeDone(c) ? FString::Printf(TEXT("%s=DONE"), D.Key) : FString::Printf(TEXT("%s=%.0f/%.0f"), D.Key, FMath::Min(P, D.Threshold), D.Threshold);
	}
	return Out;
}

FString UFCProgression::GetUpgradeLine(int32 U) const
{
	const FFCUpgradeDef& D = FCProg::Upgrade(U);
	const int32 C = NextCost(U);
	return FString::Printf(TEXT("%s  %d/%d  (%s)  %s"), D.Name, GetLevel(U), D.MaxLevel, D.Desc, C < 0 ? TEXT("MAX") : *FString::Printf(TEXT("next: %d pt"), C));
}
