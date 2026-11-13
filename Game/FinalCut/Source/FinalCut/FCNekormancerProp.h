#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FCHittable.h"
#include "Containers/Ticker.h"
#include "FCTelegraph.h"
#include "FCNekormancerProp.generated.h"

class UFCSpriteComponent;
class UBoxComponent;
class UStaticMeshComponent;
class UTexture2D;
class AFCPencilCharacter;
class AFCCat;
struct FFCCatOpts;

/**
 * Per-boss data kit: sprite base names (under /Game/AniDoodle/Sprites, each with an optional <Name>_Fill twin),
 * card text, fight music and projectile skin. Defaults = Nekormancer. A missing texture falls back to the
 * Nekormancer one (logged), so a half-delivered art set never crashes.
 */
struct FFCBossKit
{
	FString Body = TEXT("Nekormancer_Body");
	FString BodyPhase2;                                  // body sheet after the phase change (empty = keep Body)
	FString HandA = TEXT("Nekormancer_HandA");
	FString HandB = TEXT("Nekormancer_handB");
	FString BaitA = TEXT("Nekormancer_BaitA");
	FString BaitB = TEXT("Nekormancer_BaitB");
	FString Dead = TEXT("Nekormancer_Dead");
	FString ProjectileA = TEXT("Nekormancer_mariocatA");  // dash sprite
	FString ProjectileB = TEXT("Nekormancer_mariocatB");  // reflected sprite (empty = keep A)
	bool bCatProjectile = true;                          // true: cat content rects / facing; false: whole-frame spinning shard
	bool bHasBaits = true;                               // false: baits + lines hidden, bait boxes off
	FString DisplayName = TEXT("NEKORMANCER");
	FString Subtitle = TEXT("the Cat Conjurer");
	FString FightMusic = TEXT("bgm_fight");
	FString PhaseBanner = TEXT("ENCORE!");
	FLinearColor BodyFill = FLinearColor(0.045f, 0.035f, 0.035f, 1.f);  // silhouette plate colour behind the body line art
};

/**
 * [H6] Boss damage / HP-budget tuning (docs/research_bosses.md section 4, revised by the user 11/13):
 *  - NO per-hit cap. Heavy weapons are allowed to hit hard; the player's weight limit bounds damage.
 *  - Gates only: HP clamps at PhaseGatePct until the phase transition has played (invulnerable meanwhile),
 *    and at DesperationPct until the desperation attack has played. A single hit can never skip a gate.
 *  - Stagger meter (Sekiro-like posture): each hit adds StaggerPerHit + StaggerPerPctHP * (hit as % of MaxHP),
 *    so heavy hits fill it much faster. Full = StaggerTime seconds staggered, damage x StaggerDamageMul,
 *    then StaggerResistTime seconds of resistance (gain x StaggerResistMul).
 *  - MaxHP from a DPS budget:  MaxHP = TargetTTKSeconds * ExpectedDPS * UptimeFraction.
 *      ExpectedDPS = sustained DPS of a MID-tier build while actually swinging (estimate until measured with
 *      GetRollingDPS / LogDPS): light ~8, mid ~12, heavy ~30 (heavy from the 11/13 report "300 HP gone in <10 s").
 *      UptimeFraction = share of the fight the player can hit (openings + safe windows) ~0.45.
 *      Nekormancer: 180 s * 12 * 0.45 = 972 HP -> heavy build ~72 s, mid ~180 s, light ~270 s.
 *      Talchum:     225 s * 12 * 0.45 = 1215 HP (about 25% longer, research table).
 *  - Optional research rules, OFF by default (user: they punish heavy builds): opening diminishing, mid-attack reduction.
 */
USTRUCT(BlueprintType)
struct FFCBossTuning
{
	GENERATED_BODY()

