#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "FCPencilCharacter.generated.h"

class UCameraComponent;
class UStaticMeshComponent;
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
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> BodyMesh;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> TipMesh;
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
	void P1() { SelectPreset(0); }
	void P2() { SelectPreset(1); }
	void P3() { SelectPreset(2); }
	void P4() { SelectPreset(3); }

	bool bLeftHeld = false, bRightHeld = false;
	float LastDashTime = -100.f;
	int32 PresetIdx = 0;
	FVector CamBase = FVector(0.f, -1400.f, 150.f);
	float ShakeAmp = 0.f, ShakeDur = 0.1f, ShakeLeft = 0.f;
};
