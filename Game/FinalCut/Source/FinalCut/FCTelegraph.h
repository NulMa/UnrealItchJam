#pragma once
#include "CoreMinimal.h"

class UObject;
class UWorld;
class APlayerController;
class AFCPencilCharacter;
namespace FCUI { struct FPainter; }

/**
 * [H6] Boss danger-zone telegraphs (shared by every boss attack).
 *
 * One FFCZone is BOTH the drawn indicator and the hit test: the boss registers the zone at wind-up start,
 * it fills 0 -> 1 over WindUp seconds (game time, so hit-stop freezes it), and the strike tests the player
 * against the very same struct with FFCTelegraph::Overlaps(). Fill reaching 100% == the hit becomes live.
 *
 * Drawing: HUD overlay (FCUIPaint boxes / lines, flat colours, no art) projected from the gameplay XZ plane,
 * because the game is side-view: a floor decal would be seen edge-on. Red = dodge only, gold = parryable.
 * (DrawDebugLine telegraphs were removed: debug draws are compiled out of Shipping builds.)
 */
enum class EFCZoneShape : uint8
{
	Rect,  // axis-aligned XZ box [Min, Max]
	Beam,  // segment A -> B (XZ), HalfWidth around it (projectile paths, diagonal dashes)
};

struct FFCZone
{
	EFCZoneShape Shape = EFCZoneShape::Rect;
	FVector2D Min = FVector2D::ZeroVector, Max = FVector2D::ZeroVector;  // Rect: world X / Z
	FVector A = FVector::ZeroVector, B = FVector::ZeroVector;             // Beam: world points (Y ignored)
	float HalfWidth = 90.f;                                               // Beam half width (cm)
	float WindUp = 1.f;   // seconds to fill
	float Hold = 0.2f;    // seconds the zone stays "live" (solid flash) after the fill
	/** Rect fill direction: 0 = grows from the centre, 1 = sweeps toward +X, -1 = toward -X, 2 = converges from both X ends, 3 = rises from the floor (Min.Y). Beams always fill A -> B. */
	int32 FillMode = 0;
	bool bParryable = false;  // gold instead of red
	float PaintY = 0.f;       // world Y of the gameplay plane used for projection (the player's Y)

	static FFCZone MakeRect(float X0, float X1, float Z0, float Z1, float InWindUp, float InHold, float InY, int32 InFill = 0, bool bInParry = false)
	{
		FFCZone Z; Z.Shape = EFCZoneShape::Rect;
		Z.Min = FVector2D(FMath::Min(X0, X1), FMath::Min(Z0, Z1)); Z.Max = FVector2D(FMath::Max(X0, X1), FMath::Max(Z0, Z1));
		Z.WindUp = InWindUp; Z.Hold = InHold; Z.PaintY = InY; Z.FillMode = InFill; Z.bParryable = bInParry;
		return Z;
	}
	static FFCZone MakeBeam(const FVector& InA, const FVector& InB, float InHalfW, float InWindUp, float InHold, float InY, bool bInParry = false)
	{
		FFCZone Z; Z.Shape = EFCZoneShape::Beam; Z.A = InA; Z.B = InB; Z.HalfWidth = InHalfW;
		Z.WindUp = InWindUp; Z.Hold = InHold; Z.PaintY = InY; Z.bParryable = bInParry;
		return Z;
	}
};

struct FFCTelegraph
{
	/** Registers a zone (fill starts now). Returns an id > 0 (0 on failure). Zones expire on their own after WindUp + Hold. */
	static int32 Add(const UObject* WorldContext, const FFCZone& Zone);
	/** Replace the geometry (keeps the start time / fill). Unknown ids are ignored. */
	static void Update(int32 Id, const FFCZone& Zone);
	/** Restart the fill clock (e.g. the zone was placed early and re-armed). */
	static void Restart(int32 Id);
	static void Remove(int32 Id);
	static void ClearWorld(const UWorld* World);
	/** 0..1 fill of a live zone, -1 if gone. */
	static float Fill01(int32 Id);
	static const FFCZone* Find(int32 Id);
	static int32 NumZones(const UWorld* World);

	/** Player body (capsule as an XZ box) vs zone: the single source of truth for every boss strike. */
	static bool Overlaps(const FFCZone& Zone, const AFCPencilCharacter* P);
	/** Player body vs a swept circle (projectile step A -> B, radius R). Same body model as Overlaps. */
	static bool PlayerTouchesSegment(const AFCPencilCharacter* P, const FVector& A, const FVector& B, float R);
	/** Player body half extents (X = capsule radius, Y = half height). */
	static FVector2D PlayerHalfExtent(const AFCPencilCharacter* P);

	/** HUD hook: paints every live zone of the PC's world + the boss stagger meter. Sz = widget size, VP = viewport px. */
	static void Paint(FCUI::FPainter& Painter, const FVector2f& Sz, const FVector2D& VP, APlayerController* PC);
};
