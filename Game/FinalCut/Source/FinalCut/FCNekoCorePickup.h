#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FCNekoCorePickup.generated.h"

class UStaticMeshComponent;

/** Dropped by the defeated Nekormancer: a spinning 2x5 dot block in the accent colour. Walk over it to collect. */
UCLASS()
class AFCNekoCorePickup : public AActor
{
	GENERATED_BODY()
public:
	AFCNekoCorePickup();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	void Collect();
	UPROPERTY(EditAnywhere, Category = "Core") float PickupRadius = 160.f;
private:
	UPROPERTY() TObjectPtr<USceneComponent> Pivot;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Dots;
	float Age = 0.f;
	FVector Base = FVector::ZeroVector;
	bool bCollected = false;
};
