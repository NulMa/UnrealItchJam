#include "FCGameMode.h"
#include "FCPencilCharacter.h"
#include "FCPlayerController.h"
#include "FCDummyTarget.h"
#include "FCParryDummy.h"
#include "FCNekormancerProp.h"
#include "FCTalchumBoss.h"
#include "FCStageFrame.h"
#include "FCStageShow.h"
#include "FCLevelFlow.h"
#include "Camera/CameraComponent.h"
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
	if (AFCPencilCharacter* PC = Cast<AFCPencilCharacter>(P))
		if (PC->Camera)
		{
			FActorSpawnParameters FP; FP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			/* stage frame removed: top border is world-fixed set dressing now */
		}
	const bool bMadang = FCLevelFlow::IsMadangMap(this);  // Scene 2 courtyard: no training props, talchum boss
	if (!bMadang)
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
	if (!bMadang)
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
		AFCNekormancerProp* Boss = bMadang
			? static_cast<AFCNekormancerProp*>(GetWorld()->SpawnActor<AFCTalchumBoss>(FVector(Start.X, Start.Y, FloorZ), FRotator::ZeroRotator, SP))
			: GetWorld()->SpawnActor<AFCNekormancerProp>(FVector(Start.X, Start.Y, FloorZ), FRotator::ZeroRotator, SP);
		// Backstage rehearsal map: the boss exists (flow code expects one) but is asleep and invisible.
		if (Boss && FCLevelFlow::IsRehearsalMap(this))
		{
			Boss->SetDormant(true);
			Boss->SetActorHiddenInGame(true);
			Boss->SetActorEnableCollision(false);
			Boss->SetActorTickEnabled(false);
		}
		GetWorld()->SpawnActor<AFCStageShow>(FVector::ZeroVector, FRotator::ZeroRotator, SP);  // [StageShow] boss entrance/exit staging

	}
}
