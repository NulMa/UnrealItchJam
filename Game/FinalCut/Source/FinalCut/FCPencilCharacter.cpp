#include "FCPencilCharacter.h"
#include "FCSwingComponent.h"
#include "FCDotWeapon.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "FCSpriteComponent.h"
#include "Engine/Texture2D.h"
#include "Engine/StaticMesh.h"
#include "Engine/Engine.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Misc/App.h"
#include "UObject/ConstructorHelpers.h"

AFCPencilCharacter::AFCPencilCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	GetCapsuleComponent()->InitCapsuleSize(30.f, 45.f);  // radius 30, height 90
	bUseControllerRotationYaw = false;

	UCharacterMovementComponent* M = GetCharacterMovement();
	M->bOrientRotationToMovement = false;
	M->MaxWalkSpeed = 600.f;
	M->JumpZVelocity = 700.f;
	M->AirControl = 0.6f;
	M->SetPlaneConstraintEnabled(true);
	M->SetPlaneConstraintNormal(FVector(0.f, 1.f, 0.f));  // lock to the XZ play plane

	Sprite = CreateDefaultSubobject<UFCSpriteComponent>(TEXT("Sprite"));
	Sprite->SetupAttachment(GetCapsuleComponent());
	Sprite->bPivotBottom = true;
	Sprite->SetAnchor(FVector(0.f, 0.f, -45.f));  // sprite bottom = capsule bottom
	static ConstructorHelpers::FObjectFinder<UTexture2D> TI(TEXT("/Game/AniDoodle/Sprites/Pencilius_Idle.Pencilius_Idle"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> TR(TEXT("/Game/AniDoodle/Sprites/Pencilius_Run.Pencilius_Run"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> TJ(TEXT("/Game/AniDoodle/Sprites/Pencilius_Jump_Jumping.Pencilius_Jump_Jumping"));
	if (TI.Succeeded()) TexIdle = TI.Object;
	if (TR.Succeeded()) TexRun = TR.Object;
	if (TJ.Succeeded()) TexJump = TJ.Object;


	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(GetCapsuleComponent());
	Camera->SetUsingAbsoluteRotation(true);
	Camera->SetRelativeLocation(CamBase);
	Camera->SetWorldRotation(FRotator(-5.f, 90.f, 0.f));
	Camera->SetFieldOfView(50.f);
	Camera->bUsePawnControlRotation = false;

	Swing = CreateDefaultSubobject<UFCSwingComponent>(TEXT("Swing"));
}

void AFCPencilCharacter::BeginPlay()
{
	Super::BeginPlay();
	GetCharacterMovement()->SetPlaneConstraintOrigin(GetActorLocation());
	Weapon = GetWorld()->SpawnActor<AFCDotWeapon>(GetActorLocation(), FRotator::ZeroRotator);
	Swing->SetWeapon(Weapon);
	SelectPreset(0);
}

void AFCPencilCharacter::SelectPreset(int32 Index)
{
	if (!Weapon) return;
	PresetIdx = Index;
	Weapon->BuildPreset(Index);
	Swing->ResetToRest();
}

void AFCPencilCharacter::SetupPlayerInputComponent(UInputComponent* In)
{
	Super::SetupPlayerInputComponent(In);
	In->BindKey(EKeys::A, IE_Pressed, this, &AFCPencilCharacter::LeftDown);
	In->BindKey(EKeys::A, IE_Released, this, &AFCPencilCharacter::LeftUp);
	In->BindKey(EKeys::D, IE_Pressed, this, &AFCPencilCharacter::RightDown);
	In->BindKey(EKeys::D, IE_Released, this, &AFCPencilCharacter::RightUp);
	In->BindKey(EKeys::SpaceBar, IE_Pressed, this, &AFCPencilCharacter::JumpPressed);
	In->BindKey(EKeys::SpaceBar, IE_Released, this, &AFCPencilCharacter::JumpReleased);
	In->BindKey(EKeys::LeftShift, IE_Pressed, this, &AFCPencilCharacter::Dash);
	In->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &AFCPencilCharacter::SwingL);
	In->BindKey(EKeys::RightMouseButton, IE_Pressed, this, &AFCPencilCharacter::SwingR);
	In->BindKey(EKeys::MouseScrollUp, IE_Pressed, this, &AFCPencilCharacter::ZoomIn);
	In->BindKey(EKeys::MouseScrollDown, IE_Pressed, this, &AFCPencilCharacter::ZoomOut);
	In->BindKey(EKeys::One, IE_Pressed, this, &AFCPencilCharacter::P1);
	In->BindKey(EKeys::Two, IE_Pressed, this, &AFCPencilCharacter::P2);
	In->BindKey(EKeys::Three, IE_Pressed, this, &AFCPencilCharacter::P3);
	In->BindKey(EKeys::Four, IE_Pressed, this, &AFCPencilCharacter::P4);
}

void AFCPencilCharacter::Dash()
{
	const float Now = GetWorld()->GetRealTimeSeconds();
	if (Now - LastDashTime < DashCooldown) return;
	LastDashTime = Now;
	const float Move = (bRightHeld ? 1.f : 0.f) - (bLeftHeld ? 1.f : 0.f);
	const float Dir = Move != 0.f ? Move : (bFacingRight ? 1.f : -1.f);
	LaunchCharacter(FVector(Dir * DashSpeed, 0.f, 0.f), true, false);
}

void AFCPencilCharacter::SwingL() { Swing->RequestSwing(false); }
void AFCPencilCharacter::SwingR() { Swing->RequestSwing(true); }

void AFCPencilCharacter::AddCameraShake(float AmpCm, float Duration)
{
	if (AmpCm >= ShakeAmp * (ShakeLeft / ShakeDur)) { ShakeAmp = AmpCm; ShakeDur = FMath::Max(Duration, 0.01f); ShakeLeft = ShakeDur; }
}

void AFCPencilCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	AddMovementInput(FVector(1.f, 0.f, 0.f), (bRightHeld ? 1.f : 0.f) - (bLeftHeld ? 1.f : 0.f));

	// Facing: mouse projected onto the play plane (Y = actor Y).
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		FVector O, D;
		if (PC->DeprojectMousePositionToWorld(O, D) && FMath::Abs(D.Y) > KINDA_SMALL_NUMBER)
			bFacingRight = (O + D * ((GetActorLocation().Y - O.Y) / D.Y)).X >= GetActorLocation().X;
	}

	// Camera shake: decaying random offset in real time (unaffected by hit-stop dilation).
	FVector Shake = FVector::ZeroVector;
	if (ShakeLeft > 0.f)
	{
		ShakeLeft = FMath::Max(0.f, ShakeLeft - FApp::GetDeltaTime());
		const float A = ShakeAmp * ShakeLeft / ShakeDur;
		Shake = FVector(FMath::FRandRange(-A, A), 0.f, FMath::FRandRange(-A, A));
	}
	CamDist = FMath::FInterpTo(CamDist, CamDistTarget, FApp::GetDeltaTime(), 8.f);
	CamBase.Y = -CamDist;
	Camera->SetRelativeLocation(CamBase + Shake);
	UpdateSprite();

	if (Weapon && GEngine)
	{
		GEngine->AddOnScreenDebugMessage(1000, 0.f, FColor::Cyan, FString::Printf(
			TEXT("[%d] %s   M %.1f kg  I %.3f kg m2  R %.2f m\nomega %.1f rad/s   tip speed %.1f m/s\nlast: %s\nKeys: A/D move, Space jump, Shift dash, LMB/RMB swing, 1-4 weapon"),
			PresetIdx + 1, *Weapon->PresetName, Weapon->Mass, Weapon->Inertia, Weapon->Reach,
			Swing->GetOmega(), Swing->GetTipSpeed(), *Swing->GetLastHitText()));
	}
}

void AFCPencilCharacter::UpdateSprite()
{
	UTexture2D* T = TexIdle; int32 Frames = 2;
	if (GetCharacterMovement()->IsFalling()) { T = TexJump; Frames = 2; }
	else if (FMath::Abs(GetVelocity().X) > 20.f) { T = TexRun; Frames = 3; }
	Sprite->SetSprite(T, Frames, 8.f);
	Sprite->SetFlip(bFacingRight != bSpriteFacesRight);
}
