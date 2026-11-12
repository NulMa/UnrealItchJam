#include "FCPencilCharacter.h"
#include "FCSwingComponent.h"
#include "FCSound.h"
#include "FCDotWeapon.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "FCSpriteComponent.h"
#include "FCHittable.h"
#include "Engine/Texture2D.h"
#include "Engine/StaticMesh.h"
#include "Engine/Engine.h"
#include "DrawDebugHelpers.h"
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
	M->MaxWalkSpeed = 800.f;
	M->MaxAcceleration = 8000.f;
	M->BrakingDecelerationWalking = 8000.f;
	M->GroundFriction = 10.f;
	M->bUseSeparateBrakingFriction = false;
	M->GravityScale = 2.6f;
	M->JumpZVelocity = 1250.f;
	M->AirControl = 0.85f;
	M->BrakingDecelerationFalling = 2500.f;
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
	static ConstructorHelpers::FObjectFinder<UTexture2D> TA(TEXT("/Game/AniDoodle/Sprites/Pencilius_Attack_1.Pencilius_Attack_1"));
	if (TA.Succeeded()) TexAttack = TA.Object;


	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(GetCapsuleComponent());
	Camera->SetUsingAbsoluteRotation(true);
	Camera->SetUsingAbsoluteLocation(true);  // lag/look-ahead handled manually
	Camera->SetWorldRotation(FRotator(0.f, -90.f, 0.f));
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
	In->BindKey(EKeys::LeftMouseButton, IE_Released, this, &AFCPencilCharacter::SwingLUp);
	In->BindKey(EKeys::RightMouseButton, IE_Released, this, &AFCPencilCharacter::SwingRUp);
	In->BindKey(EKeys::RightMouseButton, IE_Pressed, this, &AFCPencilCharacter::SwingR);
	In->BindKey(EKeys::MouseScrollUp, IE_Pressed, this, &AFCPencilCharacter::ZoomIn);
	In->BindKey(EKeys::MouseScrollDown, IE_Pressed, this, &AFCPencilCharacter::ZoomOut);
	In->BindKey(EKeys::H, IE_Pressed, this, &AFCPencilCharacter::ToggleDebug);
	In->BindKey(EKeys::One, IE_Pressed, this, &AFCPencilCharacter::P1);
	In->BindKey(EKeys::Two, IE_Pressed, this, &AFCPencilCharacter::P2);
	In->BindKey(EKeys::Three, IE_Pressed, this, &AFCPencilCharacter::P3);
	In->BindKey(EKeys::Four, IE_Pressed, this, &AFCPencilCharacter::P4);
}

void AFCPencilCharacter::ToggleDebug() { GFCDebugHitboxes = !GFCDebugHitboxes; }

void AFCPencilCharacter::Dash()
{
	const float Now = GetWorld()->GetRealTimeSeconds();
	if (Now - LastDashTime < DashCooldown || DashLeft > 0.f) return;
	LastDashTime = Now;
	const float Move = (bRightHeld ? 1.f : 0.f) - (bLeftHeld ? 1.f : 0.f);
	DashDir = Move != 0.f ? Move : (bFacingRight ? 1.f : -1.f);
	DashLeft = DashTime;
	bInvulnerable = true;
	UCharacterMovementComponent* M = GetCharacterMovement();
	M->MaxWalkSpeed = DashSpeed;
	M->GravityScale = 0.f;
	M->Velocity = FVector(DashDir * DashSpeed, 0.f, 0.f);
}

void AFCPencilCharacter::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);
	bJumpedSinceGround = false; bJumpCut = false;
	Squash(1.25f, 0.8f);
	if (-FallSpeedMin > 600.f) FFCSound::Play2D(this, TEXT("land"), 5, FMath::Clamp(0.4f + 0.6f * (-FallSpeedMin - 600.f) / 1200.f, 0.4f, 1.f), 1.f);
	FallSpeedMin = 0.f;
}

void AFCPencilCharacter::SwingL() { Swing->LeftPressed(); }
void AFCPencilCharacter::SwingLUp() { Swing->LeftReleased(); }
void AFCPencilCharacter::SwingR() { Swing->RightPressed(); }
void AFCPencilCharacter::SwingRUp() {}
void AFCPencilCharacter::TestParryPress() { Swing->RightPressed(); }
void AFCPencilCharacter::TestSwingPress() { Swing->LeftPressed(); }
void AFCPencilCharacter::TestSwingRelease() { Swing->LeftReleased(); }

