#include "FCDummyTarget.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/StaticMesh.h"

AFCDummyTarget::AFCDummyTarget()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(RootComponent);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cyl(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (Cyl.Succeeded()) Body->SetStaticMesh(Cyl.Object);
	Body->SetRelativeScale3D(BaseScale);  // 60 x 180 cm
	Body->SetCollisionProfileName(TEXT("BlockAll"));

	Label = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Label"));
	Label->SetupAttachment(RootComponent);
	Label->SetRelativeLocation(FVector(0, 0, 120));
	Label->SetRelativeRotation(FRotator(0, 90, 0));  // face the side-view camera at +Y (looking -Y)
	Label->SetHorizontalAlignment(EHTA_Center);
	Label->SetWorldSize(28.f);
	Label->SetTextRenderColor(FColor::Yellow);
	Label->SetText(FText::FromString(TEXT("DMG 0")));
}

void AFCDummyTarget::ReceiveFCHit(float Damage, int32 Stage, const FVector& Dir)
{
	TotalDamage += Damage;
	Label->SetText(FText::FromString(FString::Printf(TEXT("DMG %.0f"), TotalDamage)));
	const float K = Stage + 1.f;
	PunchVel -= PunchStrength * K;  // squash first, spring back
	OffVel += FVector(Dir.X, 0.f, 0.f).GetSafeNormal() * KnockSpeed * K + FVector(0, 0, 40.f * K);  // shove + hop
}

void AFCDummyTarget::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	// Damped springs (semi-implicit Euler).
	PunchVel += (-250.f * Punch - 18.f * PunchVel) * DeltaTime;
	Punch += PunchVel * DeltaTime;
	OffVel += (-120.f * Off - 14.f * OffVel) * DeltaTime;
	Off += OffVel * DeltaTime;
	Body->SetRelativeScale3D(BaseScale * FVector(1.f - Punch, 1.f - Punch, 1.f + Punch));
	Body->SetRelativeLocation(Off);
}
