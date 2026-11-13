#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Containers/Ticker.h"
#include "FCPencilCharacter.generated.h"

class UCameraComponent;
class UFCSpriteComponent;
class UTexture2D;
class UFCSwingComponent;
class UFCFxComponent;
class AFCDotWeapon;
class UFCWeaponEditorWidget;
class UFCHUDWidget;
class AFCNekormancerProp;
class AFCParryDummy;
class UFCProgressSave;
class UFCMenuWidget;

/** Title / pause menu state. */
enum class EFCMenu : uint8 { None, Title, TitleControls, Pause, PauseControls };

/** Take/scene flow state. */
enum class EFCFlow : uint8 { Rehearsal, Scene1, Cut, Wrap, SceneSelect };

/** Pencil placeholder character: 2.5D side-view movement (XZ plane), mouse-aimed facing, dot-weapon swings. */
UCLASS()
class AFCPencilCharacter : public ACharacter
{
	GENERATED_BODY()
public:
	AFCPencilCharacter();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void Landed(const FHitResult& Hit) override;

	UFUNCTION(BlueprintCallable, Category = "Test") FString GetSpotDebug() const;
	UFUNCTION(BlueprintCallable, Category = "Test") void TestParryPress();
	UFUNCTION(BlueprintCallable, Category = "Test") void TestSwingPress();
	UFUNCTION(BlueprintCallable, Category = "Test") void TestSwingRelease();
	UFUNCTION(BlueprintCallable, Category = "Test") int32 GetPlayerHP() const { return PlayerHP; }
	UFUNCTION(BlueprintCallable, Category = "Test") void DebugSetPlayerHP(int32 HP) { PlayerHP = HP; }
	UFUNCTION(BlueprintCallable, Category = "Test") int32 GetTakeNumber() const { return TakeNumber; }

	// ---------------- Take / scene flow (test hooks live on the pencil) ----------------
	/** "Rehearsal_a".."Rehearsal_f" / "Scene1" / "Cut" / "Wrap" / "SceneSelect". */
	UFUNCTION(BlueprintCallable, Category = "Flow") FString GetFlowState() const;
	/** Jump straight to rehearsal step f (walk right to begin Scene 1). No-op outside rehearsal. */
	UFUNCTION(BlueprintCallable, Category = "Flow") void SkipRehearsal();
	/** Wake the boss if needed (starting Scene 1) and kill it: WRAP, then Scene Select after 2.5 s. */
	UFUNCTION(BlueprintCallable, Category = "Flow") void ForceBossDefeat();
	/** Scene Select choice: 0 = back to rehearsal, 1 = replay Scene 1, 2 = Scene 2 (Lvl_Madang; needs Scene 1 cleared). Ignored outside SceneSelect. */
	UFUNCTION(BlueprintCallable, Category = "Flow") void ChooseSceneSelect(int32 Choice);

	// ---------------- Scene 2 (talchum, Lvl_Madang) test hooks ----------------
	/** Boss display name ("NEKORMANCER" / "MALTTUGI"), empty without a boss. */
	UFUNCTION(BlueprintCallable, Category = "Flow") FString GetBossName() const;
	/** 0 before the 50% phase change (Malttugi: mask crack), 1 after; -1 without a boss. */
	UFUNCTION(BlueprintCallable, Category = "Flow") int32 GetBossPhase() const;
	/** Running jangdan beat counter of a beat-driven boss (beat-in-cycle = index % 4); -1 for the Nekormancer / before the first beat. */
	UFUNCTION(BlueprintCallable, Category = "Flow") int32 GetBeatIndex() const;
	/** Scene 2 boss defeated + exit show finished: the "THAT'S A WRAP ON DIRECTOR'S CUT" ending card is up. */
	UFUNCTION(BlueprintCallable, Category = "Flow") bool IsEndingShown() const { return bEndingShown; }
	/** Iris + slate (SCENE 2 / TAKE 1 / MALTTUGI) into Lvl_Madang from anywhere (testing; no unlock check). No-op if the map is missing or a transition runs. */
	UFUNCTION(BlueprintCallable, Category = "Flow") void ChooseScene2();
	/** Ending card prompt: OpenLevel(Lvl_Rehearsal) with its title screen. Ignored unless the ending is shown. */
	UFUNCTION(BlueprintCallable, Category = "Flow") void EndingReturnToTitle();
	/** 1 = Nekormancer arena (Lvl_Spike), 2 = Malttugi madang (Lvl_Madang). */
	UFUNCTION(BlueprintCallable, Category = "Flow") int32 GetSceneNumber() const { return SceneNum; }
	UFUNCTION(BlueprintCallable, Category = "Flow") bool IsScene2Cleared() const { return bScene2Cleared; }
	/** Scene Select offers Scene 2 once Scene 1 was cleared (and Lvl_Madang exists). */
	bool IsScene2Unlocked() const { return BestTake > 0 && bMadangExists; }
	int32 GetBestTake2() const { return BestTake2; }
	/** Death card choice: 0 = retry, 1 = Editing Room then retry. Ignored unless the card is showing. */
	UFUNCTION(BlueprintCallable, Category = "Flow") void ChooseCut(int32 Choice);

