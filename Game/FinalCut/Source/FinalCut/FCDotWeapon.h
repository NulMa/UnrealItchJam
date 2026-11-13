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
	int32 Val = 1;                          // heaviest cell value in the column (1 white, 2 gray, 3 black, 4 core, 5.. parts)
	float DmgMul = 1.f;                     // [H3] thread: share of mass held only by thread deals -20%
};

/** Mass properties computed from a grid, without spawning. */
struct FFCWeaponProps
{
	bool bValid = false;
	float Mass = 0.f, Inertia = 0.f, Reach = 0.f, Cp = 1.f, Sp = 0.f;
	FVector2D COM = FVector2D::ZeroVector;
	FIntPoint Handle = FIntPoint(-1, -1);  // (row, col)
	TArray<FFCColumn> Columns;
	TArray<int32> ColKeys;  // column key per Columns entry
	TArray<int32> CellCol;  // row*MaxGrid+col -> column key (INT32_MIN = empty)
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
	/** Same physics as BuildFromArt, no spawn. Returns false if the grid is empty. */
	static bool ComputeProps(const TArray<FString>& Rows, FFCWeaponProps& Out);
	static TArray<FString> PresetArt(int32 Index, FString& Name);
	static const float CellMassTable[11];  // 0..4 = empty,white,gray,black,core; [H3] 5..10 = parts thread,launcher,lead,feather,echo,booster (kg)
	/** [H3] Art character -> cell value (0 empty) and back. Parts: t thread, l launcher, p lead, f feather, e echo, r booster. */
	static int32 ValOfChar(TCHAR C);
	static TCHAR CharOfVal(int32 V);
	static constexpr int32 ThreadVal = 5;
	/** [H3] Flood fill from Start over non-empty cells (4-neighbourhood). bThread: a thread cell also links any cell within 3 (Chebyshev), both ways. */
	static void FloodConnect(int32 NumRows, int32 NumCols, TFunctionRef<int32(int32, int32)> Val, const FIntPoint& Start, TArray<uint8>& OutReach, bool bThread);
	TArray<FString> Art;
	/** Cell colour by value (0..10); used by the mesh and by hit debris. */
	static FLinearColor CellColorOf(int32 V);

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
