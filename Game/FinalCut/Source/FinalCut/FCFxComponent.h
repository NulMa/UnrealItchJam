#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "FCFxComponent.generated.h"

class UStaticMeshComponent;
class UMaterialInstanceDynamic;

/** Pooled juice: dot-cube hit debris and footstep ink dust. Fixed pools, extra requests are dropped. */
UCLASS()
class UFCFxComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UFCFxComponent();
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	static constexpr int32 DebrisPool = 64;
	static constexpr int32 DustPool = 16;

	/** Burst from Pt along the swing tangent (XZ) + upward. Stage 0/1/2 -> 4/8/16 bits (halved if bReduced). */
	void SpawnDebris(const FVector& Pt, const FVector& Tangent, int32 Stage, const FLinearColor& Main, bool bReduced);
	/** Tiny ink puffs at the feet; MoveDir = running direction (-1/0/1). */
	void SpawnDust(const FVector& Feet, float MoveDir, int32 Count);
	int32 GetActiveDebrisCount() const;

private:
	struct FBit
	{
		bool bActive = false, bDust = false, bLarge = false, bBounced = false, bGrounded = false;
		FVector P = FVector::ZeroVector, V = FVector::ZeroVector, Axis = FVector::UpVector;
		FQuat Q = FQuat::Identity;
		float Spin = 0.f, Age = 0.f, Life = 1.f, Size = 0.07f, FloorZ = 0.f, Rest = 0.f;
	};
	TArray<FBit> Bits;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Comps;
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Mids;
	int32 Acquire(bool bDust);
	void Release(int32 i);
	void Apply(int32 i, float Scale);
};
