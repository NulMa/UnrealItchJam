#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/SaveGame.h"
#include "FCStageShow.generated.h"

class UStaticMeshComponent;
class AFCNekormancerProp;
class AFCPencilCharacter;

/** Separate tiny save slot: which halves of the boss show were already seen (they become skippable). */
UCLASS()
class UFCShowSeenSave : public USaveGame
{
	GENERATED_BODY()
public:
	static const TCHAR* SlotName() { return TEXT("FCShowSeen"); }
	UPROPERTY() bool bEntranceSeen = false;
	UPROPERTY() bool bExitSeen = false;
};

enum class EFCShowState : uint8 { Idle, Entrance, Fight, Exit };

/**
 * Boss entrance / exit staging: house lights out, drumroll, curtain rise, cymbal + title card;
 * on the kill: hands bow, curtain falls, applause. Spawned by FCGameMode. Ticks after the pencil so it can
 * post-modulate the MPC_Stage spot/dark values the pencil writes every frame.
 */
UCLASS()
class AFCStageShow : public AActor
{
	GENERATED_BODY()
public:
	AFCStageShow();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void Tick(float DeltaTime) override;

	// ---- Static entry points used by the pencil (all safe when no show exists) ----
	/** True if the show took over the boss wake (boss stays dormant until the title card ends). */
	static bool TryBeginEntrance(UWorld* World);
	static void TryBeginExit(UWorld* World);
	/** True while the exit sequence is still running (pencil holds WRAP -> SceneSelect). */
	static bool IsExitBusy();
	static FString StateName();
	/** [H6] Boss-fight light override (phase transitions / desperation): multiplies the boss / player spot alphas; optionally re-aims the boss spot at a world point. Stays until ClearFightLight. */
	static void SetFightLight(float BossSpotMul, float PlayerSpotMul, bool bAimBossSpot = false, const FVector& AimWorld = FVector::ZeroVector, float AimRadius = 0.36f);
	static void ClearFightLight();
	/** [H6] Pitch multiplier on the playing music track (phase-2 "tempo up"); reset by any music change. */
	static void SetMusicPitch(float Pitch);

	/** "Idle" / "Entrance" / "Fight" / "Exit". */
	UFUNCTION(BlueprintCallable, Category = "Test") FString GetShowState() const;

	// ---- Durations (seconds, real time) ----
	UPROPERTY(EditAnywhere, Category = "Entrance") float DarkFade = 0.4f;
	UPROPERTY(EditAnywhere, Category = "Entrance") float RollDur = 1.2f;       // drumroll == curtain rise == boss spot fade-in
	UPROPERTY(EditAnywhere, Category = "Entrance") float RollPitchFrom = 0.75f;
	UPROPERTY(EditAnywhere, Category = "Entrance") float RollPitchTo = 1.7f;
	UPROPERTY(EditAnywhere, Category = "Entrance") float TitleScaleIn = 0.15f;
	UPROPERTY(EditAnywhere, Category = "Entrance") float TitleHold = 1.2f;     // input unlocks + boss wakes after scale-in + hold
	UPROPERTY(EditAnywhere, Category = "Entrance") float PlayerSpotFade = 0.5f;
	UPROPERTY(EditAnywhere, Category = "Exit") float DeathSheetWait = 1.7f;    // death sheet + slow-mo before the bow
	UPROPERTY(EditAnywhere, Category = "Exit") float BowDur = 0.8f;
	UPROPERTY(EditAnywhere, Category = "Exit") float BowDepth = 260.f;
	UPROPERTY(EditAnywhere, Category = "Exit") float CurtainFallDur = 1.0f;
	UPROPERTY(EditAnywhere, Category = "Exit") float ApplauseDur = 2.0f;
	UPROPERTY(EditAnywhere, Category = "Exit") float ApplauseVolume = 0.2f;
	// ---- Curtain ----
	UPROPERTY(EditAnywhere, Category = "Curtain") float CurtainWidth = 2000.f;   // both flats together
	UPROPERTY(EditAnywhere, Category = "Curtain") float CurtainHeight = 1400.f;
	UPROPERTY(EditAnywhere, Category = "Curtain") float CurtainYOffset = 120.f;  // toward the camera from the boss plane
	UPROPERTY(EditAnywhere, Category = "Curtain") FLinearColor CurtainTint = FLinearColor(0.55f, 0.04f, 0.05f, 1.f);

private:
	void BeginEntrance();
	void BeginExit();
	void FinishEntrance(bool bSkipped);
	void FinishExit();
	void TickEntrance(float Dt);
	void TickExit(float Dt);
	void BuildCurtain(const FVector& BossBase);
	void SetCurtainRise(float Alpha01);  // 0 = down (covering), 1 = fully raised
	void ApplyStageOverrides();
	bool SkipPressed() const;
	void LoadSeen();
	void SaveSeen();
	AFCPencilCharacter* Pencil() const;

	EFCShowState State = EFCShowState::Idle;
	float T = 0.f;
	float DarkAmt = 0.f, BossSpotMul = 1.f, PlayerSpotMul = 1.f;
	// entrance
	bool bCymbalDone = false, bWoke = false;
	float NextRollAt = 0.f;
	int32 RollHits = 0;
	// exit
	bool bBowStarted = false, bCurtainFalling = false;
	float ApplauseAcc = 0.f, ApplauseT = -1.f;
	bool bEntranceSeen = false, bExitSeen = false;

	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Flats;
	// Music + drumroll (E4 audio, /Game/FinalCut/Audio).
	UPROPERTY() TObjectPtr<class UAudioComponent> Music;
	UPROPERTY() TObjectPtr<class UAudioComponent> Roll;
	FString CurMusic;
	void SetMusic(const TCHAR* Name, float Volume = 0.32f);
	void StopRoll();
	TArray<FVector> FlatBaseLoc;
	TWeakObjectPtr<AFCNekormancerProp> BossRef;
	float CurtainTravel = 1500.f;
	bool bTitleActive = false;
	// [H6] fight light override
	void ApplyFightLight();
	bool bFightLight = false, bFLAim = false;
	float FLBoss = 1.f, FLPlayer = 1.f, FLAimR = 0.36f;
	FVector FLAimW = FVector::ZeroVector;
};