	// ---- HP budget ----
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HP") bool bDeriveMaxHP = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HP") float TargetTTKSeconds = 180.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HP") float ExpectedDPS = 45.f;   // measured 11/13: mid-build sustained 40-50 DPS at full uptime
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HP") float UptimeFraction = 0.45f;

	// ---- gates ----
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gates") float PhaseGatePct = 0.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gates") float PhaseTransitionTime = 3.4f;
	/** HP share that triggers the desperation attack (0 = none). HP clamps here until it has played. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gates") float DesperationPct = 0.2f;

	// ---- parry / reflect (fixed share of MaxHP: the gimmick answer is always worth the same) ----
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Reflect") float ReflectDamagePct = 0.13f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Reflect") float FinaleReflectPct = 0.15f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Reflect") float ReflectStagger = 30.f;

	// ---- stagger meter ----
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stagger") float StaggerMax = 100.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stagger") float StaggerPerHit = 3.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stagger") float StaggerPerPctHP = 6.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stagger") float StaggerTime = 2.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stagger") float StaggerDamageMul = 1.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stagger") float StaggerResistTime = 6.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stagger") float StaggerResistMul = 0.3f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stagger") float StaggerDecayDelay = 3.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stagger") float StaggerDecayPerSec = 8.f;

	// ---- openings ----
	/** Damage multiplier inside the special openings (talchum call & response / bare-face opening). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Openings") float OpeningBonusMul = 1.5f;
	/** OFF by default: 3rd+ hit inside one opening x DiminishMul, 5th+ x DiminishMul2. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Openings") bool bOpeningDiminish = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Openings") float DiminishMul = 0.6f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Openings") float DiminishMul2 = 0.35f;
	/** OFF by default: hits while the boss telegraphs / attacks x AttackingDamageMul. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Openings") bool bReduceWhileAttacking = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Openings") float AttackingDamageMul = 0.25f;

	// ---- telegraphs ----
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Telegraph") float Phase2TelegraphMul = 0.75f;

	float DerivedMaxHP() const { return FMath::Max(1.f, FMath::RoundToFloat(TargetTTKSeconds * ExpectedDPS * UptimeFraction)); }
};

/** Boss base (= the Nekormancer): body, two hands with baits on lines, shuffled-bag attack sequencer, damage model. */
UCLASS()
class AFCNekormancerProp : public AActor, public IFCHittable
{
	GENERATED_BODY()
public:
	AFCNekormancerProp();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void Tick(float DeltaTime) override;
	virtual void ReceiveFCHit(float Damage, int32 Stage, const FVector& Dir) override;

	/** Per-part silhouette boxes (texel rects from docs/spike-hitboxes.json). Block only ECC_Visibility. */
	UPROPERTY() TArray<TObjectPtr<UBoxComponent>> BodyBoxes;
	UPROPERTY() TArray<TObjectPtr<UBoxComponent>> HandABoxes;
	UPROPERTY() TArray<TObjectPtr<UBoxComponent>> HandBBoxes;
	UPROPERTY() TArray<TObjectPtr<UBoxComponent>> BaitABoxes;
	UPROPERTY() TArray<TObjectPtr<UBoxComponent>> BaitBBoxes;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UFCSpriteComponent> Body;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UFCSpriteComponent> HandA;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UFCSpriteComponent> HandB;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UFCSpriteComponent> BaitA;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UFCSpriteComponent> BaitB;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> LineA;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> LineB;

	UPROPERTY(EditAnywhere, Category = "Reaction") float PunchStrength = 1.5f;
	UPROPERTY(EditAnywhere, Category = "Look") float BobAmp = 40.f;
	UPROPERTY(EditAnywhere, Category = "Look") float BobSpeed = 2.f;
	UPROPERTY(EditAnywhere, Category = "Look") float HandSpread = 800.f;
	UPROPERTY(EditAnywhere, Category = "Look") float LineLength = 150.f;
	/** [H6] Idle loop speed of the 4-frame body / hand sheets (hands run slightly off this so they never tick in lockstep). */
	UPROPERTY(EditAnywhere, Category = "Look") float IdleFPS = 6.f;

	// [H6] boss life (research 3.2): body float, drift, hand follow-through, anticipation
	UPROPERTY(EditAnywhere, Category = "Life") float FloatZAmp = 14.f;
	UPROPERTY(EditAnywhere, Category = "Life") float FloatZHz = 0.35f;
	UPROPERTY(EditAnywhere, Category = "Life") float FloatXAmp = 55.f;
	UPROPERTY(EditAnywhere, Category = "Life") float FloatXHz = 0.1f;
	UPROPERTY(EditAnywhere, Category = "Life") float DriftRange = 300.f;
	UPROPERTY(EditAnywhere, Category = "Life") float DriftTime = 0.65f;
	/** Hands follow the body with a first-order lag (1/s; 5 ~ 0.2 s). */
	UPROPERTY(EditAnywhere, Category = "Life") float HandLagSpeed = 5.f;
	UPROPERTY(EditAnywhere, Category = "Life") float AnticipationCm = 22.f;

