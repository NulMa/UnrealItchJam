#include "FCDummyTarget.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "HAL/PlatformTime.h"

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
	FlashLen = 0.06f + 0.02f * FMath::Clamp(Stage, 0, 2); FlashEnd = FPlatformTime::Seconds() + FlashLen;
	if (BodyMID && !bFlashOn) { bFlashOn = true; BodyMID->SetVectorParameterValue(TEXT("Color"), FLinearColor(3.f, 3.f, 3.f)); }
	Label->SetText(FText::FromString(FString::Printf(TEXT("DMG %.0f"), TotalDamage)));
	const float K = Stage + 1.f;
	PunchVel = FMath::Clamp(PunchVel - PunchStrength * K, -60.f, 60.f);  // squash first, spring back
	OffVel += FVector(Dir.X, 0.f, 0.f).GetSafeNormal() * KnockSpeed * K + FVector(0, 0, 40.f * K);  // shove + hop
}

void AFCDummyTarget::ReceiveFCKnockback(const FVector& Impulse)
{
	OffVel += FVector(Impulse.X, 0.f, 0.f) * 0.5f;
}

void AFCDummyTarget::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	DeltaTime = FMath::Clamp(FMath::IsFinite(DeltaTime) ? DeltaTime : 0.f, 0.f, 1.f / 30.f);
	if (bFlashOn && FPlatformTime::Seconds() >= FlashEnd) { bFlashOn = false; if (BodyMID) BodyMID->SetVectorParameterValue(TEXT("Color"), BodyCol); }
	// Damped springs (semi-implicit Euler), sub-stepped at <= 1/120 s.
	const int32 N = FMath::Clamp(FMath::CeilToInt(DeltaTime * 120.f), 1, 4);
	const float h = DeltaTime / N;
	for (int32 i = 0; i < N; ++i)
	{
		PunchVel += (-250.f * Punch - 18.f * PunchVel) * h;
		Punch += PunchVel * h;
		OffVel += (-120.f * Off - 14.f * OffVel) * h;
		Off += OffVel * h;
	}
	if (!FMath::IsFinite(Punch) || !FMath::IsFinite(PunchVel) || Off.ContainsNaN() || OffVel.ContainsNaN() || !Off.IsZero() && !FMath::IsFinite(Off.SizeSquared()))
	{
		Punch = PunchVel = 0.f; Off = OffVel = FVector::ZeroVector;
	}
	Punch = FMath::Clamp(Punch, -0.5f, 0.5f);
	Off = Off.GetClampedToMaxSize(300.f);
	Body->SetRelativeScale3D(BaseScale * FVector(1.f - Punch, 1.f - Punch, 1.f + Punch));
	Body->SetRelativeLocation(Off);
}

void AFCDummyTarget::BeginPlay()
{
	Super::BeginPlay();
	if (UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
	{
		BodyMID = UMaterialInstanceDynamic::Create(M, this);
		BodyMID->GetVectorParameterValue(TEXT("Color"), BodyCol);
		Body->SetMaterial(0, BodyMID);
	}
}

void AFCDummyTarget::SetBodyColor(const FLinearColor& C)
{
	BodyCol = C;
	if (BodyMID && !bFlashOn) BodyMID->SetVectorParameterValue(TEXT("Color"), C);
}
