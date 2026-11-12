#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Containers/Ticker.h"
#include "FCPencilCharacter.generated.h"

class UCameraComponent;
class UFCSpriteComponent;
class UTexture2D;
class UFCSwingComponent;
class AFCDotWeapon;
class UFCWeaponEditorWidget;
class UFCHUDWidget;
class AFCNekormancerProp;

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

	UFUNCTION(BlueprintCallable, Category = "Test") void TestParryPress();
	UFUNCTION(BlueprintCallable, Category = "Test") void TestSwingPress();
	UFUNCTION(BlueprintCallable, Category = "Test") void TestSwingRelease();
	UFUNCTION(BlueprintCallable, Category = "Test") int32 GetPlayerHP() const { return PlayerHP; }
	UFUNCTION(BlueprintCallable, Category = "Test") int32 GetTakeNumber() const { return TakeNumber; }
	AFCNekormancerProp* GetBoss() const { return Boss.Get(); }
	/** Boss damage: false if ignored (i-frames, dash, dying). Loses HP, 0.8 s invulnerability + blink, knockback, hurt sound. */
	bool TakeHit(int32 Damage, const FVector& KnockDir);
	UPROPERTY(EditAnywhere, Category = "Health") int32 MaxPlayerHP = 5;
	void AddCameraShake(float AmpCm, float Duration);
	/** Directional camera shove (XZ), decays over ~0.15 s real time. */
	void AddCameraKick(const FVector& Dir, float AmpCm);
	void SelectPreset(int32 Index);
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
	/** Training-dummy strike landed on the player (no damage): HIT text, red flash, small knockback. */
	void OnStruck(const FVector& KnockDir);

	UPROPERTY(VisibleAnywhere) TObjectPtr<UCameraComponent> Camera;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UFCSpriteComponent> Sprite;
	/** Set false if the source art faces left. */
	UPROPERTY(EditAnywhere, Category = "Sprite") bool bSpriteFacesRight = true;
	UPROPERTY(EditAnywhere, Category = "Camera") float CamDistMin = 800.f;
	UPROPERTY(EditAnywhere, Category = "Camera") float CamDistMax = 6000.f;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UFCSwingComponent> Swing;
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
	void JumpPressed() { bJumpHeld = true; JumpBufferLeft = JumpBufferTime; }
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
	void P1() { SelectPreset(0); }
	void P2() { SelectPreset(1); }
	void P3() { SelectPreset(2); }
	void P4() { SelectPreset(3); }

	bool bLeftHeld = false, bRightHeld = false, bJumpHeld = false, bJumpCut = false, bJumpedSinceGround = false;
	float JumpBufferLeft = 0.f, CoyoteLeft = 0.f, DashLeft = 0.f, DashDir = 1.f, SquashX = 1.f, SquashY = 1.f;
	float FallSpeedMin = 0.f;
	FVector CamPos = FVector::ZeroVector;
	bool bCamInit = false;
	float LastDashTime = -100.f;
	int32 PresetIdx = 0;
	FVector CamBase = FVector(0.f, 2200.f, 190.f);
	float CamDist = 2200.f, CamDistTarget = 2200.f;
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
	void ToggleWeaponEditor() { if (bEditorOpen) CloseWeaponEditor(); else OpenWeaponEditor(); }
	bool bEditorOpen = false;
	UPROPERTY() TObjectPtr<UFCWeaponEditorWidget> EditorWidget;
	void RestartTake();
	void DrawHUD();
	void EnsureHUD();
	void ToggleDebugText();
	UPROPERTY() TObjectPtr<UFCHUDWidget> HUD;
	float ShakeAmp = 0.f, ShakeDur = 0.1f, ShakeLeft = 0.f;
};
