#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FCHittable.h"
#include "FCDummyTarget.generated.h"

class UStaticMeshComponent;
class UTextRenderComponent;

/** Human-sized cylinder: accumulates damage, punches/squashes and gets knocked back on hit. */
UCLASS()
class AFCDummyTarget : public AActor, public IFCHittable
{
	GENERATED_BODY()
public:
	AFCDummyTarget();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	/** Stage: 0 small / 1 medium / 2 large. Dir = world impact direction. */
	virtual void ReceiveFCHit(float Damage, int32 Stage, const FVector& Dir) override;
	virtual void ReceiveFCKnockback(const FVector& Impulse) override;

	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Body;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UTextRenderComponent> Label;
	UPROPERTY(EditAnywhere, Category = "Reaction") float KnockSpeed = 120.f;   // cm/s per stage step
	UPROPERTY(EditAnywhere, Category = "Reaction") float PunchStrength = 6.f;  // scale-spring velocity per stage step

	float TotalDamage = 0.f;

protected:
	float Punch = 0.f, PunchVel = 0.f;
	FVector Off = FVector::ZeroVector, OffVel = FVector::ZeroVector;
	FVector BaseScale = FVector(0.6f, 0.6f, 1.8f);
	/** Body material + hit flash (real-time, 0.06-0.1 s by stage). */
	UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> BodyMID;
	FLinearColor BodyCol = FLinearColor(0.7f, 0.7f, 0.7f);
	double FlashEnd = 0.0; float FlashLen = 0.08f; bool bFlashOn = false;
	void SetBodyColor(const FLinearColor& C);
};