	EFCFlow GetFlow() const { return Flow; }
	int32 GetRehearsalStep() const { return RStep; }
	bool IsRehearsalStepDone(int32 I) const { return I >= 0 && I < 6 && RDone[I]; }
	bool IsCutChoiceReady() const { return bCutChoiceReady; }
	int32 GetBestTake() const { return BestTake; }
	bool IsRehearsalEverDone() const { return bRehearsalEverDone; }
	bool IsInputBlocked() const { return Flow == EFCFlow::Cut || Flow == EFCFlow::SceneSelect || bShowLock || Menu != EFCMenu::None || bMapTrans || bTransInBlock || bEndingShown; }

	// ---------------- Map awareness / cinematic map transition (test hooks) ----------------
	/** "None" / "Out" (iris closing) / "Slate" (clapperboard) / "In" (iris opening). Forwards to the HUD; "Out" if a transition is pending without a HUD. */
	UFUNCTION(BlueprintCallable, Category = "Flow") FString GetTransitionState() const;
	/** Short level name without the PIE prefix, e.g. "Lvl_Spike" or "Lvl_Rehearsal". */
	UFUNCTION(BlueprintCallable, Category = "Flow") FString GetCurrentMapName() const;
	/** Iris-out + slate, then OpenLevel(Lvl_Spike?FromRehearsal=1). Rehearsal map only; no-op if a transition is already running. */
	UFUNCTION(BlueprintCallable, Category = "Flow") void BeginStageTransition();

	// ---------------- Title / pause (test hooks) ----------------
	UFUNCTION(BlueprintCallable, Category = "Menu") bool IsOnTitle() const { return Menu == EFCMenu::Title || Menu == EFCMenu::TitleControls; }
	UFUNCTION(BlueprintCallable, Category = "Menu") void PressStart();
	UFUNCTION(BlueprintCallable, Category = "Menu") void TogglePause();
	UFUNCTION(BlueprintCallable, Category = "Menu") bool IsPaused() const { return bMenuPaused; }
	EFCMenu GetMenu() const { return Menu; }
	int32 GetMenuSel() const { return MenuSel; }
	void MenuHover(int32 I) { MenuSel = I; }
	void MenuActivate(int32 Index);
	void MenuBack();
	/** [StageShow] input lock during the boss entrance. */
	bool bShowLock = false;
	/** [StageShow] "Idle" / "Entrance" / "Fight" / "Exit" (forwards to AFCStageShow). */
	UFUNCTION(BlueprintCallable, Category = "Flow") FString GetShowState() const;
	// Notifications from gameplay actors.
	void OnTargetHit(AActor* Target, bool bSlam, float Dmg = 0.f, int32 Stage = 0);
	void OnParrySuccess(AActor* Dummy);
	void OnBossDefeated();
	AFCNekormancerProp* GetBoss() const { return Boss.Get(); }
	/** Boss damage: false if ignored (i-frames, dash, dying). Loses HP, 0.8 s invulnerability + blink, knockback, hurt sound. */
	bool TakeHit(int32 Damage, const FVector& KnockDir);
	UPROPERTY(EditAnywhere, Category = "Health") int32 MaxPlayerHP = 5;
	void AddCameraShake(float AmpCm, float Duration);
	/** Directional camera shove (XZ), decays over ~0.15 s real time. */
	void AddCameraKick(const FVector& Dir, float AmpCm);
	UFUNCTION(BlueprintCallable, Category = "Test") void SelectPreset(int32 Index);
	/** Rebuild the player weapon from editor art (mesh + physics) and reset the swing. */
	void ApplyWeaponArt(const TArray<FString>& Rows, const FString& Name);
	UFUNCTION(BlueprintCallable, Category = "Test") void OpenWeaponEditor();
	UFUNCTION(BlueprintCallable, Category = "Test") void CloseWeaponEditor();
	UFUNCTION(BlueprintCallable, Category = "Test") bool IsWeaponEditorOpen() const { return bEditorOpen; }
	UFUNCTION(BlueprintCallable, Category = "Test") float GetWeaponMass() const;
	UFUNCTION(BlueprintCallable, Category = "Test") float GetWeaponInertia() const;
	/** Editor hooks (auto-open the editor). V: 0 erase, 1 white, 2 gray, 3 black, 4 handle; X = column, Y = row. */
	UFUNCTION(BlueprintCallable, Category = "Test") void EditorSetCell(int32 X, int32 Y, int32 V);
	UFUNCTION(BlueprintCallable, Category = "Test") bool EditorApply();
	UFUNCTION(BlueprintCallable, Category = "Test") FString EditorGetStatsText();
	/** Neko core (boss drop). Persisted in the progress save. */
	UFUNCTION(BlueprintCallable, Category = "Test") void GrantNekoCore();
	UFUNCTION(BlueprintCallable, Category = "Test") bool HasNekoCore() const { return bHasNekoCore; }
	/** Grants the core, builds a longsword with a core block attached and equips it. */
	UFUNCTION(BlueprintCallable, Category = "Test") void EquipCoreTestWeapon();
	UFUNCTION(BlueprintCallable, Category = "Test") int32 GetFriendlyCatCount() const;
	bool WeaponHasCore() const;
	/** Training-dummy strike landed on the player (no damage): HIT text, red flash, small knockback. */
	void OnStruck(const FVector& KnockDir);

