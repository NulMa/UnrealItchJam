#include "FCCat.h"
#include "FCSpriteComponent.h"
#include "FCNekormancerProp.h"
#include "FCPencilCharacter.h"
#include "FCSwingComponent.h"
#include "FCSound.h"
#include "FCHittable.h"
#include "FCHUDWidget.h"
#include "FCUIStyle.h"
#include "Components/SphereComponent.h"
#include "Engine/Texture2D.h"
#include "Kismet/GameplayStatics.h"
#include "DrawDebugHelpers.h"

AFCCat::AFCCat()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	Sprite = CreateDefaultSubobject<UFCSpriteComponent>(TEXT("Sprite"));
	Sprite->SetupAttachment(RootComponent);
	Sprite->CmPerTexel = 3.f;  // cat art (83 texels wide) reads ~2.5 m
	HitSphere = CreateDefaultSubobject<USphereComponent>(TEXT("HitSphere"));
	HitSphere->SetupAttachment(RootComponent);
	HitSphere->InitSphereRadius(90.f);  // visible art ~250 x 175 cm
	HitSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);  // enabled once the dash starts
	HitSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	HitSphere->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	HitSphere->SetGenerateOverlapEvents(false);
	HitSphere->SetHiddenInGame(true);
}

void AFCCat::BeginPlay()
{
	Super::BeginPlay();
	TexA = LoadObject<UTexture2D>(nullptr, TEXT("/Game/AniDoodle/Sprites/Nekormancer_mariocatA.Nekormancer_mariocatA"));
	TexB = LoadObject<UTexture2D>(nullptr, TEXT("/Game/AniDoodle/Sprites/Nekormancer_mariocatB.Nekormancer_mariocatB"));
	if (TexA) { Sprite->SetSprite(TexA, 4, 0.f); Sprite->SetInkColor(UFCSpriteComponent::DepthInk(0.f)); Sprite->SetContentRect(27, 191, 110, 249); } else UE_LOG(LogTemp, Error, TEXT("FC: missing cat texture A"));
	Sprite->EnableFill(FLinearColor(0.045f, 0.035f, 0.035f, 1.f));
	FaceDir(Dir);
}

void AFCCat::FaceDir(const FVector& D)
{
	Sprite->SetFlip(bArtFacesRight ? D.X < 0.f : D.X > 0.f);
}

void AFCCat::Init(AFCNekormancerProp* InBoss, const FVector& InSpawn, const FVector& InBait, float InTelegraphTime)
{
	Boss = InBoss;
	SpawnPt = InSpawn; BaitPt = InBait; TelegraphTime = InTelegraphTime;
	Dir = FVector(InBait.X - InSpawn.X, 0.f, InBait.Z - InSpawn.Z).GetSafeNormal();
	if (Dir.IsNearlyZero()) Dir = FVector(1, 0, 0);
	SetActorLocation(InSpawn);
	if (InBoss && !InBoss->Kit.bCatProjectile) ApplyKitSkin(InBoss);
	if (Sprite) FaceDir(Dir);
}

void AFCCat::ApplyKitSkin(const AFCNekormancerProp* InBoss)
{
	if (!InBoss || !Sprite) return;
	UTexture2D* A = AFCNekormancerProp::LoadKitTex(InBoss->Kit.ProjectileA, TEXT("Nekormancer_mariocatA"));
	const bool bOwnArt = A && A->GetName().Equals(InBoss->Kit.ProjectileA);
	if (!bOwnArt) return;  // fell back to the cat sheet: keep the cat look (rects, facing) exactly as BeginPlay set it
	TexA = A;
	TexB = InBoss->Kit.ProjectileB.IsEmpty() ? nullptr : AFCNekormancerProp::LoadKitTex(InBoss->Kit.ProjectileB, TEXT("Nekormancer_mariocatB"));
	if (TexB && !TexB->GetName().Equals(InBoss->Kit.ProjectileB)) TexB = nullptr;
	Sprite->SetSprite(TexA, 4, 0.f);
	Sprite->SetContentRect(0, 0, 0, 0);  // whole frame, centred: spins about its middle
	bSpin = true;
}

void AFCCat::InitFriendly(const FVector& InSpawn, const FVector& InTarget, float InDamage, int32 InStage)
{
	bFriendly = true; FriendlyDmg = InDamage; FriendlyStage = FMath::Clamp(InStage, 1, 2);
	DashSpeed = 2600.f; PlayerHitRadius = 0.f;
	SpawnPt = InSpawn; BaitPt = InTarget; TelegraphTime = 0.f;
	Dir = FVector(InTarget.X - InSpawn.X, 0.f, InTarget.Z - InSpawn.Z).GetSafeNormal();
	if (Dir.IsNearlyZero()) Dir = FVector(1, 0, 0);
	SetActorLocation(InSpawn);
	State = EState::Dash; StateT = 0.f; Vel = Dir * DashSpeed;
	Sprite->SetTint(FLinearColor(1.f, 0.88f, 0.7f, 1.f));  // slightly lighter ink than the boss cats
	FaceDir(Dir);
}

void AFCCat::ReceiveFCHit(float Damage, int32 Stage, const FVector& HitDir)
{
	if (bFriendly || State == EState::Telegraph || bSwatted) return;
	bSwatted = true; Sprite->SetFlash(1.f); SetLifeSpan(0.07f);
	UFCHUDWidget::NotifyText(GetActorLocation() + FVector(0, 0, 150.f), TEXT("SWAT!"), FCUI::ColLine, 0.8f);

}

