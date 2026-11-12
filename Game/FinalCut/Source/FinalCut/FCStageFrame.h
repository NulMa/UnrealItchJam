#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FCStageFrame.generated.h"

class UCameraComponent;
class UStaticMeshComponent;

/** Proscenium curtain frame (valance + two legs) parented to the player camera so it frames the screen. */
UCLASS()
class AFCStageFrame : public AActor
{
	GENERATED_BODY()
public:
	AFCStageFrame();
	virtual void Tick(float DeltaTime) override;
	/** Attach to the camera and build the layout. */
	void Init(UCameraComponent* InCamera);

	UPROPERTY(EditAnywhere, Category = "Stage") float DistanceCm = 450.f;
	UPROPERTY(EditAnywhere, Category = "Stage") float ValanceFrac = 0.16f;
	UPROPERTY(EditAnywhere, Category = "Stage") float LegFrac = 0.10f;
	UPROPERTY(EditAnywhere, Category = "Stage") float SwayCm = 0.f;  // off: any motion of the frame reads as "objects wobbling"

private:
	void Rebuild();
	UStaticMeshComponent* MakePiece(const FVector& CamLocalCenter, const FVector2D& SizeXZ);

	UPROPERTY() TObjectPtr<UCameraComponent> Cam;
	float BaseZ = 0.f;
	UPROPERTY(EditAnywhere, Category = "Stage") float VerticalParallax = 0.35f;  // 0 = glued to screen, 1 = fixed in world
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Pieces;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Legs;
	TArray<FVector> LegBase;
	float LastFov = 0.f, LastAspect = 0.f, Time = 0.f;
};
