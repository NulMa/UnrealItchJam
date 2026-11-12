#include "FCFxComponent.h"
#include "FCHittable.h"
#include "FCUIStyle.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Materials/MaterialInstanceDynamic.h"

UFCFxComponent::UFCFxComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UFCFxComponent::BeginPlay()
{
	Super::BeginPlay();
	AActor* O = GetOwner();
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/FinalCut/Materials/M_SolidUnlit.M_SolidUnlit"));
	if (!O || !Cube || !Mat) return;
	const int32 N = DebrisPool + DustPool;
	Bits.SetNum(N); Comps.Reset(); Mids.Reset();
	for (int32 i = 0; i < N; ++i)
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(O);
		C->SetStaticMesh(Cube);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		C->SetGenerateOverlapEvents(false);
		UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Mat, this);
		C->SetMaterial(0, M);
		C->SetUsingAbsoluteLocation(true); C->SetUsingAbsoluteRotation(true); C->SetUsingAbsoluteScale(true);
		C->SetVisibility(false);
		C->RegisterComponent();
		Comps.Add(C); Mids.Add(M);
		Bits[i].bDust = i >= DebrisPool;
	}
}

int32 UFCFxComponent::Acquire(bool bDust)
{
	const int32 B = bDust ? DebrisPool : 0, E = bDust ? DebrisPool + DustPool : DebrisPool;
	if (Bits.Num() < E) return INDEX_NONE;
	for (int32 i = B; i < E; ++i) if (!Bits[i].bActive) return i;
	return INDEX_NONE;
}

void UFCFxComponent::Release(int32 i)
{
	Bits[i].bActive = false;
	if (Comps.IsValidIndex(i) && Comps[i]) Comps[i]->SetVisibility(false);
}

void UFCFxComponent::Apply(int32 i, float Scale)
{
	UStaticMeshComponent* C = Comps[i];
	if (!C) return;
	C->SetWorldTransform(FTransform(Bits[i].Q, Bits[i].P, FVector(FMath::Max(0.001f, Bits[i].Size * Scale))));
}

int32 UFCFxComponent::GetActiveDebrisCount() const
{
	int32 N = 0;
	for (int32 i = 0; i < FMath::Min(DebrisPool, Bits.Num()); ++i) N += Bits[i].bActive ? 1 : 0;
	return N;
}

void UFCFxComponent::SpawnDebris(const FVector& Pt, const FVector& Tangent, int32 Stage, const FLinearColor& Main, bool bReduced)
{
	UWorld* W = GetWorld();
	if (!W || Bits.Num() < DebrisPool || !Pt.ContainsNaN()) return;
	Stage = FMath::Clamp(Stage, 0, 2);
	static const int32 Counts[3] = { 4, 8, 16 };
	static const float Speed[3] = { 320.f, 480.f, 700.f };
	int32 N = Counts[Stage];
	if (bReduced) N = FMath::Max(1, N / 2);
	const FVector T = FVector(Tangent.X, 0.f, Tangent.Z).GetSafeNormal();

	// Floor under the hit (ignore hittables and pawns).
	float FloorZ = Pt.Z - 120.f;
	{
		FCollisionQueryParams Q(SCENE_QUERY_STAT(FCDebrisFloor), false, GetOwner());
		TArray<FHitResult> Hits;
		if (W->LineTraceMultiByChannel(Hits, Pt, Pt - FVector(0, 0, 3000.f), ECC_Visibility, Q))
			for (const FHitResult& H : Hits)
			{
				AActor* A = H.GetActor();
				if (A && (Cast<IFCHittable>(A) || Cast<APawn>(A))) continue;
				FloorZ = H.ImpactPoint.Z; break;
			}
	}

	const int32 InkN = FMath::Max(1, N / 4);
	for (int32 k = 0; k < N; ++k)
	{
		const int32 i = Acquire(false);
		if (i == INDEX_NONE) return;
		FBit& B = Bits[i];
		B = FBit();
		B.bActive = true; B.bLarge = Stage == 2;
		B.Size = FMath::FRandRange(0.06f, 0.09f);
		B.P = Pt + FVector(FMath::FRandRange(-6.f, 6.f), 25.f, FMath::FRandRange(-6.f, 6.f));
		const float Sp = Speed[Stage] * FMath::FRandRange(0.45f, 1.15f);
		B.V = T * Sp + FVector(FMath::FRandRange(-120.f, 120.f), FMath::FRandRange(-60.f, 60.f), FMath::FRandRange(220.f, 480.f) * (0.8f + 0.2f * Stage));
		B.Axis = FMath::VRand(); B.Spin = FMath::FRandRange(500.f, 1100.f);
		B.Q = FQuat(FMath::VRand(), FMath::FRandRange(0.f, 6.28f));
		B.Life = FMath::FRandRange(0.5f, 0.9f);
		B.FloorZ = FloorZ;
		const FLinearColor Col = k >= N - InkN ? FCUI::ColLine : Main;
		if (Mids.IsValidIndex(i) && Mids[i]) Mids[i]->SetVectorParameterValue(TEXT("Color"), Col);
		if (Comps[i]) Comps[i]->SetVisibility(true);
		Apply(i, 1.f);
	}
}

