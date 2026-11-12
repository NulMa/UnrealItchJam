#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FCHittable.h"
#include "FCCat.generated.h"

class UFCSpriteComponent;
class USphereComponent;
class AFCNekormancerProp;
class UTexture2D;

/** Boss dash cat: telegraphs a red line through the player, dashes along it, can be parried back into the boss or swatted. */
UCLASS()
class AFCCat : public AActor, public IFCHittable
{
	GENERATED_BODY()
public:
	AFCCat();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void ReceiveFCHit(float Damage, int32 Stage, const FVector& Dir) override;

	/** Spawn point (cat start), bait point (end of line), telegraph duration. */
	void Init(AFCNekormancerProp* InBoss, const FVector& InSpawn, const FVector& InBait, float InTelegraphTime);

	UFUNCTION(BlueprintCallable, Category = "Test") bool IsReflected() const { return bReflected; }
	/** Friendly cat (Neko core): dashes from SpawnPt through TargetPt, damaging enemies for Damage, ignoring the player. */
	void InitFriendly(const FVector& InSpawn, const FVector& InTarget, float InDamage, int32 InStage);
	bool IsFriendly() const { return bFriendly; }

	UPROPERTY(VisibleAnywhere) TObjectPtr<UFCSpriteComponent> Sprite;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USphereComponent> HitSphere;
	UPROPERTY(EditAnywhere, Category = "Cat") float DashSpeed = 2200.f;
	UPROPERTY(EditAnywhere, Category = "Cat") float ReflectSpeed = 2600.f;
	UPROPERTY(EditAnywhere, Category = "Cat") float PlayerHitRadius = 60.f;
	UPROPERTY(EditAnywhere, Category = "Cat") bool bArtFacesRight = true;

private:
	enum class EState : uint8 { Telegraph, Dash, Reflected };
	EState State = EState::Telegraph;
	bool bReflected = false, bHitPlayer = false, bFriendly = false, bSwatted = false;
	float FriendlyDmg = 0.f; int32 FriendlyStage = 1;
	TSet<TWeakObjectPtr<AActor>> FriendlyHit;
	float StateT = 0.f, Age = 0.f, TelegraphTime = 0.7f;
	FVector SpawnPt = FVector::ZeroVector, BaitPt = FVector::ZeroVector, Dir = FVector(1, 0, 0), Vel = FVector::ZeroVector;
	TWeakObjectPtr<AFCNekormancerProp> Boss;
	UPROPERTY() TObjectPtr<UTexture2D> TexA;
	UPROPERTY() TObjectPtr<UTexture2D> TexB;
	void FaceDir(const FVector& D);
	/** Boss kit with a non-cat projectile (talchum mask shard): whole-frame sprite, spins in flight. */
	void ApplyKitSkin(const AFCNekormancerProp* InBoss);
	bool bSpin = false;
	float SpinDeg = 0.f;
};