void AFCPencilCharacter::OnStruck(const FVector& KnockDir)
{
	if (bInvulnerable) return;
	HurtLeft = 0.25f;
	Sprite->SetTint(FLinearColor(1.f, 0.15f, 0.15f, 1.f));
	DrawDebugString(GetWorld(), GetActorLocation() + FVector(0, 0, 130.f), TEXT("HIT"), nullptr, FColor::Red, 1.f, true, 1.5f);
	LaunchCharacter(FVector(KnockDir.X >= 0.f ? 1.f : -1.f, 0.f, 0.f) * 450.f + FVector(0, 0, 150.f), true, true);
	AddCameraShake(6.f, 0.15f);
}

void AFCPencilCharacter::AddCameraShake(float AmpCm, float Duration)
{
	if (AmpCm >= ShakeAmp * (ShakeLeft / ShakeDur)) { ShakeAmp = AmpCm; ShakeDur = FMath::Max(Duration, 0.01f); ShakeLeft = ShakeDur; }
}

void AFCPencilCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	DeltaTime = FMath::Clamp(FMath::IsFinite(DeltaTime) ? DeltaTime : 0.f, 0.f, 1.f / 30.f);
	UCharacterMovementComponent* M = GetCharacterMovement();
	if (M->IsFalling()) FallSpeedMin = FMath::Min(FallSpeedMin, M->Velocity.Z); else FallSpeedMin = 0.f;
	const float Move = (bRightHeld ? 1.f : 0.f) - (bLeftHeld ? 1.f : 0.f);

	// Dash: fixed-duration horizontal burst, no gravity, i-frames.
	if (DashLeft > 0.f)
	{
		DashLeft -= DeltaTime;
		if (DashTime - DashLeft >= IFrameTime) bInvulnerable = false;  // short i-frames at the start of the dash
		M->Velocity.X = DashDir * DashSpeed; M->Velocity.Z = 0.f;
		AddMovementInput(FVector(1.f, 0.f, 0.f), DashDir);
		if (DashLeft <= 0.f)
		{
			DashLeft = 0.f; bInvulnerable = false;
			M->MaxWalkSpeed = WalkSpeed; M->GravityScale = BaseGravityScale;
			M->Velocity.X = DashDir * WalkSpeed;
		}
	}
	else AddMovementInput(FVector(1.f, 0.f, 0.f), Move);

	// Jump: buffer + coyote time + variable height.
	const bool bGround = M->IsMovingOnGround();
	if (bGround) { CoyoteLeft = CoyoteTime; bJumpedSinceGround = false; }
	else CoyoteLeft = FMath::Max(0.f, CoyoteLeft - DeltaTime);
	JumpBufferLeft = FMath::Max(0.f, JumpBufferLeft - DeltaTime);
	if (JumpBufferLeft > 0.f && DashLeft <= 0.f && (bGround || (CoyoteLeft > 0.f && !bJumpedSinceGround)))
	{
		LaunchCharacter(FVector(0.f, 0.f, M->JumpZVelocity), false, true);
		JumpBufferLeft = 0.f; CoyoteLeft = 0.f; bJumpedSinceGround = true; bJumpCut = false;
		Squash(0.85f, 1.2f);
	}
	if (!bGround && !bJumpHeld && !bJumpCut && bJumpedSinceGround && M->Velocity.Z > 0.f && DashLeft <= 0.f)
	{
		M->Velocity.Z *= JumpCutMul; bJumpCut = true;
	}

	// Facing: mouse projected onto the play plane (Y = actor Y).
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		FVector O, D;
		if (PC->DeprojectMousePositionToWorld(O, D) && FMath::Abs(D.Y) > KINDA_SMALL_NUMBER)
			bFacingRight = (O + D * ((GetActorLocation().Y - O.Y) / D.Y)).X >= GetActorLocation().X;
	}

	// Camera: lag + look-ahead, floor line ~30% from the bottom; shake in real time.
	float RealDt = FApp::GetDeltaTime();
	RealDt = FMath::Clamp(FMath::IsFinite(RealDt) ? RealDt : 0.f, 0.f, 1.f / 30.f);
	FVector Shake = FVector::ZeroVector;
	if (ShakeLeft > 0.f)
	{
		ShakeLeft = FMath::Max(0.f, ShakeLeft - RealDt);
		const float A = ShakeAmp * ShakeLeft / ShakeDur;
		Shake = FVector(FMath::FRandRange(-A, A), 0.f, FMath::FRandRange(-A, A));
	}
	CamDist = FMath::FInterpTo(CamDist, CamDistTarget, RealDt, 8.f);
	const FVector Loc = GetActorLocation();
	const FVector Target(Loc.X + (bFacingRight ? CamLookAhead : -CamLookAhead), Loc.Y + CamDist, Loc.Z + CamDist * 0.086f);
	if (!bCamInit) { CamPos = Target; bCamInit = true; }
	CamPos = FMath::VInterpTo(CamPos, Target, RealDt, CamLag);
	if (!FMath::IsFinite(CamPos.X) || !FMath::IsFinite(CamPos.Y) || !FMath::IsFinite(CamPos.Z)) CamPos = Target;
	if (!FMath::IsFinite(CamDist)) CamDist = CamDistTarget;
	if (!FMath::IsFinite(Shake.X) || !FMath::IsFinite(Shake.Z)) Shake = FVector::ZeroVector;
	CamPos.Y = Target.Y;
	CamKick *= FMath::Exp(-RealDt * 18.f);
	if (!FMath::IsFinite(CamKick.X) || !FMath::IsFinite(CamKick.Z)) CamKick = FVector::ZeroVector;
	Camera->SetWorldLocation(CamPos + Shake + CamKick);
	UpdateSprite();
	if (HurtLeft > 0.f) { HurtLeft -= RealDt; if (HurtLeft <= 0.f) Sprite->SetTint(FLinearColor::White); }

	// Squash/stretch eases back to 1 in ~0.12 s.
	const float K = 1.f - FMath::Exp(-RealDt * 25.f);
	SquashX = FMath::Lerp(SquashX, 1.f, K); SquashY = FMath::Lerp(SquashY, 1.f, K);
	if (!FMath::IsFinite(SquashX) || !FMath::IsFinite(SquashY)) { SquashX = SquashY = 1.f; }
	SquashX = FMath::Clamp(SquashX, 0.3f, 2.f); SquashY = FMath::Clamp(SquashY, 0.3f, 2.f);
	Sprite->SetScaleMul(FVector2D(SquashX, SquashY));

	if (Weapon && GEngine)
	{
		GEngine->AddOnScreenDebugMessage(1000, 0.f, FColor::Cyan, FString::Printf(
			TEXT("[%d] %s   M %.1f kg  I %.3f kg m2  R %.2f m\nomega %.1f rad/s   tip speed %.1f m/s\nstate: %s   charge %.0f%%\nlast: %s\n%s\niframes %d   debug(H) %d\nKeys: A/D move, Space jump, Shift dash, LMB tap swing (down/up combo), LMB hold charge, RMB parry (window starts on press; watch weapon flash), 1-4 weapon, H hitboxes"),
			PresetIdx + 1, *Weapon->PresetName, Weapon->Mass, Weapon->Inertia, Weapon->Reach,
			Swing->GetOmega(), Swing->GetTipSpeed(), *Swing->GetStateText(), Swing->GetCharge() * 100.f, *Swing->GetLastHitText(), *Swing->GetPhaseText(), bInvulnerable ? 1 : 0, GFCDebugHitboxes ? 1 : 0));
	}
}

