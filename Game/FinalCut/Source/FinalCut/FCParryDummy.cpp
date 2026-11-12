#include "FCParryDummy.h"
#include "FCPencilCharacter.h"
#include "FCSwingComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/StaticMesh.h"

static const float ArmIdle = -30.f, ArmRaised = 110.f, ArmStruck = -50.f;
static const FLinearColor BaseCol(0.15f, 0.45f, 0.9f, 1.f), AccentCol(1.f, 0.3f, 0.02f, 1.f);

AFCParryDummy::AFCParryDummy()
{
	ArmPivot = CreateDefaultSubobject<USceneComponent>(TEXT("ArmPivot"));
	ArmPivot->SetupAttachment(RootComponent);
	ArmPivot->SetRelativeLocation(FVector(0, 40, 40));
	Arm = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Arm"));
	Arm->SetupAttachment(ArmPivot);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (Cube.Succeeded()) Arm->SetStaticMesh(Cube.Object);
	Arm->SetRelativeScale3D(FVector(0.9f, 0.12f, 0.12f));
	Arm->SetRelativeLocation(FVector(45.f, 0, 0));
	Arm->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Label->SetText(FText::FromString(TEXT("DMG 0")));
}

void AFCParryDummy::BeginPlay()
{
	Super::BeginPlay();
	if (UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
	{
		MID = UMaterialInstanceDynamic::Create(M, this);
		Body->SetMaterial(0, MID);
		Arm->SetMaterial(0, MID);
		SetColor(BaseCol);
	}
}

void AFCParryDummy::SetColor(const FLinearColor& C)
{
	if (MID) { MID->SetVectorParameterValue(TEXT("Color"), C); }
}

void AFCParryDummy::OnParried(float StaggerTime)
{
	StaggerLen = StaggerTime; SetPhase(EPhase::Stagger); bResolved = true;
	SetColor(BaseCol);
}

void AFCParryDummy::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);  // hit reaction springs
	AFCPencilCharacter* P = Cast<AFCPencilCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	PhaseT += DeltaTime;
	float ArmPitch = ArmIdle;
	switch (Phase)
	{
	case EPhase::Idle:
		if (PhaseT >= IdleTime)
		{
			if (P) FaceSign = P->GetActorLocation().X >= GetActorLocation().X ? 1.f : -1.f;
			SetPhase(EPhase::Telegraph);
		}
		break;
	case EPhase::Telegraph:
	{
		const float A = FMath::Clamp(PhaseT / TelegraphTime, 0.f, 1.f);
		ArmPitch = FMath::Lerp(ArmIdle, ArmRaised, A * A * (3.f - 2.f * A));
		const float Pulse = 0.5f + 0.5f * FMath::Sin(PhaseT * (14.f + 30.f * A));  // flashes faster toward the strike
		SetColor(FMath::Lerp(BaseCol, AccentCol, FMath::Clamp(0.4f + 0.6f * Pulse, 0.f, 1.f)));
		if (PhaseT >= TelegraphTime) { SetPhase(EPhase::Strike); bResolved = false; }
		break;
	}
	case EPhase::Strike:
	{
		ArmPitch = FMath::Lerp(ArmRaised, ArmStruck, FMath::Clamp(PhaseT / StrikeTime, 0.f, 1.f));
		SetColor(AccentCol);
		if (!bResolved && P)
		{
			const FVector D = P->GetActorLocation() - GetActorLocation();
			if (FMath::Abs(D.X) < RangeX && FMath::Abs(D.Z) < 200.f)
			{
				float Stagger = 0.f;
				if (P->Swing && P->Swing->TryParry(this, Stagger)) OnParried(Stagger);
				else if (PhaseT >= StrikeTime) { bResolved = true; P->OnStruck(FVector(D.X, 0, 0)); }
			}
		}
		if (Phase == EPhase::Strike && PhaseT >= StrikeTime) { SetPhase(EPhase::Recovery); SetColor(BaseCol); }
		break;
	}
	case EPhase::Recovery:
		ArmPitch = FMath::Lerp(ArmStruck, ArmIdle, FMath::Clamp(PhaseT / RecoveryTime, 0.f, 1.f));
		if (PhaseT >= RecoveryTime) SetPhase(EPhase::Idle);
		break;
	case EPhase::Stagger:
		ArmPitch = -80.f;
		if (PhaseT >= StaggerLen) SetPhase(EPhase::Idle);
		break;
	}
	ArmPivot->SetRelativeRotation(FRotator(ArmPitch, FaceSign > 0.f ? 0.f : 180.f, 0.f));

	// Stagger: tilt the body back (away from the facing side), pivoting about the feet.
	TiltBlend = FMath::FInterpTo(TiltBlend, Phase == EPhase::Stagger ? 1.f : 0.f, DeltaTime, 12.f);
	const FRotator Tilt(FaceSign * 22.f * TiltBlend, 0.f, 0.f);
	Body->SetRelativeRotation(Tilt);
	Body->SetRelativeLocation(Tilt.RotateVector(FVector(0, 0, 90.f)) - FVector(0, 0, 90.f));  // absolute, not accumulated
}