	/** True when the source art faces left (flipped to face a player on the +X side). */
	UPROPERTY(EditAnywhere, Category = "Look") bool bArtFacesLeft = true;

	float TotalDamage = 0.f;

	/** Derived from Tuning (DPS budget) at BeginPlay when Tuning.bDeriveMaxHP. */
	UPROPERTY(EditAnywhere, Category = "Boss") float MaxHP = 972.f;
	/** Derived as MaxHP * Tuning.ReflectDamagePct at BeginPlay (if the pct > 0). */
	UPROPERTY(EditAnywhere, Category = "Boss") float CatReflectDamage = 126.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss") FFCBossTuning Tuning;
	/** Log "FC DPS" every 5 s while damage is being dealt. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss") bool bLogDPS = true;

	UFUNCTION(BlueprintCallable, Category = "Test") float GetBossHP() const { return BossHP; }
	/** "Idle" between patterns, else the attack name ("CatDash", "PawSlam", ...), "Opening", "Staggered", "PhaseTransition"; "Dead" after the kill. */
	UFUNCTION(BlueprintCallable, Category = "Test") FString GetPatternName() const;
	/** Interrupt and start a pattern now. Nekormancer: Reposition, Swap, CatDash, BaitDangle, PawSlam, CardVolley, HatPop, CrossfireDash, KittenRain, GrandFinale, Opening. */
	UFUNCTION(BlueprintCallable, Category = "Test") void ForcePattern(const FString& Name);
	// [H6] test hooks
	UFUNCTION(BlueprintCallable, Category = "Test") float GetStagger01() const { return FMath::Clamp(Stagger / FMath::Max(1.f, Tuning.StaggerMax), 0.f, 1.f); }
	UFUNCTION(BlueprintCallable, Category = "Test") bool IsStaggered() const { return StaggerLeft > 0.f; }
	UFUNCTION(BlueprintCallable, Category = "Test") bool IsPhaseTransitioning() const { return bPhaseTrans; }
	UFUNCTION(BlueprintCallable, Category = "Test") bool IsDesperationActive() const { return bDesperationActive; }
	UFUNCTION(BlueprintCallable, Category = "Test") bool IsOpening() const { return bOpen || IsStaggered(); }
	/** Damage actually dealt (after gates / multipliers) in the last 5 s of fight time, per second. */
	UFUNCTION(BlueprintCallable, Category = "Test") float GetRollingDPS() const;
	/** Raw incoming weapon damage (before gates / multipliers) in the last 5 s, per second: the weapon's real DPS. */
	UFUNCTION(BlueprintCallable, Category = "Test") float GetRollingRawDPS() const;
	UFUNCTION(BlueprintCallable, Category = "Test") float GetAverageDPS() const { return FightTime > 0.5f ? TotalDealt / FightTime : 0.f; }
	UFUNCTION(BlueprintCallable, Category = "Test") float GetTotalDamageDealt() const { return TotalDealt; }
	UFUNCTION(BlueprintCallable, Category = "Test") float GetFightTime() const { return FightTime; }
	/** Writes one "FC DPS" log line now (rolling 5 s dealt / raw, average, total, fight time, HP). */
	UFUNCTION(BlueprintCallable, Category = "Test") void LogDPS() const;
	UFUNCTION(BlueprintCallable, Category = "Test") void ResetDPS();
	/** Debug (measurement): refill HP to MaxHP without touching phase/pattern state. */
	UFUNCTION(BlueprintCallable, Category = "Test") void DebugRefillHP() { BossHP = MaxHP; }
	UFUNCTION(BlueprintCallable, Category = "Test") float GetTotalRawDamage() const { return TotalRaw; }

