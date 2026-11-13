#pragma once
#include "CoreMinimal.h"
#include "FCDotWeapon.h"
#include "FCLauncherShot.generated.h"

class UFCSwingComponent;

/**
 * [H3] Launcher part projectile: a 2x2 block of the weapon's own launcher cells (same cube mesh + M_WeaponVC as the
 * dot weapon, no new art) flying straight at a target in the XZ play plane. Hits the first IFCHittable it sweeps through.
 */
UCLASS()
class AFCLauncherShot : public AFCDotWeapon
{
	GENERATED_BODY()
public:
	AFCLauncherShot();
	virtual void Tick(float DeltaTime) override;
	void Launch(UFCSwingComponent* InOwnerSwing, const FVector& Dir, float InDamage, float Speed = 1500.f);

private:
	TWeakObjectPtr<UFCSwingComponent> OwnerSwing;
	FVector Vel = FVector::ZeroVector;
	float Damage = 5.f, Life = 2.5f, Spin = 0.f;
};
