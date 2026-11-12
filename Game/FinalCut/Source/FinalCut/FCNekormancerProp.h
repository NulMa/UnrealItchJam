#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FCHittable.h"
#include "Containers/Ticker.h"
#include "FCNekormancerProp.generated.h"

class UFCSpriteComponent;
class UBoxComponent;
class UStaticMeshComponent;
class UTexture2D;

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
	FString PhaseBanner = TEXT("PHASE 2");
	FLinearColor BodyFill = FLinearColor(0.045f, 0.035f, 0.035f, 1.f);  // silhouette plate colour behind the body line art
};

/** Look/scale check for the boss: body, two hands with baits on lines. No AI. Takes hits like the dummy. */
UCLASS()
class AFCNekormancerProp : public AActor, public IFCHittable
{
	GENERATED_BODY()
public:
	AFCNekormancerProp();
	virtual void BeginPlay() override;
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

	/** True when the source art faces left (flipped to face a player on the +X side). */
	UPROPERTY(EditAnywhere, Category = "Look") bool bArtFacesLeft = true;

	float TotalDamage = 0.f;

	UPROPERTY(EditAnywhere, Category = "Boss") float MaxHP = 300.f;
	UPROPERTY(EditAnywhere, Category = "Boss") float CatReflectDamage = 40.f;

	UFUNCTION(BlueprintCallable, Category = "Test") float GetBossHP() const { return BossHP; }
	/** "Idle" between patterns, otherwise "Reposition" / "Swap" / "CatDash"; "Dead" after the kill. */
	UFUNCTION(BlueprintCallable, Category = "Test") FString GetPatternName() const;
	/** Interrupt and start a pattern now: "Reposition", "Swap", "CatDash". */
	UFUNCTION(BlueprintCallable, Category = "Test") void ForcePattern(const FString& Name);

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
	/** A reflected cat hit the body: big damage + large stage juice. */
	void CatImpact(const FVector& Pt, const FVector& Dir);

protected:
	// ---- Hooks for boss variants (AFCTalchumBoss). The base implementations are the Nekormancer behaviour. ----
	virtual void UpdateAI(float Dt);
	/** Called once when HP first drops to <= 50% (bPhase2 is already set). */
	virtual void OnPhase2();
	/** End of ResetBoss (variant state reset). */
	virtual void OnResetBoss() {}
	virtual FString PatternNameImpl() const;
	/** True if the variant handled the forced pattern name. */
	virtual bool ForcePatternImpl(const FString& Name) { return false; }
	/** Art bottom-centre of hand I (from its texel boxes) as an offset from the hand sprite centre (sprite-local X/Z, cm). */
	FVector HandArtBottomOffset(int32 I) const;
	/** Per-hand idle-bob multiplier (1 = normal bob, 0 = still). */
	float HandBobMul[2] = { 1.f, 1.f };

	enum class EPat : uint8 { None, Reposition, Swap, CatDash };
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

	bool bDormant = true;
	bool bAltRects = false;  // true: talchum (Malttugi) silhouette hitbox tables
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
};
