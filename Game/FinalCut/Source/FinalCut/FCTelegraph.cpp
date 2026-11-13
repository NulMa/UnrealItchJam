// [H6] Boss danger-zone telegraphs: registry, hit tests, HUD painting. See FCTelegraph.h.
#include "FCTelegraph.h"
#include "FCUIPaint.h"
#include "FCUIStyle.h"
#include "FCPencilCharacter.h"
#include "FCNekormancerProp.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

namespace FCTelegraphImpl
{
struct FEntry
{
	int32 Id = 0;
	TWeakObjectPtr<UWorld> World;
	FFCZone Zone;
	float Start = 0.f;  // world game time
};
TArray<FEntry> GZones;
int32 GNextId = 1;

float Now(const UWorld* W) { return W ? W->GetTimeSeconds() : 0.f; }
FEntry* FindEntry(int32 Id) { for (FEntry& E : GZones) if (E.Id == Id) return &E; return nullptr; }
const FLinearColor ColDanger(0.95f, 0.10f, 0.05f, 1.f);
const FLinearColor ColParry(1.f, 0.74f, 0.10f, 1.f);
}


int32 FFCTelegraph::Add(const UObject* WorldContext, const FFCZone& Zone)
{
	using namespace FCTelegraphImpl;
	UWorld* W = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!W) return 0;
	FEntry E; E.Id = GNextId++; E.World = W; E.Zone = Zone; E.Start = Now(W);
	E.Zone.WindUp = FMath::Max(0.01f, Zone.WindUp);
	E.Zone.Hold = FMath::Max(0.f, Zone.Hold);
	GZones.Add(E);
	return E.Id;
}

void FFCTelegraph::Update(int32 Id, const FFCZone& Zone)
{
	using namespace FCTelegraphImpl;
	if (FEntry* E = FindEntry(Id)) { const float WU = E->Zone.WindUp, H = E->Zone.Hold; E->Zone = Zone; E->Zone.WindUp = WU; E->Zone.Hold = H; }
}

void FFCTelegraph::Restart(int32 Id) { if (FCTelegraphImpl::FEntry* E = FCTelegraphImpl::FindEntry(Id)) E->Start = FCTelegraphImpl::Now(E->World.Get()); }

void FFCTelegraph::Remove(int32 Id)
{
	using namespace FCTelegraphImpl;
	if (Id <= 0) return;
	GZones.RemoveAll([Id](const FEntry& E) { return E.Id == Id; });
}

void FFCTelegraph::ClearWorld(const UWorld* World)
{
	using namespace FCTelegraphImpl;
	GZones.RemoveAll([World](const FEntry& E) { return !E.World.IsValid() || E.World.Get() == World; });
}

float FFCTelegraph::Fill01(int32 Id)
{
	using namespace FCTelegraphImpl;
	const FEntry* E = FindEntry(Id);
	if (!E || !E->World.IsValid()) return -1.f;
	return FMath::Clamp((Now(E->World.Get()) - E->Start) / E->Zone.WindUp, 0.f, 1.f);
}

const FFCZone* FFCTelegraph::Find(int32 Id) { const FCTelegraphImpl::FEntry* E = FCTelegraphImpl::FindEntry(Id); return E ? &E->Zone : nullptr; }

int32 FFCTelegraph::NumZones(const UWorld* World)
{
	using namespace FCTelegraphImpl;
	int32 N = 0;
	for (const FEntry& E : GZones) if (E.World.Get() == World) ++N;
	return N;
}

FVector2D FFCTelegraph::PlayerHalfExtent(const AFCPencilCharacter* P)
{
	using namespace FCTelegraphImpl;
	const UCapsuleComponent* C = P ? P->GetCapsuleComponent() : nullptr;
	return C ? FVector2D(C->GetScaledCapsuleRadius(), C->GetScaledCapsuleHalfHeight()) : FVector2D(40.f, 90.f);
}

