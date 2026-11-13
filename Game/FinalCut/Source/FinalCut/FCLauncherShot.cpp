#include "FCLauncherShot.h"
#include "FCSwingComponent.h"
#include "FCHittable.h"
#include "FCPencilCharacter.h"
#include "Engine/World.h"

AFCLauncherShot::AFCLauncherShot()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AFCLauncherShot::Launch(UFCSwingComponent* InOwnerSwing, const FVector& Dir, float InDamage, float Speed)
{
	OwnerSwing = InOwnerSwing;
	Damage = InDamage;
	Vel = FVector(Dir.X, 0.f, Dir.Z).GetSafeNormal() * Speed;
	BuildFromArt({ TEXT("ll"), TEXT("ll") }, TEXT("Shot"));
	SetFlash(0.6f);
}

void AFCLauncherShot::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!FMath::IsFinite(DeltaTime) || DeltaTime <= 0.f) return;
	Life -= DeltaTime;
	UFCSwingComponent* Sw = OwnerSwing.Get();
	if (Life <= 0.f || !Sw) { Destroy(); return; }
	const FVector From = GetActorLocation(), To = From + Vel * DeltaTime;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(FCLauncherShot), false, this);
	if (AActor* OwnerActor = Sw->GetOwner()) Q.AddIgnoredActor(OwnerActor);
	if (Sw->Weapon) Q.AddIgnoredActor(Sw->Weapon);
	TArray<FHitResult> Hits;
	// Sweep in the gameplay plane (the shot is drawn at the weapon's +Y offset).
	FVector PF = From, PT = To;
	if (const AActor* OwnerActor = Sw->GetOwner()) PF.Y = PT.Y = OwnerActor->GetActorLocation().Y;
	if (GetWorld()->SweepMultiByChannel(Hits, PF, PT, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(22.f), Q))
		for (const FHitResult& H : Hits)
		{
			AActor* T = H.GetActor();
			if (!T || !Cast<IFCHittable>(T) || Cast<AFCLauncherShot>(T)) continue;
			Sw->DealLauncherHit(T, Damage, Vel.GetSafeNormal(), H.ImpactPoint.IsZero() ? PT : FVector(H.ImpactPoint));
			Destroy();
			return;
		}
	Spin += DeltaTime * 720.f;
	SetActorLocationAndRotation(To, FRotator(Spin, Vel.X >= 0.f ? 0.f : 180.f, 0.f));
}
