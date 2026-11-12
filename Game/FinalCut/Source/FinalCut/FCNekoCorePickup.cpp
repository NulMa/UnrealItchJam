#include "FCNekoCorePickup.h"
#include "FCPencilCharacter.h"
#include "FCSpriteComponent.h"
#include "FCHUDWidget.h"
#include "FCUIStyle.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

AFCNekoCorePickup::AFCNekoCorePickup()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	Pivot = CreateDefaultSubobject<USceneComponent>(TEXT("Pivot"));
	Pivot->SetupAttachment(RootComponent);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	for (int32 i = 0; i < 10; ++i)
	{
		UStaticMeshComponent* D = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Dot%d"), i));
		D->SetupAttachment(Pivot);
		if (Cube.Succeeded()) D->SetStaticMesh(Cube.Object);
		D->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		D->SetCastShadow(false);
		const float Cell = 22.f;
		D->SetRelativeLocation(FVector(((i % 5) - 2) * Cell, 0.f, ((i / 5) - 0.5f) * Cell));
		D->SetRelativeScale3D(FVector(Cell * 0.88f / 100.f, Cell * 0.88f / 100.f, Cell * 0.88f / 100.f));
		Dots.Add(D);
	}
}

void AFCNekoCorePickup::BeginPlay()
{
	Super::BeginPlay();
	Base = GetActorLocation();
	if (UMaterialInterface* Solid = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/FinalCut/Materials/M_SolidUnlit.M_SolidUnlit")))
		for (UStaticMeshComponent* D : Dots)
		{
			UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Solid, D);
			M->SetVectorParameterValue(TEXT("Color"), FCUI::ColAccent);
			D->SetMaterial(0, M);
			D->SetRenderCustomDepth(true); D->SetCustomDepthStencilValue(1);
		}
}

void AFCNekoCorePickup::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	DeltaTime = FMath::Clamp(FMath::IsFinite(DeltaTime) ? DeltaTime : 0.f, 0.f, 1.f / 30.f);
	Age += DeltaTime;
	Pivot->SetRelativeRotation(FRotator(0.f, Age * 180.f, 0.f));
	SetActorLocation(Base + FVector(0, 0, 8.f * FMath::Sin(Age * 3.f)));
	if (bCollected) return;
	if (const AFCPencilCharacter* P = Cast<AFCPencilCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
	{
		const FVector D = P->GetActorLocation() - Base;
		if (FVector(D.X, 0.f, D.Z).Size() < PickupRadius) Collect();
	}
}

void AFCNekoCorePickup::Collect()
{
	if (bCollected) return;
	bCollected = true;
	if (AFCPencilCharacter* P = Cast<AFCPencilCharacter>(UGameplayStatics::GetPlayerPawn(this, 0))) P->GrantNekoCore();
	UFCHUDWidget::NotifyText(GetActorLocation() + FVector(0, 0, 150.f), TEXT("NEKO CORE!"), FCUI::ColAccent, 1.5f);
	Destroy();
}