bool FFCTelegraph::PlayerTouchesSegment(const AFCPencilCharacter* P, const FVector& A, const FVector& B, float R)
{
	using namespace FCTelegraphImpl;
	if (!P) return false;
	const FVector2D E = PlayerHalfExtent(P);
	const FVector L = P->GetActorLocation();
	// Player body = vertical capsule (core segment, radius E.X); the projectile = swept circle (radius R). XZ only.
	const float Core = FMath::Max(0.f, E.Y - E.X);
	const FVector P0(L.X, 0.f, L.Z - Core), P1(L.X, 0.f, L.Z + Core);
	FVector OA, OB;
	FMath::SegmentDistToSegmentSafe(FVector(A.X, 0.f, A.Z), FVector(B.X, 0.f, B.Z), P0, P1, OA, OB);
	return FVector::Dist(OA, OB) <= R + E.X;
}

bool FFCTelegraph::Overlaps(const FFCZone& Z, const AFCPencilCharacter* P)
{
	using namespace FCTelegraphImpl;
	if (!P) return false;
	if (Z.Shape == EFCZoneShape::Beam) return PlayerTouchesSegment(P, Z.A, Z.B, Z.HalfWidth);
	const FVector2D E = PlayerHalfExtent(P);
	const FVector L = P->GetActorLocation();
	return L.X + E.X >= Z.Min.X && L.X - E.X <= Z.Max.X && L.Z + E.Y >= Z.Min.Y && L.Z - E.Y <= Z.Max.Y;
}

