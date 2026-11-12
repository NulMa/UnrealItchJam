#include "FCGameMode.h"
#include "FCPencilCharacter.h"
#include "FCPlayerController.h"
#include "FCDummyTarget.h"
#include "FCParryDummy.h"
#include "FCNekormancerProp.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"

AFCGameMode::AFCGameMode()
{
	DefaultPawnClass = AFCPencilCharacter::StaticClass();
	PlayerControllerClass = AFCPlayerController::StaticClass();
}

void AFCGameMode::BeginPlay()
{
	Super::BeginPlay();
	APawn* P = UGameplayStatics::GetPlayerPawn(this, 0);
	const FVector Base = P ? P->GetActorLocation() : FVector::ZeroVector;
	for (const float Dx : { 400.f, 700.f })
	{
		const FVector Start(Base.X + Dx, Base.Y, Base.Z + 300.f);
		FCollisionQueryParams Q; if (P) Q.AddIgnoredActor(P);
		FHitResult Hit;
		const float FloorZ = GetWorld()->LineTraceSingleByChannel(Hit, Start, Start - FVector(0, 0, 3000.f), ECC_Visibility, Q) ? Hit.ImpactPoint.Z : Base.Z - 45.f;
		FActorSpawnParameters SP; SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		GetWorld()->SpawnActor<AFCDummyTarget>(FVector(Start.X, Start.Y, FloorZ + 90.f), FRotator::ZeroRotator, SP);  // cylinder is 180 cm tall
	}

	// Training dummy B (parry practice): player X - 350.
	{
		const FVector Start(Base.X - 350.f, Base.Y, Base.Z + 300.f);
		FCollisionQueryParams Q; if (P) Q.AddIgnoredActor(P);
		FHitResult Hit;
		const float FloorZ = GetWorld()->LineTraceSingleByChannel(Hit, Start, Start - FVector(0, 0, 3000.f), ECC_Visibility, Q) ? Hit.ImpactPoint.Z : Base.Z - 45.f;
		FActorSpawnParameters SP; SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		GetWorld()->SpawnActor<AFCParryDummy>(FVector(Start.X, Start.Y, FloorZ + 90.f), FRotator::ZeroRotator, SP);
	}

	// Boss prop: player X + 1600, standing on the ground.
	{
		const FVector Start(Base.X + 1600.f, Base.Y, Base.Z + 300.f);
		FCollisionQueryParams Q; if (P) Q.AddIgnoredActor(P);
		FHitResult Hit;
		const float FloorZ = GetWorld()->LineTraceSingleByChannel(Hit, Start, Start - FVector(0, 0, 3000.f), ECC_Visibility, Q) ? Hit.ImpactPoint.Z : Base.Z - 45.f;
		FActorSpawnParameters SP; SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		GetWorld()->SpawnActor<AFCNekormancerProp>(FVector(Start.X, Start.Y, FloorZ), FRotator::ZeroRotator, SP);

		// Dark backdrop behind the play plane (Y = +600), 200 x 60 m.
		UStaticMesh* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
		UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/AniDoodle/M_SpriteFlipbook.M_SpriteFlipbook"));
		UTexture2D* White = LoadObject<UTexture2D>(nullptr, TEXT("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture"));
		if (Plane && Mat)
		{
			AStaticMeshActor* BG = GetWorld()->SpawnActor<AStaticMeshActor>(FVector(Base.X + 6000.f, Base.Y - 2600.f, FloorZ + 2500.f), FRotator(0.f, 0.f, 90.f), SP);
			UStaticMeshComponent* C = BG->GetStaticMeshComponent();
			C->SetMobility(EComponentMobility::Movable);
			C->SetStaticMesh(Plane);
			C->SetWorldScale3D(FVector(200.f, 60.f, 1.f));
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetCastShadow(false);
			UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Mat, BG);
			if (White) M->SetTextureParameterValue(TEXT("Tex"), White);
			M->SetScalarParameterValue(TEXT("Frames"), 1.f);
			M->SetScalarParameterValue(TEXT("FPS"), 0.f);
			M->SetVectorParameterValue(TEXT("Tint"), FLinearColor(0.02f, 0.02f, 0.025f, 1.f));
			C->SetMaterial(0, M);
		}
	}
}