void AFCPencilCharacter::UpdateSprite()
{
	UTexture2D* T = TexIdle; int32 Frames = 2; float Fps = 8.f;
	if (GetCharacterMovement()->IsFalling()) { T = TexJump; Frames = 2; }
	else if (FMath::Abs(GetVelocity().X) > 20.f) { T = TexRun; Frames = 3; }
	float LeanTarget = 0.f;
	if (TexAttack && Swing && Swing->IsAttackPose())
	{
		T = TexAttack; Frames = 3; Fps = 3.f / FMath::Max(0.05f, Swing->GetAttackPoseDur());  // plays once over strike+hold
		LeanTarget = 5.f * Swing->GetLeanAlpha();
	}
	LeanDeg = FMath::Lerp(LeanDeg, LeanTarget, 1.f - FMath::Exp(-FApp::GetDeltaTime() * 30.f));
	Sprite->SetTiltDeg(LeanDeg * (bFacingRight ? 1.f : -1.f));
	Sprite->SetSprite(T, Frames, Fps);
	Sprite->SetFlip(bFacingRight != bSpriteFacesRight);
}

void AFCPencilCharacter::AddCameraKick(const FVector& Dir, float AmpCm)
{
	const FVector D = FVector(Dir.X, 0.f, Dir.Z).GetSafeNormal();
	CamKick = D * AmpCm;
}
