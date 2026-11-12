#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "FCPencilCharacter.generated.h"

class UCameraComponent;
class UFCSpriteComponent;
class UTexture2D;
class UFCSwingComponent;
class AFCDotWeapon;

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

	void AddCameraShake(float AmpCm, float Duration);
	void SelectPreset(int32 Index);

	UPROPERTY(VisibleAnywhere) TObjectPtr<UCameraComponent> Camera;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UFCSpriteComponent> Sprite;
	/** Set false if the source art faces left. */
	UPROPERTY(EditAnywhere, Category = "Sprite") bool bSpriteFacesRight = true;
	UPROPERTY(EditAnywhere, Category = "Camera") float CamDistMin = 800.f;
	UPROPERTY(EditAnywhere, Category = "Camera") float CamDistMax = 6000.f;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UFCSwingComponent> Swing;
	UPROPERTY() TObjectPtr<AFCDotWeapon> Weapon;

	UPROPERTY(EditAnywhere, Category = "Move") float DashSpeed = 900.f;
	UPROPERTY(EditAnywhere, Category = "Move") float DashCooldown = 0.6f;

	bool bFacingRight = true;

private:
	void LeftDown() { bLeftHeld = true; }
	void LeftUp() { bLeftHeld = false; }
	void RightDown() { bRightHeld = true; }
	void RightUp() { bRightHeld = false; }
	void JumpPressed() { Jump(); }
	void JumpReleased() { StopJumping(); }
	void Dash();
	void SwingL();
	void SwingR();
	void ZoomIn() { CamDistTarget = FMath::Clamp(CamDistTarget * 0.9f, CamDistMin, CamDistMax); }
	void ZoomOut() { CamDistTarget = FMath::Clamp(CamDistTarget / 0.9f, CamDistMin, CamDistMax); }
	void UpdateSprite();
	void P1() { SelectPreset(0); }
	void P2() { SelectPreset(1); }
	void P3() { SelectPreset(2); }
	void P4() { SelectPreset(3); }

	bool bLeftHeld = false, bRightHeld = false;
	float LastDashTime = -100.f;
	int32 PresetIdx = 0;
	FVector CamBase = FVector(0.f, -1600.f, 150.f);
	float CamDist = 2600.f, CamDistTarget = 2600.f;
	UPROPERTY() TObjectPtr<UTexture2D> TexIdle;
	UPROPERTY() TObjectPtr<UTexture2D> TexRun;
	UPROPERTY() TObjectPtr<UTexture2D> TexJump;
	float ShakeAmp = 0.f, ShakeDur = 0.1f, ShakeLeft = 0.f;
};
