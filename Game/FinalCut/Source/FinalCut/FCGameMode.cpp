#include "FCGameMode.h"
#include "FCPencilCharacter.h"
#include "FCPlayerController.h"
#include "FCDummyTarget.h"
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
}