void UFCFxComponent::SpawnDust(const FVector& Feet, float MoveDir, int32 Count)
{
	if (Bits.Num() < DebrisPool + DustPool || Feet.ContainsNaN()) return;
	for (int32 k = 0; k < Count; ++k)
	{
		const int32 i = Acquire(true);
		if (i == INDEX_NONE) return;
		FBit& B = Bits[i];
		B = FBit();
		B.bActive = true; B.bDust = true;
		B.Size = FMath::FRandRange(0.025f, 0.045f);
		B.P = Feet + FVector(FMath::FRandRange(-12.f, 12.f), 20.f, FMath::FRandRange(0.f, 6.f));
		B.V = FVector(-MoveDir * FMath::FRandRange(20.f, 90.f) + FMath::FRandRange(-40.f, 40.f), 0.f, FMath::FRandRange(40.f, 110.f));
		B.Axis = FMath::VRand(); B.Spin = FMath::FRandRange(200.f, 500.f);
		B.Q = FQuat(FMath::VRand(), FMath::FRandRange(0.f, 6.28f));
		B.Life = FMath::FRandRange(0.25f, 0.4f);
		if (Mids.IsValidIndex(i) && Mids[i]) Mids[i]->SetVectorParameterValue(TEXT("Color"), FCUI::ColLine);
		if (Comps[i]) Comps[i]->SetVisibility(true);
		Apply(i, 1.f);
	}
}

void UFCFxComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!FMath::IsFinite(DeltaTime) || DeltaTime <= 0.f) return;
	DeltaTime = FMath::Min(DeltaTime, 1.f / 30.f);
	for (int32 i = 0; i < Bits.Num(); ++i)
	{
		FBit& B = Bits[i];
		if (!B.bActive) continue;
		B.Age += DeltaTime;
		float Scale = 1.f;
		if (B.bDust)
		{
			B.P += B.V * DeltaTime;
			B.V *= FMath::Exp(-4.f * DeltaTime);
			Scale = 1.f - FMath::Clamp(B.Age / B.Life, 0.f, 1.f);
			if (B.Age >= B.Life) { Release(i); continue; }
		}
		else
		{
			const float Half = B.Size * 50.f;
			if (!B.bGrounded)
			{
				B.V.Z -= 1800.f * DeltaTime;
				B.P += B.V * DeltaTime;
				B.Q = (FQuat(B.Axis, FMath::DegreesToRadians(B.Spin) * DeltaTime) * B.Q).GetNormalized();
				if (B.P.Z < B.FloorZ + Half && B.V.Z < 0.f)
				{
					B.P.Z = B.FloorZ + Half;
					if (!B.bBounced) { B.bBounced = true; B.V.Z = -B.V.Z * 0.4f; B.V.X *= 0.6f; B.Spin *= 0.5f; }
					else { B.bGrounded = true; B.V = FVector::ZeroVector; }
				}
			}
			float ShrinkDur;
			if (B.bLarge)
			{
				if (B.bGrounded) B.Rest += DeltaTime;
				ShrinkDur = 0.3f;
				// Linger 1.5 s on the floor, then shrink; hard cap 4 s.
				const float Over = FMath::Max(B.Rest - 1.5f, B.Age - 3.7f);
				Scale = 1.f - FMath::Clamp(Over / ShrinkDur, 0.f, 1.f);
				if (Scale <= 0.f) { Release(i); continue; }
			}
			else
			{
				ShrinkDur = FMath::Min(0.35f, B.Life * 0.6f);
				Scale = 1.f - FMath::Clamp((B.Age - (B.Life - ShrinkDur)) / ShrinkDur, 0.f, 1.f);
				if (B.Age >= B.Life) { Release(i); continue; }
			}
		}
		if (!FMath::IsFinite(B.P.X) || !FMath::IsFinite(B.P.Z)) { Release(i); continue; }
		Apply(i, Scale);
	}
}