	// ---------------- [H3] weapon cores / special parts / progression (test hooks) ----------------
	/** Swing state + core / attack kind / combo / stance / parts, e.g. "Charge 40% | core Hammer | kind Tap | parry 0.155s". */
	UFUNCTION(BlueprintCallable, Category = "Test") FString GetSwingStateText() const;
	/** "None" / "Dagger" / "Sword" / "Hammer" / "Axe" / "Spear". False if unknown or locked (UnlockAll first). */
	UFUNCTION(BlueprintCallable, Category = "Test") bool SetCore(const FString& Name);
	UFUNCTION(BlueprintCallable, Category = "Test") FString GetCoreName() const;
	/** "Thread" / "Launcher" / "Lead" / "Feather" / "Echo" / "Booster": adds one cell next to the weapon (tip side). False if locked / at max count / no room. */
	UFUNCTION(BlueprintCallable, Category = "Test") bool AddPart(const FString& Name);
	UFUNCTION(BlueprintCallable, Category = "Test") void ClearParts();
	/** Unspent progression points. */
	UFUNCTION(BlueprintCallable, Category = "Test") int32 GetProgressPoints() const;
	/** "Weight" / "SwingSpeed" / "ChargeSpeed" / "Parry" / "Dots" / "HP". False if maxed / not enough points. */
	UFUNCTION(BlueprintCallable, Category = "Test") bool BuyUpgrade(const FString& Name);
	UFUNCTION(BlueprintCallable, Category = "Test") void RespecUpgrades();
	/** One line per challenge: "Key=DONE" or "Key=progress/threshold". */
	UFUNCTION(BlueprintCallable, Category = "Test") FString GetChallengeStates() const;
	/** Debug: unlock every core and part, +40 points. */
	UFUNCTION(BlueprintCallable, Category = "Test") void UnlockAll();
	/** Re-apply max HP upgrade and swing loadout (called by UFCProgression after a purchase / respec / core change). */
	void H3ApplyProgression();
	int32 H3BaseMaxHP = -1;

