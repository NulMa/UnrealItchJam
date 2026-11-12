#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FCDotWeapon.generated.h"

class UProceduralMeshComponent;
class UMaterialInstanceDynamic;

/** One length-wise column of weapon cells (grouped by local X in cell units). */
struct FFCColumn
{
	float Mass = 0.f;                       // kg
	FVector2D Pos = FVector2D::ZeroVector;  // mass-weighted centre, local (X,Z) in cm, relative to handle
	float DistM = 0.f;                      // distance from handle in meters
};

/** Pixel-art weapon: grid -> procedural mesh + mass properties. Local +X = handle -> tip. */
UCLASS()
class AFCDotWeapon : public AActor
{
	GENERATED_BODY()
public:
	AFCDotWeapon();

	static constexpr int32 PresetCount = 4;
	static constexpr int32 MaxGrid = 24;
	static constexpr float CellCm = 9.f;   // cell edge
	static constexpr float ThickCm = 6.f;  // extrusion along local Y

	/** Rows of ". w g b H" characters (H = handle, gray mass). */
	void BuildFromArt(const TArray<FString>& Rows, const FString& Name);
	void BuildPreset(int32 Index);

	/** Handle at HandleWorld, weapon angle ThetaDeg (0 = horizontal forward, +90 = up). */
	void SetPose(const FVector& HandleWorld, float ThetaDeg, bool bFacingRight);
	FVector ColumnWorld(int32 i) const { return GetActorTransform().TransformPosition(FVector(Columns[i].Pos.X, 0.f, Columns[i].Pos.Y)); }

	UPROPERTY(VisibleAnywhere) TObjectPtr<UProceduralMeshComponent> Mesh;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UProceduralMeshComponent> Trail;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MID;

	void SetFlash(float F);
	/** Smear stretch along the weapon's long axis. */
	void SetStretch(float S) { SetActorScale3D(FVector(S, 1.f, 1.f)); }
	/** Ribbon from world-space (inner, tip) sample pairs, oldest first; alpha fades to 0 at the oldest. Empty clears. */
	void UpdateTrail(const TArray<FVector>& Inner, const TArray<FVector>& Tip);

	FString PresetName;
	float Mass = 0.f;      // kg
	float Inertia = 1.f;   // kg m^2 about handle (Y axis)
	float Reach = 0.f;     // m, handle -> tip
	FVector2D COM = FVector2D::ZeroVector;  // m, local (X,Z), relative to handle
	TArray<FFCColumn> Columns;
};
