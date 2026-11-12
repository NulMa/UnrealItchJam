#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FCHittable.h"
#include "FCNekormancerProp.generated.h"

class UFCSpriteComponent;
class UBoxComponent;
class UStaticMeshComponent;

/** Look/scale check for the boss: body, two hands with baits on lines. No AI. Takes hits like the dummy. */
UCLASS()
class AFCNekormancerProp : public AActor, public IFCHittable
{
	GENERATED_BODY()
public:
	AFCNekormancerProp();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void ReceiveFCHit(float Damage, int32 Stage, const FVector& Dir) override;

	UPROPERTY(VisibleAnywhere) TObjectPtr<UBoxComponent> HitBox;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UFCSpriteComponent> Body;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UFCSpriteComponent> HandA;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UFCSpriteComponent> HandB;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UFCSpriteComponent> BaitA;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UFCSpriteComponent> BaitB;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> LineA;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> LineB;

	UPROPERTY(EditAnywhere, Category = "Reaction") float PunchStrength = 1.5f;
	UPROPERTY(EditAnywhere, Category = "Look") float BobAmp = 40.f;
	UPROPERTY(EditAnywhere, Category = "Look") float BobSpeed = 2.f;
	UPROPERTY(EditAnywhere, Category = "Look") float HandSpread = 800.f;
	UPROPERTY(EditAnywhere, Category = "Look") float LineLength = 500.f;

	float TotalDamage = 0.f;

private:
	float Punch = 0.f, PunchVel = 0.f, FlashV = 0.f, Time = 0.f, HandHeight = 700.f;
};