	UPROPERTY(VisibleAnywhere) TObjectPtr<UCameraComponent> Camera;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UFCSpriteComponent> Sprite;
	/** Set false if the source art faces left. */
	UPROPERTY(EditAnywhere, Category = "Sprite") bool bSpriteFacesRight = true;
	UPROPERTY(EditAnywhere, Category = "Camera") float CamDistMin = 1500.f;
	UPROPERTY(EditAnywhere, Category = "Camera") float CamDistMax = 4000.f;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UFCSwingComponent> Swing;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UFCFxComponent> Fx;
	/** Settings: halves debris / dust counts and disables impact frames. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings") bool bReducedEffects = false;
	UFUNCTION(BlueprintCallable, Category = "Test") int32 GetActiveDebrisCount() const;
	/** Hit debris burst (colour = struck column) + impact frame request. */
	void SpawnHitDebris(const FVector& Pt, const FVector& Tangent, int32 Stage, const FLinearColor& Main);
	void TriggerImpactFrame(const FVector& WorldPos);
	UPROPERTY() TObjectPtr<AFCDotWeapon> Weapon;

	UPROPERTY(EditAnywhere, Category = "Move") float DashSpeed = 2000.f;
	UPROPERTY(EditAnywhere, Category = "Move") float DashTime = 0.16f;
	UPROPERTY(EditAnywhere, Category = "Move") float IFrameTime = 0.08f;
	UPROPERTY(EditAnywhere, Category = "Move") float DashCooldown = 0.5f;
	UPROPERTY(EditAnywhere, Category = "Move") float WalkSpeed = 800.f;
	UPROPERTY(EditAnywhere, Category = "Move") float BaseGravityScale = 2.6f;
	UPROPERTY(EditAnywhere, Category = "Move") float JumpCutMul = 0.45f;
	UPROPERTY(EditAnywhere, Category = "Move") float CoyoteTime = 0.1f;
	UPROPERTY(EditAnywhere, Category = "Move") float JumpBufferTime = 0.12f;
	UPROPERTY(EditAnywhere, Category = "Camera") float CamLag = 10.f;
	UPROPERTY(EditAnywhere, Category = "Camera") float CamLookAhead = 150.f;

	bool bFacingRight = true;
	bool bInvulnerable = false;  // i-frames (dash)

private:
	void LeftDown() { bLeftHeld = true; }
	void LeftUp() { bLeftHeld = false; }
	void RightDown() { bRightHeld = true; }
	void RightUp() { bRightHeld = false; }
	void JumpPressed() { if (IsInputBlocked()) return; bJumpHeld = true; JumpBufferLeft = JumpBufferTime; }
	void JumpReleased() { bJumpHeld = false; }
	void ToggleDebug();
	void Squash(float X, float Y) { SquashX = X; SquashY = Y; }
	void Dash();
	void SwingL();
	void SwingLUp();
	void SwingR();
	void SwingRUp();
	void ZoomIn() { CamDistTarget = FMath::Clamp(CamDistTarget * 0.9f, CamDistMin, CamDistMax); }
	void ZoomOut() { CamDistTarget = FMath::Clamp(CamDistTarget / 0.9f, CamDistMin, CamDistMax); }
	void UpdateSprite();
	bool bAttackAnimPlaying = false;
	void P1() { if (Flow == EFCFlow::SceneSelect) ChooseSceneSelect(1); else SelectPreset(0); }
	void P2() { if (Flow == EFCFlow::SceneSelect) ChooseSceneSelect(2); else SelectPreset(1); }
	void P3() { SelectPreset(2); }
	void P4() { SelectPreset(3); }