void FFCTelegraph::Paint(FCUI::FPainter& Pt, const FVector2f& Sz, const FVector2D& VP, APlayerController* PC)
{
	using namespace FCTelegraphImpl;
	if (!PC || VP.X <= 1.0 || VP.Y <= 1.0) return;
	UWorld* W = PC->GetWorld();
	if (!W) return;
	const float T = Now(W);
	// Purge expired / orphaned zones.
	GZones.RemoveAll([T, W](const FEntry& E) { return !E.World.IsValid() || (E.World.Get() == W && T - E.Start > E.Zone.WindUp + E.Zone.Hold + 0.25f); });

	auto Proj = [&](const FVector& Wp, FVector2f& Out) -> bool
	{
		FVector2D S;
		if (!PC->ProjectWorldLocationToScreen(Wp, S, false) || !FMath::IsFinite(S.X) || !FMath::IsFinite(S.Y)) return false;
		Out = FVector2f((float)(S.X / VP.X) * Sz.X, (float)(S.Y / VP.Y) * Sz.Y);
		return true;
	};

	for (const FEntry& E : GZones)
	{
		if (E.World.Get() != W) continue;
		const FFCZone& Z = E.Zone;
		const float Age = T - E.Start;
		const float F = FMath::Clamp(Age / Z.WindUp, 0.f, 1.f);
		const bool bLive = Age >= Z.WindUp;
		const float LiveA = bLive ? FMath::Clamp(1.f - (Age - Z.WindUp) / FMath::Max(0.05f, Z.Hold + 0.25f), 0.f, 1.f) : 1.f;
		const FLinearColor Base = Z.bParryable ? ColParry : ColDanger;
		const float Pulse = 0.5f + 0.5f * FMath::Sin(Age * (10.f + 22.f * F));
		const FLinearColor Edge = FCUI::WithA(Base, (0.55f + 0.4f * Pulse * F) * LiveA);
		const FLinearColor Fill = FCUI::WithA(Base, (bLive ? 0.55f : 0.16f + 0.16f * F) * LiveA);
		const FLinearColor Under = FCUI::WithA(Base, 0.07f * LiveA);

		if (Z.Shape == EFCZoneShape::Rect)
		{
			FVector2f S0, S1;
			if (!Proj(FVector(Z.Min.X, Z.PaintY, Z.Max.Y), S0) || !Proj(FVector(Z.Max.X, Z.PaintY, Z.Min.Y), S1)) continue;
			const float X0 = FMath::Min(S0.X, S1.X), X1 = FMath::Max(S0.X, S1.X), Y0 = FMath::Min(S0.Y, S1.Y), Y1 = FMath::Max(S0.Y, S1.Y);
			const float Wd = X1 - X0, Ht = Y1 - Y0;
			if (Wd < 1.f || Ht < 1.f || X1 < -Sz.X || X0 > 2.f * Sz.X) continue;
			Pt.Box(X0, Y0, Wd, Ht, Under);
			const float Ff = bLive ? 1.f : F;
			switch (Z.FillMode)
			{
			case 1:  Pt.Box(X0, Y0, Wd * Ff, Ht, Fill); break;                      // sweeps toward +X
			case -1: Pt.Box(X1 - Wd * Ff, Y0, Wd * Ff, Ht, Fill); break;            // sweeps toward -X
			case 2:  Pt.Box(X0, Y0, Wd * 0.5f * Ff, Ht, Fill); Pt.Box(X1 - Wd * 0.5f * Ff, Y0, Wd * 0.5f * Ff, Ht, Fill); break;  // converges
			case 3:  Pt.Box(X0, Y1 - Ht * Ff, Wd, Ht * Ff, Fill); break;            // rises from the floor
			default: Pt.Box(X0 + Wd * 0.5f * (1.f - Ff), Y0 + Ht * 0.5f * (1.f - Ff), Wd * Ff, Ht * Ff, Fill); break;  // grows from the centre
			}
			Pt.Frame(X0, Y0, Wd, Ht, bLive ? 5.f : 3.f, Edge);
		}
		else
		{
			FVector2f SA, SB, SW;
			const FVector WA(Z.A.X, Z.PaintY, Z.A.Z), WB(Z.B.X, Z.PaintY, Z.B.Z);
			if (!Proj(WA, SA) || !Proj(WB, SB) || !Proj(WA + FVector(0.f, 0.f, Z.HalfWidth), SW)) continue;
			const float HalfPx = FMath::Max(2.f, FVector2f::Distance(SA, SW));
			const FVector2f D = SB - SA;
			const float Len = D.Size();
			if (Len < 1.f) continue;
			const FVector2f N = FVector2f(-D.Y, D.X) / Len * HalfPx;
			Pt.Line(SA, SB, Under, HalfPx * 2.f);
			const float Ff = bLive ? 1.f : F;
			if (Ff > 0.f) Pt.Line(SA, SA + D * Ff, Fill, HalfPx * 2.f);
			const float Th = bLive ? 5.f : 3.f;
			Pt.Line(SA + N, SB + N, Edge, Th);
			Pt.Line(SA - N, SB - N, Edge, Th);
			Pt.Line(SA + N, SA - N, Edge, Th);
			Pt.Line(SB + N, SB - N, Edge, Th);
		}
	}

	// Boss stagger meter: thin bar under the film-strip HP bar (same layout numbers as UFCHUDWidget).
	const AFCPencilCharacter* Pl = Cast<AFCPencilCharacter>(PC->GetPawn());
	const AFCNekormancerProp* Boss = Pl ? Pl->GetBoss() : nullptr;
	if (Boss && !Boss->IsDead() && !Boss->IsDormant())
	{
		const float SW = FMath::Min(Sz.X * 0.55f, 864.f) * 0.5f, SX = (Sz.X - SW) * 0.5f, SY = 196.f, SH = 9.f;
		const float S01 = Boss->GetStagger01();
		const bool bSt = Boss->IsStaggered();
		const float Blink = bSt ? (0.6f + 0.4f * FMath::Sin(T * 18.f)) : 1.f;
		Pt.Box(SX - 3, SY - 3, SW + 6, SH + 6, FCUI::WithA(FCUI::ColBg, 0.85f));
		Pt.Box(SX, SY, SW * S01, SH, FCUI::WithA(bSt ? ColParry : FCUI::ColLine, Blink));
		Pt.Frame(SX - 3, SY - 3, SW + 6, SH + 6, 1.5f, FCUI::WithA(FCUI::ColLine, 0.8f));
	}
}