	/** Sprite names / card text / music / projectile skin (a subclass sets it in its constructor). */
	FFCBossKit Kit;
	bool IsPhase2() const { return bPhase2; }
	/** Running beat counter for beat-driven bosses (-1 = none / not started). */
	virtual int32 GetBeatIndex() const { return -1; }
	/** Kit texture with fallback: Name, else the Nekormancer Fallback (logged). Name == Fallback loads it directly. */
	static UTexture2D* LoadKitTex(const FString& Name, const TCHAR* Fallback);

	void ResetBoss();
	/** [StageShow] Curtain-call bow after death: hands reappear and dip DipCm down. Off restores the hidden dead look. */
	void SetBow(bool bOn, float DipCm);
	/** Dormant (rehearsal): no patterns, takes no hits, dimmed standby look. */
	void SetDormant(bool bOn);
	bool IsDormant() const { return bDormant; }
	bool IsDead() const { return Step == EStep::Dead; }
	FVector GetBodyCenter() const;
	/** XZ test of a circle against the body silhouette boxes. */
	bool OverlapsBody(const FVector& P, float Radius) const;
	/** A reflected projectile (or parried hand) hit the body: fixed damage (default CatReflectDamage) + stagger + large stage juice. */
	void CatImpact(const FVector& Pt, const FVector& Dir, float DamageOverride = -1.f, float StaggerOverride = -1.f);

protected:
	// ---- Hooks for boss variants (AFCTalchumBoss). The base implementations are the Nekormancer behaviour. ----
	virtual void UpdateAI(float Dt);
	/** Called once when HP first reaches the phase gate (bPhase2 is already set, the transition starts right after). */
	virtual void OnPhase2();
	/** End of ResetBoss (variant state reset). */
	virtual void OnResetBoss() {}
	virtual FString PatternNameImpl() const;
	/** True if the variant handled the forced pattern name. */
	virtual bool ForcePatternImpl(const FString& Name) { return false; }
	/** [H6] Cancel every running attack (stagger start, phase transition, death): zones, strikes, unlaunched projectiles. */
	virtual void OnInterrupt();
	/** [H6] Ticked instead of UpdateAI while staggered or transitioning (hands sag / glide home). */
	virtual void TickInterrupted(float Dt);
	/** [H6] Phase transition timeline, T = seconds since it began (PrevT = last tick's T, -1 on the first call). */
	virtual void TickPhaseTransition(float T, float PrevT);
	virtual void OnPhaseTransitionEnd();
	/** [H6] HP reached the desperation gate (clamped there). The variant starts its desperation attack and calls FinishDesperation. */
	virtual void OnDesperationGate() {}
	/** [H6] True while the boss is winding up / striking (for the optional bReduceWhileAttacking rule). */
	virtual bool IsAttacking() const { return (Step == EStep::Telegraph || Step == EStep::Active) && !bOpen; }

	/** Art bottom-centre of hand I (from its texel boxes) as an offset from the hand sprite centre (sprite-local X/Z, cm). */
	FVector HandArtBottomOffset(int32 I) const;
	/** Half width / height of hand I's opaque art (cm). */
	FVector2D HandArtHalfSize(int32 I) const;
	/** Per-hand idle-bob multiplier (1 = normal bob, 0 = still). */
	float HandBobMul[2] = { 1.f, 1.f };
	/** [H6] Hand follow-through offset (lagged body motion), actor-relative cm; included in the hand anchors. */
	float HandOffX[2] = { 0.f, 0.f }, HandOffZ[2] = { 0.f, 0.f };
	/** [H6] Body offset from the actor origin (drift + float + anticipation + hit kick), cm. */
	FVector2D BodyOff = FVector2D::ZeroVector;

	// [H6] damage model
	void ApplyBossDamage(float Raw, bool bReflect, float StaggerOverride);
	void AddStagger(float Amount);
	void BeginStagger();
	void BeginPhaseTransition();
	/** Releases the desperation HP gate (call when the desperation attack has played). */
	void FinishDesperation();
	float GateHP() const;
	float Stagger = 0.f, StaggerLeft = 0.f, StaggerResistLeft = 0.f, SinceHit = 100.f;
	bool bPhaseTrans = false; float PhaseT = 0.f;
	bool bDesperationPending = false, bDesperationActive = false, bDesperationDone = false;
	bool bOpen = false; float OpeningMul = 1.f; int32 OpeningHits = 0;
	struct FDmgSample { float T = 0.f; float Dealt = 0.f; float Raw = 0.f; };
	TArray<FDmgSample> DmgLog;
	float FightTime = 0.f, TotalDealt = 0.f, TotalRaw = 0.f, NextDPSLog = 5.f;