	bool bLeftHeld = false, bRightHeld = false, bJumpHeld = false, bJumpCut = false, bJumpedSinceGround = false;
	float JumpBufferLeft = 0.f, CoyoteLeft = 0.f, DashLeft = 0.f, DashDir = 1.f, SquashX = 1.f, SquashY = 1.f;
	float FallSpeedMin = 0.f;
	float DustTimer = 0.f;
	double LastImpactFrameTime = -100.0;
	FVector CamPos = FVector::ZeroVector;
	bool bCamInit = false;
	float LastDashTime = -100.f;
	int32 PresetIdx = 0;
	FVector CamBase = FVector(0.f, 2400.f, 190.f);
	float CamDist = 4000.f, CamDistTarget = 4000.f;
	float LampZ = 1700.f;  // lighting batten height, recomputed from framing so lamps stay off-screen  // default framing = the old max zoom-out (user)
	FVector4 SpotP = FVector4(0.5, 0.5, 0.16, 1), SpotB = FVector4(0.5, 0.5, 0.32, 0.35);
	float SpotDark = 0.f;
	FVector4 SrcP = FVector4(0.5, -0.5, 0, 0), SrcB = FVector4(0.5, -0.5, 0, 0);
	int32 LampIdx = -1, PendingLamp = -1;
	float LampFade = 0.f;
	bool bBossSrcSet = false, bBossSrcAwake = false;
	FVector BossSrcW = FVector::ZeroVector;
	void UpdateStageSpots(float Dt, const FVector& BossC, bool bBossAwake);
	UPROPERTY() TObjectPtr<UTexture2D> TexIdle;
	UPROPERTY() TObjectPtr<UTexture2D> TexRun;
	UPROPERTY() TObjectPtr<UTexture2D> TexJump;
	UPROPERTY() TObjectPtr<UTexture2D> TexAttack;
	FVector CamKick = FVector::ZeroVector;
	float LeanDeg = 0.f;
	float HurtLeft = 0.f;
	int32 PlayerHP = 5, TakeNumber = 1;
	float InvulLeft = 0.f, CamBossBlend = 0.f;
	bool bDying = false;
	FVector StartLoc = FVector::ZeroVector;
	TWeakObjectPtr<class AFCNekormancerProp> Boss;
	FTSTicker::FDelegateHandle CutHandle;
	void StartCut();
	void ToggleWeaponEditor() { if (Menu != EFCMenu::None || bMapTrans) return; if (bEditorOpen) CloseWeaponEditor(); else OpenWeaponEditor(); }
	bool bEditorOpen = false;
	UPROPERTY() TObjectPtr<UFCWeaponEditorWidget> EditorWidget;
	void RestartTake();
	void DrawHUD();
	void EnsureHUD();
	void ToggleDebugText();
	UPROPERTY() TObjectPtr<UFCHUDWidget> HUD;
	float ShakeAmp = 0.f, ShakeDur = 0.1f, ShakeLeft = 0.f;

	// Flow
	EFCFlow Flow = EFCFlow::Rehearsal;
	int32 RStep = 0, BestTake = 0;
	bool RDone[6] = { false, false, false, false, false, false };
	bool bCutChoiceReady = false, bRetryAfterEditor = false, bArenaLocked = false, bRehearsalEverDone = false, bFlowXValid = false;
	float MoveAccum = 0.f, LastFlowX = 0.f, WrapT = 0.f;
	TWeakObjectPtr<AFCParryDummy> ParryDummyB;
	static constexpr float ArenaSpawnX = 260.f, ArenaGateX = 200.f, ArenaLockX = 150.f;
	void FindBoss();
	void TickFlow(float RealDt);
	void CompleteStep(int32 I);
	void StartScene1();
	// Map transition
	void BeginMapTransition(const FString& MapPath, const FString& Options, const FString& SceneLine, const FString& TakeLine);
	void TickMapTransition();
	bool bMapTrans = false, bTransInBlock = false, bDirectArenaPending = false, bProgressLoaded = false;
	double MapTransStart = 0.0, TransInBlockEnd = 0.0;
	FString MapTransPath, MapTransOpts;
	void EnterScene1();
	void ResetToRehearsal();
	bool bHasNekoCore = false;
	float CoreCatCooldownEnd = -100.f;
	void SpawnCoreCat(AActor* Target, float Dmg, int32 Stage);
	void CollectNekoCorePickups();
	void LoadProgress();
	void SaveProgress();
	void KeyR() { if (Flow == EFCFlow::Cut) ChooseCut(0); }
	void KeyE() { if (Flow == EFCFlow::Cut) ChooseCut(1); }
	void Key0() { if (Flow == EFCFlow::SceneSelect) ChooseSceneSelect(0); }
	void KeyEnter() { if (Menu != EFCMenu::None) { MenuActivate(MenuSel); return; } if (bEndingShown) { EndingReturnToTitle(); return; } if (Flow == EFCFlow::Rehearsal && !bEditorOpen) CompleteStep(4); }
	// Scene 2
	int32 SceneNum = 1, BestTake2 = 0;
	bool bScene2Cleared = false, bEndingShown = false, bMadangExists = false;
	void KeyEscape();
	void KeyUp() { MenuMove(-1); }
	void KeyDown() { MenuMove(1); }
	void MenuMove(int32 D);
	void SetMenu(EFCMenu M);
	void EnsureMenu();
	void SetRehearsalPropsActive(bool bOn);
	EFCMenu Menu = EFCMenu::Title;
	int32 MenuSel = 0;
	bool bMenuPaused = false;
	UPROPERTY() TObjectPtr<UFCMenuWidget> MenuW;
	void KeyBackspace();
};
