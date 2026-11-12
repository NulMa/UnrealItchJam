#include "FCStageFrame.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Materials/MaterialInterface.h"

AFCStageFrame::AFCStageFrame()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

void AFCStageFrame::Init(UCameraComponent* InCamera)
{
	Cam = InCamera;
	if (!Cam) return;
	// Not attached: the frame follows the camera horizontally but only partly vertically, so it parallaxes like
	// the nearest layer when the player jumps (instead of sticking to the screen like a HUD).
	BaseZ = Cam->GetComponentLocation().Z;
	SetActorLocationAndRotation(Cam->GetComponentLocation(), Cam->GetComponentRotation());
	Rebuild();
}

UStaticMeshComponent* AFCStageFrame::MakePiece(const FVector& C, const FVector2D& Size)
{
	static UStaticMesh* Mesh = nullptr;
	static UMaterialInterface* Mat = nullptr;
	if (!Mesh) Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/FinalCut/Props/Merged/SM_proscenium_curtain_bay/StaticMeshes/SM_proscenium_curtain_bay.SM_proscenium_curtain_bay"));
	if (!Mat) Mat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/FinalCut/Materials/MI_Toon_Set.MI_Toon_Set"));
	if (!Mesh) { UE_LOG(LogTemp, Error, TEXT("FC: curtain mesh missing")); return nullptr; }
	UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
	M->SetStaticMesh(Mesh);
	if (Mat) M->SetMaterial(0, Mat);
	M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	M->SetCastShadow(false);
	M->SetupAttachment(GetRootComponent());
	// Camera-local axes: X forward, Y right, Z up. Mesh X (length) -> cam Y, mesh Z -> cam Z, mesh Y (depth) -> cam X.
	const FRotator Rot(0.f, -90.f, 0.f);
	const FBoxSphereBounds B = Mesh->GetBounds();
	const FVector Ext = B.BoxExtent * 2.0;
	const FVector Scale(Size.X / FMath::Max(1.0, Ext.X), 1.0, Size.Y / FMath::Max(1.0, Ext.Z));
	M->SetRelativeRotation(Rot);
	M->SetRelativeScale3D(Scale);
	M->SetRelativeLocation(C - Rot.RotateVector(Scale * B.Origin));
	M->RegisterComponent();
	Pieces.Add(M);
	return M;
}

void AFCStageFrame::Rebuild()
{
	for (UStaticMeshComponent* P : Pieces) if (P) P->DestroyComponent();
	Pieces.Reset(); Legs.Reset(); LegBase.Reset();
	if (!Cam) return;
	FVector2D VP(0, 0);
	if (GEngine && GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(VP);
	const float Aspect = (VP.X > 1.f && VP.Y > 1.f) ? VP.X / VP.Y : 16.f / 9.f;
	const float Fov = Cam->FieldOfView;
	LastAspect = Aspect; LastFov = Fov;
	const float HalfW = DistanceCm * FMath::Tan(FMath::DegreesToRadians(FMath::Clamp(Fov, 5.f, 170.f) * 0.5f));  // UE FOV is horizontal
	const float HalfH = HalfW / Aspect;

	// Valance: bottom edge at (1 - 2*ValanceFrac) of the half-height, overhanging the top.
	const float Zb = HalfH * (1.f - 2.f * ValanceFrac), Zt = HalfH * 1.2f;
	const float TotalW = HalfW * 2.f * 1.1f;
	const int32 N = FMath::Max(2, FMath::CeilToInt(TotalW / 250.f));
	const float Tw = TotalW / N;
	for (int32 i = 0; i < N; ++i)
		MakePiece(FVector(DistanceCm, -TotalW * 0.5f + (i + 0.5f) * Tw, (Zb + Zt) * 0.5f), FVector2D(Tw * 1.02f, Zt - Zb));

	// Legs: inner edge LegFrac of the full width from each side, bleeding past the edge. Slightly nearer than the valance.
	const float Inner = HalfW * (1.f - 2.f * LegFrac), Outer = HalfW * 1.15f;
	for (const float Sgn : { -1.f, 1.f })
	{
		const FVector C(DistanceCm - 15.f, Sgn * (Inner + Outer) * 0.5f, 0.f);
		if (UStaticMeshComponent* L = MakePiece(C, FVector2D(Outer - Inner, HalfH * 2.3f)))
		{
			Legs.Add(L); LegBase.Add(L->GetRelativeLocation());
		}
	}
}

void AFCStageFrame::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!Cam) return;
	{
		const FVector CL = Cam->GetComponentLocation();
		// baseline slowly catches up with the camera: only quick vertical moves (jumps) produce the parallax lag
		BaseZ = FMath::FInterpTo(BaseZ, CL.Z, FMath::Clamp(DeltaTime, 0.f, 1.f / 30.f), 1.5f);
		const float Z = CL.Z - (CL.Z - BaseZ) * VerticalParallax;
		if (FMath::IsFinite(Z)) SetActorLocationAndRotation(FVector(CL.X, CL.Y, Z), Cam->GetComponentRotation());
	}
	FVector2D VP(0, 0);
	if (GEngine && GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(VP);
	const float Aspect = (VP.X > 1.f && VP.Y > 1.f) ? VP.X / VP.Y : 16.f / 9.f;
	if (!FMath::IsNearlyEqual(Aspect, LastAspect, 0.001f) || !FMath::IsNearlyEqual(Cam->FieldOfView, LastFov, 0.01f)) Rebuild();
	Time += FMath::Clamp(DeltaTime, 0.f, 0.1f);
	for (int32 i = 0; i < Legs.Num(); ++i)
		if (Legs[i]) Legs[i]->SetRelativeLocation(LegBase[i]
			+ Legs[i]->GetRelativeRotation().RotateVector(FVector(SwayCm * FMath::Sin(Time * 0.9f + i * 1.7f), 0.f, 0.f)));
}