	// [H6] life
	void UpdateLife(float Dt);
	void StartDrift(float ToX, float Dur);
	float DriftFrom = 0.f, DriftTo = 0.f, DriftT = 1.f, DriftDur = 0.65f, DriftX = 0.f;
	float AnticX = 0.f, AnticTarget = 0.f, HitKick = 0.f, HitKickV = 0.f, SinkZ = 0.f, SinkTarget = 0.f, FloatMul = 1.f;
	float BodySpriteX() const;  // actor-relative X of the body art centre

	// [H6] shared strike helper: a zone + the time window in which it hurts (AtkT clock)
	struct FStrike { int32 Zone = 0; FFCZone Z; float At = 0.f, Len = 0.2f; bool bDone = false; FVector Knock = FVector(1, 0, 0); };
	TArray<FStrike> Strikes;
	float AtkT = 0.f;
	void AddStrike(const FFCZone& Z, float At, float Len, const FVector& Knock);
	void TickStrikes();
	void ClearStrikes();
	TArray<TWeakObjectPtr<class AFCCat>> Cats;
	class AFCCat* SpawnCat(const FVector& Spawn, const FVector& Bait, float Telegraph, const struct FFCCatOpts& Opts);
	bool AnyCatAlive() const;
	AFCPencilCharacter* Pencil() const;
	float PlaneY() const;  // gameplay plane (player Y)
	float FloorZ() const { return GetActorLocation().Z; }

	enum class EPat : uint8 { None, Reposition, Swap, CatDash, BaitDangle, PawSlam, CardVolley, HatPop, Crossfire, KittenRain, GrandFinale, Opening };
	enum class EStep : uint8 { Idle, Telegraph, Active, Recovery, Dead };
	void UpdateFacing();
	float Side() const { return bFlipped ? -1.f : 1.f; }
	bool bFlipped = false, bFacingInit = false;
	int32 PlayerSide = 0;
	void BeginTelegraph();
	void BeginActive();
	void BeginRecovery();
	void SetPartTint(const FLinearColor& C, bool bA, bool bB);
	void Die();
	float TelegraphLen() const;
	float HandZForBotZ(int32 I, float BotZ) const;
	FVector BaitWorld(int32 I) const;
	/** Actor-relative HX that puts hand I's art bottom-centre at world X. */
	float HXForArtWorldX(int32 I, float WorldX) const;
	EPat NextFromBag();
	void StartPattern(EPat N);

	bool bDormant = true;
	bool bAltRects = false;  // true: talchum silhouette hitbox tables
	bool bBowActive = false; float BowDip = 0.f;  // [StageShow]
	float Punch = 0.f, PunchVel = 0.f, FlashV = 0.f, FlashRate = 5.f, Time = 0.f, HandHeight = 700.f;
	float BossHP = 300.f;
	bool bPhase2 = false;
	EStep Step = EStep::Idle;
	EPat Pat = EPat::None, LastPat = EPat::None;
	float StepT = 0.f;
	float DeadT = -1.f;  // seconds since death began (-1 alive)
	int32 DashesLeft = 0, LastBait = 0;
	float HX[2] = { -800.f, 800.f }, HZ[2] = { 700.f, 700.f };
	float HStartX[2] = {}, HStartZ[2] = {}, HTargX[2] = {}, HTargZ[2] = {};
	TWeakObjectPtr<class AFCCat> CurCat;
	FTSTicker::FDelegateHandle SlowHandle;

	// [H6] Nekormancer sequencer state
	TArray<EPat> Bag;
	EPat LastAttack = EPat::None;
	int32 CycleAttacks = 0, CyclesDone = 0, AtkHand = 0;
	bool bCrossfireDemo = false;
	float AtkX[5] = {}, AtkDirX = -1.f;
	float BaitDrop01[2] = { 0.f, 0.f }, BaitSwayMul = 1.f;
	bool bRepositionNext = false, bHoldHandOff = false, bAtkFlag = false;
	void EndStagger();
};