void AFCCat::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	DeltaTime = FMath::Clamp(FMath::IsFinite(DeltaTime) ? DeltaTime : 0.f, 0.f, 1.f / 30.f);
	if (bSwatted) return;
	Age += DeltaTime; StateT += DeltaTime;
	if (bSpin)
	{
		SpinDeg = FMath::Fmod(SpinDeg + DeltaTime * (State == EState::Telegraph ? 260.f : 900.f) * (Dir.X >= 0.f ? -1.f : 1.f), 360.f);
		Sprite->SetTiltDeg(SpinDeg);
	}
	AFCPencilCharacter* P = Cast<AFCPencilCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (bFriendly)
	{
		const FVector Prev = GetActorLocation();
		const FVector Next = Prev + Vel * DeltaTime;
		if (Next.ContainsNaN()) { Destroy(); return; }
		FCollisionQueryParams Q(SCENE_QUERY_STAT(FCFriendlyCat), false, this);
		TArray<FHitResult> Hits;
		if (GetWorld()->SweepMultiByChannel(Hits, Prev, Next, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(HitSphere->GetScaledSphereRadius()), Q))
			for (const FHitResult& H : Hits)
			{
				AActor* T = H.GetActor();
				if (!T || T == P || Cast<AFCCat>(T) || FriendlyHit.Contains(T)) continue;
				if (IFCHittable* Ht = Cast<IFCHittable>(T))
				{
					FriendlyHit.Add(T);
					Ht->ReceiveFCHit(FriendlyDmg, FriendlyStage, Dir);
					Ht->ReceiveFCKnockback(FVector(Dir.X, 0.f, 0.f) * 250.f);
					UFCHUDWidget::NotifyDamage(T->GetActorLocation() + FVector(0, 0, 130.f), FriendlyDmg, FriendlyStage);
					FFCSound::PlayAt(this, TEXT("hit_s"), 5, H.ImpactPoint.IsZero() ? T->GetActorLocation() : FVector(H.ImpactPoint), 0.8f, 1.2f);
				}
			}
		SetActorLocation(Next);
		if (FVector::DotProduct(Next - BaitPt, Dir) > 1200.f || Age > 3.f) Destroy();
		return;
	}


	if (State == EState::Telegraph)
	{
		const float A = FMath::Clamp(StateT / FMath::Max(0.01f, TelegraphTime), 0.f, 1.f);
		const float Pulse = 0.5f + 0.5f * FMath::Sin(StateT * (16.f + 30.f * A));
		const FColor Col = FLinearColor(1.f, 0.15f * (1.f - Pulse), 0.02f, 1.f).ToFColor(true);
		const FVector From = SpawnPt + FVector(0, 40.f, 0), To = BaitPt + Dir * 600.f + FVector(0, 40.f, 0);
		DrawDebugLine(GetWorld(), From, To, Col, false, 0.f, SDPG_Foreground, 6.f + 14.f * Pulse * (0.3f + A));
		Sprite->SetTint(FMath::Lerp(FLinearColor::White, FLinearColor(1.f, 0.3f, 0.02f, 1.f), 0.3f + 0.5f * Pulse));
		if (StateT >= TelegraphTime)
		{
			State = EState::Dash; StateT = 0.f;
			Vel = Dir * DashSpeed;
			Sprite->SetTint(FLinearColor::White);
			HitSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		}
		return;
	}

	const FVector Prev = GetActorLocation();
	FVector Next = Prev + Vel * DeltaTime;
	if (!Next.ContainsNaN()) SetActorLocation(Next); else { Destroy(); return; }

	if (State == EState::Dash)
	{
		if (P && !bHitPlayer)
		{
			const FVector PL = P->GetActorLocation();
			const FVector Seg = Next - Prev;
			const float L2 = Seg.SizeSquared();
			const float T = L2 > KINDA_SMALL_NUMBER ? FMath::Clamp(FVector::DotProduct(PL - Prev, Seg) / L2, 0.f, 1.f) : 0.f;
			const FVector Closest = Prev + Seg * T;
			if (FVector(Closest.X - PL.X, 0.f, Closest.Z - PL.Z).Size() < PlayerHitRadius + 30.f)
			{
				float Stagger = 0.f;
				if (P->Swing && P->Swing->IsParryWindowActive() && P->Swing->TryParry(this, Stagger))
				{
					bReflected = true; State = EState::Reflected; StateT = 0.f; Age = 0.f;
					FVector Target = Boss.IsValid() ? Boss->GetBodyCenter() : Prev - Dir * 1000.f;
					Vel = FVector(Target.X - Next.X, 0.f, Target.Z - Next.Z).GetSafeNormal() * ReflectSpeed;
					if (Vel.IsNearlyZero()) Vel = -Dir * ReflectSpeed;
					FaceDir(Vel);
					if (TexB) { Sprite->SetSprite(TexB, 4, 0.f); if (!bSpin) Sprite->SetContentRect(164, 200, 240, 248); }
					Sprite->SetTint(FLinearColor(0.6f, 1.f, 1.f, 1.f));
					UE_LOG(LogTemp, Log, TEXT("FC: CAT PARRIED"));
					return;
				}
				else if (!P->bInvulnerable && P->TakeHit(1, Vel))
				{
					bHitPlayer = true;
					UE_LOG(LogTemp, Log, TEXT("FC: cat hit player"));
				}
			}
		}
		if (FVector::DotProduct(Next - BaitPt, Dir) > 600.f || Age > 8.f) Destroy();
		return;
	}

	// Reflected: fly into the boss body.
	if (Boss.IsValid() && Boss->OverlapsBody(Next, 60.f))
	{
		Boss->CatImpact(Next, Vel.GetSafeNormal());
		Destroy();
		return;
	}
	if (StateT > 3.f || FVector::DistSquared(Next, Prev) > 1e10f) Destroy();
}
