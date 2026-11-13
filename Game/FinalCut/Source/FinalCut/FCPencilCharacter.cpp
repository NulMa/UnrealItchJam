#include "FCPencilCharacter.h"
#include "FCFxComponent.h"
#include "FCSwingComponent.h"
#include "FCSound.h"
#include "FCDotWeapon.h"
#include "FCWeaponEditorWidget.h"
#include "FCHUDWidget.h"
#include "FCMenuWidget.h"
#include "FCDummyTarget.h"
#include "Kismet/KismetSystemLibrary.h"
#include "FCUIStyle.h"
#include "Blueprint/UserWidget.h"
#include "FCNekormancerProp.h"
#include "FCCat.h"
#include "FCNekoCorePickup.h"
#include "FCParryDummy.h"
#include "FCProgressSave.h"
#include "FCStageShow.h"
#include "FCLevelFlow.h"
#include "FCProgression.h"  // [H3]
#include "GameFramework/GameModeBase.h"
#include "EngineUtils.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Kismet/GameplayStatics.h"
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
	Sprite->SetCustomDepthStencilValue(2);  // stencil 2 = player: revealed as a silhouette when occluded (PP_InkOutline)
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
	Camera->SetFieldOfView(32.f);  // narrow FOV: flatter, less 3D perspective
	Camera->bUsePawnControlRotation = false;

	Swing = CreateDefaultSubobject<UFCSwingComponent>(TEXT("Swing"));
	Fx = CreateDefaultSubobject<UFCFxComponent>(TEXT("Fx"));
}

void AFCPencilCharacter::BeginPlay()
{
	Super::BeginPlay();
	StartLoc = GetActorLocation();
	H3ApplyProgression();  // [H3] max HP upgrade
	PlayerHP = MaxPlayerHP;
	GetCharacterMovement()->SetPlaneConstraintOrigin(GetActorLocation());
	Weapon = GetWorld()->SpawnActor<AFCDotWeapon>(GetActorLocation(), FRotator::ZeroRotator);
	Swing->SetWeapon(Weapon);
	SelectPreset(0);
	LoadProgress();
	Sprite->SetTranslucentSortPriority(20);  // the player always draws over boss hands / projectiles (translucent sprites), never hidden by them
	Sprite->EnableRim(1.08f, FLinearColor(0.f, 0.f, 0.f, 1.f));

	// ---- Map awareness: Lvl_Rehearsal = title + tutorial; Lvl_Spike = Scene 1 arena ----
	{
		const AGameModeBase* GM = GetWorld() ? GetWorld()->GetAuthGameMode() : nullptr;
		const FString Opts = GM ? GM->OptionsString : FString();
		const bool bFromReh = UGameplayStatics::HasOption(Opts, FCLevelFlow::OptFromRehearsal());
		const bool bNoTitle = UGameplayStatics::HasOption(Opts, FCLevelFlow::OptNoTitle());
		// Stage map entered from the rehearsal map (or a finished rehearsal while the rehearsal map exists): no title, no tutorial.
		// Lvl_Spike opened directly with nothing else to go on keeps the old combined behaviour (title + rehearsal here).
		bMadangExists = FCLevelFlow::MadangMapExists();
		const bool bMadang = FCLevelFlow::IsMadangMap(this);
		if (bMadang) SceneNum = 2;
		// Scene 2 courtyard: always straight into the arena (same as Lvl_Spike reached from the rehearsal).
		if (bMadang || (FCLevelFlow::IsStageMap(this) && (bFromReh || (bRehearsalEverDone && FCLevelFlow::RehearsalMapExists()))))
		{
			Menu = EFCMenu::None;
			Flow = EFCFlow::Scene1;          // blocks rehearsal logic until EnterScene1 runs on the first tick (boss/stage show exist by then)
			bDirectArenaPending = true;
		}
		else if (bNoTitle) Menu = EFCMenu::None;
		UE_LOG(LogTemp, Log, TEXT("FC: map %s opts '%s' -> %s"), *FCLevelFlow::CurrentMapName(this), *Opts, bDirectArenaPending ? TEXT("direct arena") : (Menu == EFCMenu::None ? TEXT("no title") : TEXT("title")));
	}
	if (FCLevelFlow::bTransitionInPending)
	{
		FCLevelFlow::bTransitionInPending = false;
		bTransInBlock = true; TransInBlockEnd = FPlatformTime::Seconds() + 3.0;
		EnsureHUD();
		UFCHUDWidget::NotifyTransitionIn();  // starts black; if the HUD does not exist yet it is picked up by the HUD's Initialize
	}
}

void AFCPencilCharacter::SelectPreset(int32 Index)
{
	if (!Weapon) return;
	PresetIdx = Index;
	Weapon->BuildPreset(Index);
	Swing->ResetToRest();
	if (bProgressLoaded) SaveProgress();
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
	In->BindKey(EKeys::F2, IE_Pressed, this, &AFCPencilCharacter::ToggleDebugText);
	In->BindKey(EKeys::One, IE_Pressed, this, &AFCPencilCharacter::P1);
	In->BindKey(EKeys::Two, IE_Pressed, this, &AFCPencilCharacter::P2);
	In->BindKey(EKeys::Three, IE_Pressed, this, &AFCPencilCharacter::P3);
	In->BindKey(EKeys::Four, IE_Pressed, this, &AFCPencilCharacter::P4);
	In->BindKey(EKeys::R, IE_Pressed, this, &AFCPencilCharacter::KeyR);
	In->BindKey(EKeys::E, IE_Pressed, this, &AFCPencilCharacter::KeyE);
	In->BindKey(EKeys::Zero, IE_Pressed, this, &AFCPencilCharacter::Key0);
	In->BindKey(EKeys::Enter, IE_Pressed, this, &AFCPencilCharacter::KeyEnter).bExecuteWhenPaused = true;
	In->BindKey(EKeys::BackSpace, IE_Pressed, this, &AFCPencilCharacter::KeyBackspace);
	In->BindKey(EKeys::Tab, IE_Pressed, this, &AFCPencilCharacter::ToggleWeaponEditor).bExecuteWhenPaused = true;
	In->BindKey(EKeys::Escape, IE_Pressed, this, &AFCPencilCharacter::KeyEscape).bExecuteWhenPaused = true;
	In->BindKey(EKeys::P, IE_Pressed, this, &AFCPencilCharacter::KeyEscape).bExecuteWhenPaused = true;
	In->BindKey(EKeys::Up, IE_Pressed, this, &AFCPencilCharacter::KeyUp).bExecuteWhenPaused = true;
	In->BindKey(EKeys::W, IE_Pressed, this, &AFCPencilCharacter::KeyUp).bExecuteWhenPaused = true;
	In->BindKey(EKeys::Down, IE_Pressed, this, &AFCPencilCharacter::KeyDown).bExecuteWhenPaused = true;
	In->BindKey(EKeys::S, IE_Pressed, this, &AFCPencilCharacter::KeyDown).bExecuteWhenPaused = true;
}

void AFCPencilCharacter::ToggleDebug() { GFCDebugHitboxes = !GFCDebugHitboxes; }
void AFCPencilCharacter::ToggleDebugText() { GFCDebugText = !GFCDebugText; }

void AFCPencilCharacter::Dash()
{
	if (IsInputBlocked()) return;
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
	if (Fx && -FallSpeedMin > 250.f) Fx->SpawnDust(GetActorLocation() - FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - 3.f), 0.f, bReducedEffects ? 2 : 3);
	if (-FallSpeedMin > 600.f) FFCSound::Play2D(this, TEXT("land"), 5, FMath::Clamp(0.4f + 0.6f * (-FallSpeedMin - 600.f) / 1200.f, 0.4f, 1.f), 1.f);
	FallSpeedMin = 0.f;
}

void AFCPencilCharacter::SwingL() { if (!IsInputBlocked()) Swing->LeftPressed(); }
void AFCPencilCharacter::SwingLUp() { Swing->LeftReleased(); }
void AFCPencilCharacter::SwingR() { if (!IsInputBlocked()) Swing->RightPressed(); }
void AFCPencilCharacter::SwingRUp() {}
void AFCPencilCharacter::TestParryPress() { Swing->RightPressed(); }
void AFCPencilCharacter::TestSwingPress() { Swing->LeftPressed(); }
void AFCPencilCharacter::TestSwingRelease() { Swing->LeftReleased(); }

void AFCPencilCharacter::OnStruck(const FVector& KnockDir)
{
	if (bInvulnerable) return;
	HurtLeft = 0.25f;
	Sprite->SetTint(FLinearColor(1.f, 0.15f, 0.15f, 1.f));
	UFCHUDWidget::NotifyText(GetActorLocation() + FVector(0, 0, 130.f), TEXT("HIT"), FCUI::ColAccent, 0.8f);
	LaunchCharacter(FVector(KnockDir.X >= 0.f ? 1.f : -1.f, 0.f, 0.f) * 450.f + FVector(0, 0, 150.f), true, true);
	AddCameraShake(6.f, 0.15f);
}

bool AFCPencilCharacter::TakeHit(int32 Damage, const FVector& KnockDir)
{
	if (bDying || bInvulnerable || InvulLeft > 0.f || PlayerHP <= 0) return false;
	PlayerHP = FMath::Max(0, PlayerHP - FMath::Max(0, Damage));
	InvulLeft = 0.8f;
	FFCSound::Play2D(this, TEXT("hurt"), 5, 1.f, 1.f);
	OnStruck(FVector(KnockDir.X, 0.f, 0.f));
	AddCameraShake(10.f, 0.25f);
	UE_LOG(LogTemp, Log, TEXT("FC: player hit, HP %d/%d"), PlayerHP, MaxPlayerHP);
	if (PlayerHP <= 0) StartCut();
	return true;
}

void AFCPencilCharacter::StartCut()
{
	if (bDying) return;
	bDying = true;
	Flow = EFCFlow::Cut; bCutChoiceReady = false; bRetryAfterEditor = false;
	UE_LOG(LogTemp, Log, TEXT("FC: CUT! (take %d)"), TakeNumber);
	UFCHUDWidget::NotifyCut();
	FFCSound::PlayOne2D(this, TEXT("cut_glitch"), 1.f, 1.f);
	if (CutHandle.IsValid()) FTSTicker::GetCoreTicker().RemoveTicker(CutHandle);
	float Left = 0.6f;
	TWeakObjectPtr<AFCPencilCharacter> Self(this);
	CutHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Self, Left](float RealDt) mutable
	{
		if (!Self.IsValid()) return false;
		Left -= FMath::Min(RealDt, 0.05f);
		if (Left > 0.f) { UGameplayStatics::SetGlobalTimeDilation(Self.Get(), 0.05f); return true; }  // freeze frame
		Self->CutHandle.Reset();
		Self->bCutChoiceReady = true;  // stay frozen (dilation 0.05) until the player picks R / E
		return false;
	}), 0.f);
}

void AFCPencilCharacter::RestartTake()
{
	++TakeNumber;
	EnterScene1();
}

// (Re)enter the Scene 1 arena: full reset, player placed just inside the arena, boss awake, lock on, slate.
void AFCPencilCharacter::EnterScene1()
{
	CutHandle.Reset();
	UGameplayStatics::SetGlobalTimeDilation(this, 1.f);
	Flow = EFCFlow::Scene1; bArenaLocked = true; bCutChoiceReady = false; bRetryAfterEditor = false; WrapT = 0.f; bFlowXValid = false;
	PlayerHP = MaxPlayerHP; InvulLeft = 0.f; HurtLeft = 0.f; bDying = false;
	DashLeft = 0.f; bInvulnerable = false;
	UCharacterMovementComponent* M = GetCharacterMovement();
	M->MaxWalkSpeed = WalkSpeed; M->GravityScale = BaseGravityScale;
	M->StopMovementImmediately();
	SetActorLocation(FVector(ArenaSpawnX, StartLoc.Y, StartLoc.Z), false, nullptr, ETeleportType::TeleportPhysics);
	Sprite->SetTint(FLinearColor::White); Sprite->SetVisibility(true);
	if (Swing) Swing->ResetToRest();
	bCamInit = false;
	for (TActorIterator<AFCCat> It(GetWorld()); It; ++It) It->Destroy();
	FindBoss();
	SetRehearsalPropsActive(false);
	if (Boss.IsValid()) { Boss->ResetBoss(); if (!AFCStageShow::TryBeginEntrance(GetWorld())) Boss->SetDormant(false); }  // [StageShow] entrance wakes the boss
	UFCHUDWidget::NotifyTake(TakeNumber);
	UE_LOG(LogTemp, Log, TEXT("FC: Scene %d - Take %d"), SceneNum, TakeNumber);
}

// ------------------------------------------------------------------ take / scene flow
void AFCPencilCharacter::FindBoss()
{
	if (!Boss.IsValid()) for (TActorIterator<AFCNekormancerProp> It(GetWorld()); It; ++It) { Boss = *It; break; }
}

FString AFCPencilCharacter::GetFlowState() const
{
	switch (Flow)
	{
	case EFCFlow::Rehearsal: return FString::Printf(TEXT("Rehearsal_%c"), (TCHAR)(TEXT('a') + FMath::Clamp(RStep, 0, 5)));
	case EFCFlow::Scene1: return SceneNum == 2 ? TEXT("Scene2") : TEXT("Scene1");
	case EFCFlow::Cut: return TEXT("Cut");
	case EFCFlow::Wrap: return TEXT("Wrap");
	default: return TEXT("SceneSelect");
	}
}

void AFCPencilCharacter::CompleteStep(int32 I)
{
	if (Flow != EFCFlow::Rehearsal || RStep != I || I > 4) return;
	RDone[I] = true; RStep = I + 1;
	FFCSound::PlayOne2D(this, TEXT("hit_s_0"), 0.8f, 1.6f);
	UE_LOG(LogTemp, Log, TEXT("FC: rehearsal step %d done -> %s"), I, *GetFlowState());
}

void AFCPencilCharacter::SkipRehearsal()
{
	if (Flow != EFCFlow::Rehearsal) return;
	for (int32 i = 0; i < 5; ++i) RDone[i] = true;
	RStep = 5;
	UE_LOG(LogTemp, Log, TEXT("FC: rehearsal skipped"));
}

bool AFCPencilCharacter::WeaponHasCore() const
{
	if (!Weapon) return false;
	for (const FString& R : Weapon->Art) if (R.Contains(TEXT("k"))) return true;
	return false;
}

void AFCPencilCharacter::GrantNekoCore()
{
	const bool bNew = !bHasNekoCore;
	bHasNekoCore = true;
	if (bNew) { SaveProgress(); FFCSound::PlayOne2D(this, TEXT("hit_s_0"), 0.9f, 0.8f); }
}

void AFCPencilCharacter::EquipCoreTestWeapon()
{
	GrantNekoCore();
	FString Name;
	TArray<FString> Rows = AFCDotWeapon::PresetArt(1, Name);
	Rows.Add(TEXT("kkkkk..........."));
	Rows.Add(TEXT("kkkkk..........."));
	ApplyWeaponArt(Rows, TEXT("Core Sword"));
}

int32 AFCPencilCharacter::GetFriendlyCatCount() const
{
	int32 N = 0;
	for (TActorIterator<AFCCat> It(GetWorld()); It; ++It) if (It->IsFriendly()) ++N;
	return N;
}

void AFCPencilCharacter::CollectNekoCorePickups()
{
	for (TActorIterator<AFCNekoCorePickup> It(GetWorld()); It; ++It) It->Collect();
}

void AFCPencilCharacter::SpawnCoreCat(AActor* Target, float Dmg, int32 Stage)
{
	if (!Target || !WeaponHasCore()) return;
	const float Now = GetWorld()->GetTimeSeconds();
	if (Now < CoreCatCooldownEnd) return;
	CoreCatCooldownEnd = Now + 0.8f;
	FVector TP = Target->GetActorLocation();
	if (const AFCNekormancerProp* B = Cast<AFCNekormancerProp>(Target)) TP = B->GetBodyCenter();
	const FVector PL = GetActorLocation();
	const FVector Spawn(PL.X - (bFacingRight ? 1.f : -1.f) * 1800.f, PL.Y, PL.Z + 80.f);
	FActorSpawnParameters SP; SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AFCCat* C = GetWorld()->SpawnActor<AFCCat>(Spawn, FRotator::ZeroRotator, SP))
		C->InitFriendly(Spawn, FVector(TP.X, PL.Y, TP.Z), Dmg * 0.35f, Stage);
}

void AFCPencilCharacter::OnTargetHit(AActor* Target, bool bSlam, float Dmg, int32 Stage)
{
	if (bHasNekoCore && Dmg > 0.f && (Stage >= 1 || bSlam)) SpawnCoreCat(Target, Dmg, FMath::Max(Stage, 1));
	if (Flow != EFCFlow::Rehearsal) return;
	const bool bDummyB = Cast<AFCParryDummy>(Target) != nullptr;
	if (RStep == 1 && !bDummyB && Cast<AFCDummyTarget>(Target)) CompleteStep(1);
	else if (RStep == 2 && bSlam && Cast<AFCDummyTarget>(Target)) CompleteStep(2);
}

void AFCPencilCharacter::OnParrySuccess(AActor* Dummy)
{
	TriggerImpactFrame(Dummy ? Dummy->GetActorLocation() + FVector(0, 0, 80.f) : GetActorLocation());
	if (Flow == EFCFlow::Rehearsal && RStep == 3) CompleteStep(3);
}

// Player crossed x=+200 after the rehearsal: slate, boss wakes, wall closes behind.
void AFCPencilCharacter::StartScene1()
{
	if (Flow != EFCFlow::Rehearsal) return;
	RDone[5] = true;
	bRehearsalEverDone = true;
	SaveProgress();
	Flow = EFCFlow::Scene1; bArenaLocked = true; WrapT = 0.f;
	FindBoss();
	SetRehearsalPropsActive(false);
	if (Boss.IsValid()) { Boss->ResetBoss(); if (!AFCStageShow::TryBeginEntrance(GetWorld())) Boss->SetDormant(false); }  // [StageShow] entrance wakes the boss
	UFCHUDWidget::NotifyTake(TakeNumber);
	UE_LOG(LogTemp, Log, TEXT("FC: Scene 1 - Take %d (arena locked)"), TakeNumber);
}

void AFCPencilCharacter::ResetToRehearsal()
{
	CutHandle.Reset();
	UGameplayStatics::SetGlobalTimeDilation(this, 1.f);
	Flow = EFCFlow::Rehearsal; RStep = 0; for (bool& B : RDone) B = false;
	MoveAccum = 0.f; bFlowXValid = false; bArenaLocked = false; bCutChoiceReady = false; bRetryAfterEditor = false; WrapT = 0.f;
	TakeNumber = 1;
	PlayerHP = MaxPlayerHP; InvulLeft = 0.f; HurtLeft = 0.f; bDying = false;
	DashLeft = 0.f; bInvulnerable = false;
	UCharacterMovementComponent* M = GetCharacterMovement();
	M->MaxWalkSpeed = WalkSpeed; M->GravityScale = BaseGravityScale;
	M->StopMovementImmediately();
	SetActorLocation(StartLoc, false, nullptr, ETeleportType::TeleportPhysics);
	Sprite->SetTint(FLinearColor::White); Sprite->SetVisibility(true);
	if (Swing) Swing->ResetToRest();
	bCamInit = false;
	for (TActorIterator<AFCCat> It(GetWorld()); It; ++It) It->Destroy();
	FindBoss();
	SetRehearsalPropsActive(true);
	if (Boss.IsValid()) { Boss->ResetBoss(); Boss->SetDormant(true); }
	UFCHUDWidget::NotifyClearOverlays();
	UE_LOG(LogTemp, Log, TEXT("FC: back to rehearsal"));
}

void AFCPencilCharacter::ChooseSceneSelect(int32 Choice)
{
	if (Flow != EFCFlow::SceneSelect) return;
	if (Choice == 0)
	{
		if (FCLevelFlow::IsArenaMap(this) && FCLevelFlow::RehearsalMapExists() && !bMapTrans)
			BeginMapTransition(FCLevelFlow::RehearsalMapPath(), FString::Printf(TEXT("%s=1"), FCLevelFlow::OptNoTitle()), TEXT("SCENE 0"), TEXT("REHEARSAL"));
		else ResetToRehearsal();
	}
	else if (Choice == 1)
	{
		if (SceneNum == 2 && FCLevelFlow::StageMapExists() && !bMapTrans)  // (Scene Select is not reached in Lvl_Madang today; kept consistent)
			BeginMapTransition(FCLevelFlow::StageMapPath(), FString::Printf(TEXT("%s=1"), FCLevelFlow::OptFromRehearsal()), TEXT("SCENE 1"), TEXT("TAKE 1"));
		else { TakeNumber = 1; EnterScene1(); }
	}
	else if (Choice == 2)
	{
		if (IsScene2Unlocked()) ChooseScene2();
		else UE_LOG(LogTemp, Log, TEXT("FC: Scene 2 locked (clear Scene 1 first, map %s)"), bMadangExists ? TEXT("present") : TEXT("missing"));
	}
}

void AFCPencilCharacter::ChooseScene2()
{
	if (bMapTrans) return;
	if (!FCLevelFlow::MadangMapExists()) { UE_LOG(LogTemp, Warning, TEXT("FC: ChooseScene2: %s missing"), FCLevelFlow::MadangMapPath()); return; }
	if (bEditorOpen) { bRetryAfterEditor = false; CloseWeaponEditor(); }
	if (bMenuPaused) { bMenuPaused = false; UGameplayStatics::SetGamePaused(this, false); }
	if (Menu != EFCMenu::None) SetMenu(EFCMenu::None);
	TakeNumber = 1;
	BeginMapTransition(FCLevelFlow::MadangMapPath(), FString::Printf(TEXT("%s=1"), FCLevelFlow::OptNoTitle()), TEXT("SCENE 2"), FString::Printf(TEXT("TAKE %d"), TakeNumber));
}

void AFCPencilCharacter::EndingReturnToTitle()
{
	if (!bEndingShown || bMapTrans) return;
	SaveProgress();
	UGameplayStatics::SetGlobalTimeDilation(this, 1.f);
	if (FCLevelFlow::RehearsalMapExists())
	{
		bMapTrans = true;  // input stays blocked until the level is gone
		UGameplayStatics::OpenLevel(this, FName(FCLevelFlow::RehearsalMapPath()), true);  // no options: the rehearsal map shows its title screen
		return;
	}
	// No rehearsal map (dev setup): fall back to the in-map rehearsal + title.
	bEndingShown = false;
	UFCHUDWidget::NotifyEndingCard(false);
	ResetToRehearsal();
	SetMenu(EFCMenu::Title);
}

FString AFCPencilCharacter::GetBossName() const { return Boss.IsValid() ? Boss->Kit.DisplayName : FString(); }
int32 AFCPencilCharacter::GetBossPhase() const { return Boss.IsValid() ? (Boss->IsPhase2() ? 1 : 0) : -1; }
int32 AFCPencilCharacter::GetBeatIndex() const { return Boss.IsValid() ? Boss->GetBeatIndex() : -1; }

void AFCPencilCharacter::ChooseCut(int32 Choice)
{
	if (Flow != EFCFlow::Cut || !bCutChoiceReady) return;
	if (Choice == 0) RestartTake();
	else
	{
		bRetryAfterEditor = true;
		OpenWeaponEditor();
		if (!bEditorOpen) { bRetryAfterEditor = false; RestartTake(); }
	}
}

void AFCPencilCharacter::ForceBossDefeat()
{
	if (Flow == EFCFlow::Rehearsal) { SkipRehearsal(); StartScene1(); }
	if (Flow != EFCFlow::Scene1) return;
	FindBoss();
	if (bDirectArenaPending && Boss.IsValid()) { bDirectArenaPending = false; EnterScene1(); }  // first frame of an arena map: enter now so EnterScene1 cannot revive the boss afterwards
	if (Boss.IsValid()) { Boss->SetDormant(false); Boss->ReceiveFCHit(Boss->MaxHP * 2.f, 2, FVector(1.f, 0.f, 0.f)); }
}

void AFCPencilCharacter::OnBossDefeated()
{
	if (Flow != EFCFlow::Scene1) return;
	AFCStageShow::TryBeginExit(GetWorld());  // [StageShow] bow / curtain / applause; holds WRAP -> SceneSelect (see TickFlow)
	Flow = EFCFlow::Wrap; WrapT = 0.f;
	if (SceneNum == 2)  // Scene 2 (Malttugi): no core drop; the ending card follows the exit show (TickFlow)
	{
		if (BestTake2 <= 0 || TakeNumber < BestTake2) BestTake2 = TakeNumber;
		bScene2Cleared = true;
		SaveProgress();
		UE_LOG(LogTemp, Log, TEXT("FC: Scene 2 cleared on take %d (best %d)"), TakeNumber, BestTake2);
		return;
	}
	if (BestTake <= 0 || TakeNumber < BestTake) BestTake = TakeNumber;
	SaveProgress();
	if (!bHasNekoCore && Boss.IsValid())
	{
		const FVector BC = Boss->GetBodyCenter();
		FActorSpawnParameters SP; SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		const FVector Loc(BC.X, GetActorLocation().Y, GetActorLocation().Z);  // boss body base, on the player's floor line
		GetWorld()->SpawnActor<AFCNekoCorePickup>(Loc, FRotator::ZeroRotator, SP);
	}
	UE_LOG(LogTemp, Log, TEXT("FC: Scene 1 cleared on take %d (best %d)"), TakeNumber, BestTake);
}

FString AFCPencilCharacter::GetShowState() const { return AFCStageShow::StateName(); }  // [StageShow]

void AFCPencilCharacter::LoadProgress()
{
	if (UGameplayStatics::DoesSaveGameExist(UFCProgressSave::SlotName(), 0))
		if (UFCProgressSave* S = Cast<UFCProgressSave>(UGameplayStatics::LoadGameFromSlot(UFCProgressSave::SlotName(), 0)))
		{
			BestTake = S->BestTakeScene1; bRehearsalEverDone = S->bRehearsalDone; bHasNekoCore = S->bHasNekoCore;
			BestTake2 = S->BestTakeScene2; bScene2Cleared = S->bScene2Cleared;
			if (Weapon && S->WeaponArt.Num() > 0)
			{
				PresetIdx = FMath::Max(0, S->WeaponPresetIdx);
				Weapon->BuildFromArt(S->WeaponArt, S->WeaponName);  // restore the weapon design (not via ApplyWeaponArt: no rehearsal side effects)
				if (Swing) Swing->ResetToRest();
			}
		}
	bProgressLoaded = true;
}

void AFCPencilCharacter::SaveProgress()
{
	if (UFCProgressSave* S = Cast<UFCProgressSave>(UGameplayStatics::CreateSaveGameObject(UFCProgressSave::StaticClass())))
	{
		S->BestTakeScene1 = BestTake; S->bRehearsalDone = bRehearsalEverDone; S->bHasNekoCore = bHasNekoCore;
		S->BestTakeScene2 = BestTake2; S->bScene2Cleared = bScene2Cleared;
		if (Weapon && Weapon->Art.Num() > 0) { S->WeaponArt = Weapon->Art; S->WeaponName = Weapon->PresetName; S->WeaponPresetIdx = PresetIdx; }
		if (UFCProgression* PG = UFCProgression::Get(this)) PG->OnPencilSave(S);  // [H3] keep progression (+ grant boss-clear rewards)
		UGameplayStatics::SaveGameToSlot(S, UFCProgressSave::SlotName(), 0);
	}
}

// ------------------------------------------------------------------ map awareness / transition
FString AFCPencilCharacter::GetCurrentMapName() const { return FCLevelFlow::CurrentMapName(this); }

FString AFCPencilCharacter::GetTransitionState() const
{
	const FString S = UFCHUDWidget::TransitionStateName();
	if (S == TEXT("None") && bMapTrans) return TEXT("Out");  // pending without a visible HUD
	return S;
}

void AFCPencilCharacter::BeginStageTransition()
{
	if (bMapTrans || bEditorOpen || bMenuPaused || !FCLevelFlow::IsRehearsalMap(this) || !FCLevelFlow::StageMapExists()) return;
	RDone[5] = true; bRehearsalEverDone = true;  // saved by BeginMapTransition
	BeginMapTransition(FCLevelFlow::StageMapPath(), FString::Printf(TEXT("%s=1"), FCLevelFlow::OptFromRehearsal()),
		TEXT("SCENE 1"), FString::Printf(TEXT("TAKE %d"), TakeNumber));
}

void AFCPencilCharacter::BeginMapTransition(const FString& MapPath, const FString& Options, const FString& SceneLine, const FString& TakeLine)
{
	if (bMapTrans || MapPath.IsEmpty()) return;
	bMapTrans = true;
	MapTransStart = FPlatformTime::Seconds();
	MapTransPath = MapPath; MapTransOpts = Options;
	bLeftHeld = bRightHeld = bJumpHeld = false;
	if (Swing) Swing->LeftReleased();
	SaveProgress();
	EnsureHUD();
	UFCHUDWidget::NotifyTransitionOut(SceneLine, TakeLine, MapPath == FCLevelFlow::StageMapPath() ? TEXT("NEKORMANCER") : MapPath == FCLevelFlow::MadangMapPath() ? TEXT("MALTTUGI") : TEXT("BACKSTAGE"));
	UE_LOG(LogTemp, Log, TEXT("FC: map transition -> %s?%s"), *MapPath, *Options);
}

void AFCPencilCharacter::TickMapTransition()
{
	const double Now = FPlatformTime::Seconds();
	if (bDirectArenaPending)
	{
		FindBoss();
		if (Boss.IsValid()) { bDirectArenaPending = false; EnterScene1(); }  // boss + stage show are spawned by the game mode's BeginPlay, so wait for the first tick
	}
	if (bTransInBlock && (Now >= TransInBlockEnd || (TransInBlockEnd - Now < 2.7 && UFCHUDWidget::TransitionStateName() == TEXT("None"))))
		bTransInBlock = false;
	if (!bMapTrans || MapTransPath.IsEmpty()) return;
	const double Age = Now - MapTransStart;
	// With a HUD: wait for the iris + slate to finish (hard cap 2.5 s in case painting stalls). Without one: go now.
	const bool bHud = UFCHUDWidget::Get() != nullptr;
	if (bHud && !UFCHUDWidget::IsTransitionOutDone() && Age < 2.5) return;
	const FString Path = MapTransPath, Opts = MapTransOpts;
	MapTransPath.Reset();  // guard: only ever open once (bMapTrans stays true until the level is gone)
	FCLevelFlow::bTransitionInPending = true;
	UGameplayStatics::SetGlobalTimeDilation(this, 1.f);
	UGameplayStatics::OpenLevel(this, FName(*Path), true, Opts);
}

void AFCPencilCharacter::KeyBackspace()
{
	if (Flow != EFCFlow::Rehearsal || bMapTrans) return;
	SkipRehearsal();
	if (FCLevelFlow::IsRehearsalMap(this) && FCLevelFlow::StageMapExists()) BeginStageTransition();  // skipping the tutorial = straight to Scene 1
}

void AFCPencilCharacter::TickFlow(float RealDt)
{
	UWorld* W = GetWorld();
	TickMapTransition();
	if (!ParryDummyB.IsValid()) for (TActorIterator<AFCParryDummy> It(W); It; ++It) { ParryDummyB = *It; break; }
	if (ParryDummyB.IsValid()) ParryDummyB->bAttackEnabled = Flow != EFCFlow::Rehearsal || RStep >= 3;
	FindBoss();

	const FVector L = GetActorLocation();
	UCharacterMovementComponent* M = GetCharacterMovement();
	float WallX = 0.f; bool bWall = false;
	if (Flow == EFCFlow::Rehearsal)
	{
		if (bFlowXValid) { const float Dx = FMath::Abs(L.X - LastFlowX); if (Dx < 150.f) MoveAccum += Dx; }
		LastFlowX = L.X; bFlowXValid = true;
		if (RStep == 0 && MoveAccum >= 300.f) CompleteStep(0);
		if (RStep < 5)
		{
			bWall = true; WallX = ArenaGateX;
			if (L.X > ArenaGateX - 5.f)
			{
				SetActorLocation(FVector(ArenaGateX - 5.f, L.Y, L.Z), false, nullptr, ETeleportType::None);
				M->Velocity.X = FMath::Min(M->Velocity.X, 0.f);
			}
		}
		else if (L.X > ArenaGateX)
		{
			if (FCLevelFlow::IsRehearsalMap(this) && FCLevelFlow::StageMapExists()) BeginStageTransition();  // guarded against re-entry
			else StartScene1();
		}
	}
	else if (bArenaLocked)
	{
		bWall = true; WallX = ArenaLockX;
		if (L.X < ArenaLockX)
		{
			SetActorLocation(FVector(ArenaLockX, L.Y, L.Z), false, nullptr, ETeleportType::None);
			M->Velocity.X = FMath::Max(M->Velocity.X, 0.f);
		}
	}
	if (bWall && Flow == EFCFlow::Rehearsal)  // the invisible wall (rehearsal gate only; the arena lock is not drawn) is drawn as a single ink line
		DrawDebugLine(W, FVector(WallX, L.Y, StartLoc.Z - 45.f), FVector(WallX, L.Y, StartLoc.Z + 900.f), FCUI::ColLine.ToFColor(true), false, 0.f, SDPG_Foreground, 4.f);

	if (Flow == EFCFlow::Wrap)
	{
		WrapT += RealDt;
		if (WrapT >= 2.5f && !AFCStageShow::IsExitBusy()) {  // [StageShow] wait for the exit show
			if (SceneNum == 2)
			{
				if (!bEndingShown)  // Scene 2 is the last scene: ending card instead of Scene Select (Flow stays Wrap)
				{
					bEndingShown = true;
					bLeftHeld = bRightHeld = bJumpHeld = false;
					if (Swing) Swing->LeftReleased();
					UFCHUDWidget::NotifyEndingCard();
					UE_LOG(LogTemp, Log, TEXT("FC: ending card (that's a wrap on Director's Cut)"));
				}
			}
			else { CollectNekoCorePickups(); Flow = EFCFlow::SceneSelect; UE_LOG(LogTemp, Log, TEXT("FC: scene select")); } }
	}
}

void AFCPencilCharacter::EnsureHUD()
{
	if (HUD) return;
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC) return;
	HUD = CreateWidget<UFCHUDWidget>(PC, UFCHUDWidget::StaticClass());
	if (!HUD) return;
	HUD->SetPawn(this);
	HUD->AddToViewport(10);
	HUD->TakeWidget()->ForceVolatile(true);
	if (Flow != EFCFlow::Rehearsal) UFCHUDWidget::NotifyTake(TakeNumber);
}

void AFCPencilCharacter::DrawHUD()
{
	EnsureHUD();
	EnsureMenu();
	if (!GEngine || !GFCDebugText) return;
	FString Hearts;
	for (int32 i = 0; i < MaxPlayerHP; ++i) Hearts += i < PlayerHP ? TEXT("#") : TEXT("-");
	GEngine->AddOnScreenDebugMessage(1001, 0.f, FColor::White, FString::Printf(TEXT("Scene %d - Take %d      HP %d/%d [%s]"), SceneNum, TakeNumber, PlayerHP, MaxPlayerHP, *Hearts), true, FVector2D(1.6f, 1.6f));
	if (Boss.IsValid())
		GEngine->AddOnScreenDebugMessage(1005, 0.f, FColor::Orange, FString::Printf(TEXT("%s %.0f/%.0f   %s   beat %d"), *Boss->Kit.DisplayName, Boss->GetBossHP(), Boss->MaxHP, *Boss->GetPatternName(), Boss->GetBeatIndex()), true, FVector2D(1.4f, 1.4f));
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
	const float Move = IsInputBlocked() ? 0.f : (bRightHeld ? 1.f : 0.f) - (bLeftHeld ? 1.f : 0.f);
	if (Fx && M->IsMovingOnGround() && FMath::Abs(M->Velocity.X) > 300.f)
	{
		DustTimer -= DeltaTime;
		if (DustTimer <= 0.f) { DustTimer = 0.17f; Fx->SpawnDust(GetActorLocation() - FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - 3.f), FMath::Sign(M->Velocity.X), bReducedEffects ? 1 : 2); }
	}
	else DustTimer = 0.f;
	TickFlow(FMath::Clamp(FMath::IsFinite(FApp::GetDeltaTime()) ? (float)FApp::GetDeltaTime() : 0.f, 0.f, 1.f / 30.f));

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
		CompleteStep(0);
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
	const FVector Loc = GetActorLocation();
	if (!Boss.IsValid()) { for (TActorIterator<AFCNekormancerProp> It(GetWorld()); It; ++It) { Boss = *It; break; } }
	bool bNearBoss = false;
	FVector BossC = Loc;
	if (Boss.IsValid()) { BossC = Boss->GetBodyCenter(); bNearBoss = !Boss->IsDormant() && FMath::Abs(BossC.X - Loc.X) < 2500.f; }
	UpdateStageSpots(RealDt, Boss.IsValid() ? Boss->GetBodyCenter() : Loc, Boss.IsValid() && !Boss->IsDormant());
	CamBossBlend = FMath::FInterpTo(CamBossBlend, bNearBoss ? 1.f : 0.f, RealDt, 2.5f);
	CamDist = FMath::FInterpTo(CamDist, FMath::Lerp(CamDistTarget, FMath::Max(CamDistTarget, 3000.f), CamBossBlend), RealDt, 8.f);
	const float FightX = FMath::Clamp((BossC.X - Loc.X) * 0.5f, -1400.f, 1400.f);
	const float FightZ = FMath::Clamp((BossC.Z - Loc.Z) * 0.5f, 0.f, 350.f);
	// view half extents at the play plane (UE FOV is horizontal)
	float VX = 16.f, VY = 9.f;
	if (GEngine && GEngine->GameViewport) { FVector2D VS; GEngine->GameViewport->GetViewportSize(VS); if (VS.X > 1.f && VS.Y > 1.f) { VX = VS.X; VY = VS.Y; } }
	const float HalfW = CamDist * FMath::Tan(FMath::DegreesToRadians(Camera->FieldOfView * 0.5f));
	const float HalfH = HalfW * VY / VX;
	float TX = Loc.X + (bFacingRight ? CamLookAhead : -CamLookAhead) * (1.f - CamBossBlend) + FightX * CamBossBlend;
	// never show beyond the arena (X -2400..4600)
	const float ArenaL = -2400.f, ArenaR = 4600.f;
	TX = (ArenaR - ArenaL) <= 2.f * HalfW ? (ArenaL + ArenaR) * 0.5f : FMath::Clamp(TX, ArenaL + HalfW, ArenaR - HalfW);
	// floor line ~22% above the bottom of the frame
	// camera height is anchored to the floor; jumps are followed only 30% so near layers visibly parallax
	const float FloorZ0 = 2.f;
	const FVector Target(TX, Loc.Y + CamDist, FloorZ0 + 0.56f * HalfH + 0.3f * FMath::Max(0.f, Loc.Z - 47.f));
	LampZ = (0.f + 0.56f * 4000.f * FMath::Tan(FMath::DegreesToRadians(16.f)) * VY / VX) + 4000.f * FMath::Tan(FMath::DegreesToRadians(16.f)) * VY / VX + 600.f;   // above the top edge even with the boss-fight rise
	DrawHUD();
	if (InvulLeft > 0.f)
	{
		InvulLeft = FMath::Max(0.f, InvulLeft - RealDt);
		Sprite->SetVisibility(InvulLeft <= 0.f || FMath::Fmod(InvulLeft, 0.12f) > 0.06f);
	}
	else if (!Sprite->IsVisible()) Sprite->SetVisibility(true);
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
	Sprite->SetScaleMul(FVector2D(SquashX, SquashY) * 1.4);  // pencil drawn 1.4x for readability (capsule unchanged)

	if (Weapon && GEngine && GFCDebugText)
	{
		GEngine->AddOnScreenDebugMessage(1000, 0.f, FColor::Cyan, FString::Printf(
			TEXT("[%d] %s   M %.1f kg  I %.3f kg m2  R %.2f m\nomega %.1f rad/s   tip speed %.1f m/s\nstate: %s   charge %.0f%%\nlast: %s\n%s\niframes %d   debug(H) %d\nKeys: A/D move, Space jump, Shift dash, LMB tap swing (down/up combo), LMB hold charge, RMB parry (window starts on press; watch weapon flash), 1-4 weapon, H hitboxes, F2 toggles this text"),
			PresetIdx + 1, *Weapon->PresetName, Weapon->Mass, Weapon->Inertia, Weapon->Reach,
			Swing->GetOmega(), Swing->GetTipSpeed(), *Swing->GetStateText(), Swing->GetCharge() * 100.f, *Swing->GetLastHitText(), *Swing->GetPhaseText(), bInvulnerable ? 1 : 0, GFCDebugHitboxes ? 1 : 0));
	}
}

FString AFCPencilCharacter::GetSpotDebug() const
{
	return FString::Printf(TEXT("PlayerSpot(%.3f,%.3f,%.3f,%.3f) PlayerSrc(%.3f,%.3f) BossSpot(%.3f,%.3f,%.3f,%.3f) BossSrc(%.3f,%.3f)"),
		SpotP.X, SpotP.Y, SpotP.Z, SpotP.W, SrcP.X, SrcP.Y, SpotB.X, SpotB.Y, SpotB.Z, SpotB.W, SrcB.X, SrcB.Y);
}

void AFCPencilCharacter::UpdateStageSpots(float Dt, const FVector& BossC, bool bBossAwake)
{
	UWorld* W = GetWorld();
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!W || !PC) return;
	static TWeakObjectPtr<UMaterialParameterCollection> MPC;
	if (!MPC.IsValid()) MPC = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/FinalCut/Materials/MPC_Stage.MPC_Stage"));
	if (!MPC.IsValid()) return;
	int32 SX = 0, SY = 0; PC->GetViewportSize(SX, SY);
	if (SX <= 0 || SY <= 0) return;
	float U, V;
	const float A = FMath::Clamp(Dt, 0.f, 1.f / 30.f);
	const float K = FMath::Clamp(A * 6.f, 0.f, 1.f);
	auto ProjF = [&](const FVector& L, float& Uo, float& Vo) {
		FVector2D S;
		if (PC->ProjectWorldLocationToScreen(L, S, false) && FMath::IsFinite(S.X) && FMath::IsFinite(S.Y)) { Uo = FMath::Clamp((float)S.X / SX, -1.f, 2.f); Vo = FMath::Clamp((float)S.Y / SY, -1.f, 2.f); return true; }
		return false;
	};
	// Player lamp: fixed batten lamps every 1100 cm (X -2200..4400), Z 1700; hysteresis + crossfade swap.
	const FVector PLoc = GetActorLocation();
	auto LampX = [](int32 i) { return -2200.f + 1100.f * i; };
	if (LampIdx < 0) LampIdx = FMath::Clamp(FMath::RoundToInt((PLoc.X + 2200.f) / 1100.f), 0, 6);
	int32 Want = PendingLamp >= 0 ? PendingLamp : LampIdx;
	while (Want < 6 && PLoc.X > LampX(Want) + 550.f + 250.f) ++Want;
	while (Want > 0 && PLoc.X < LampX(Want) - 550.f - 250.f) --Want;
	PendingLamp = (Want != LampIdx) ? Want : -1;
	if (PendingLamp >= 0)
	{
		LampFade = FMath::Max(0.f, LampFade - A / 0.15f);
		if (LampFade <= 0.f) { LampIdx = PendingLamp; PendingLamp = -1; }
	}
	else LampFade = FMath::Min(1.f, LampFade + A / 0.25f);
	if (ProjF(FVector(LampX(LampIdx), 0.f, LampZ), U, V)) SrcP = FVector4(U, V, 0, 0);
	if (ProjF(PLoc + FVector(0, 0, 60.f), U, V))
		SpotP = SpotP + (FVector4(U, V, 0.30f, LampFade) - SpotP) * K;
	SpotP.W = LampFade;
	if (!bBossSrcSet || (bBossAwake && !bBossSrcAwake)) { BossSrcW = FVector(BossC.X, 0.f, LampZ + 300.f); bBossSrcSet = true; bBossSrcAwake = bBossAwake; }
	if (ProjF(BossSrcW, U, V)) SrcB = FVector4(U, V, 0, 0);
	if (ProjF(BossC, U, V))
		SpotB = SpotB + (FVector4(U, V, 0.36f, bBossAwake ? 1.f : 0.35f) - SpotB) * K;
	// [H7] Spotlights + darkened house belong to the Scene-1 theatre only; the office (rehearsal) and the outdoor madang stay lit.
	const bool bSpotMap = FCLevelFlow::IsStageMap(this);
	if (!bSpotMap) { SpotP.W = 0.f; SpotB.W = 0.f; }
	const float DarkT = !bSpotMap ? 0.f : (Flow == EFCFlow::SceneSelect ? 0.f : (Flow == EFCFlow::Rehearsal ? 0.6f : 1.f));
	SpotDark = FMath::FInterpTo(SpotDark, DarkT, A, 6.f);
	UMaterialParameterCollectionInstance* I = W->GetParameterCollectionInstance(MPC.Get());
	if (!I) return;
	I->SetVectorParameterValue(TEXT("PlayerSpot"), FLinearColor(SpotP.X, SpotP.Y, SpotP.Z, SpotP.W));
	I->SetVectorParameterValue(TEXT("BossSpot"), FLinearColor(SpotB.X, SpotB.Y, SpotB.Z, SpotB.W));
	I->SetVectorParameterValue(TEXT("PlayerSrc"), FLinearColor(SrcP.X, SrcP.Y, 0.f, 0.f));
	I->SetVectorParameterValue(TEXT("BossSrc"), FLinearColor(SrcB.X, SrcB.Y, 0.f, 0.f));
	I->SetScalarParameterValue(TEXT("StageDark"), SpotDark);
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
	if (T == TexAttack && TexAttack)
	{
		if (!bAttackAnimPlaying) { bAttackAnimPlaying = true; Sprite->PlayOnce(T, Frames, Fps); }  // restarts at strike start, holds last frame
	}
	else { bAttackAnimPlaying = false; Sprite->SetSprite(T, Frames, Fps); }
	Sprite->SetFlip(bFacingRight != bSpriteFacesRight);
}

void AFCPencilCharacter::AddCameraKick(const FVector& Dir, float AmpCm)
{
	const FVector D = FVector(Dir.X, 0.f, Dir.Z).GetSafeNormal();
	CamKick = D * AmpCm;
}

void AFCPencilCharacter::ApplyWeaponArt(const TArray<FString>& Rows, const FString& Name)
{
	if (!Weapon) return;
	Weapon->BuildFromArt(Rows, Name);
	if (Swing) Swing->ResetToRest();
	CompleteStep(4);
	if (bProgressLoaded) SaveProgress();  // weapon design survives level changes
}

float AFCPencilCharacter::GetWeaponMass() const { return Weapon ? Weapon->Mass : 0.f; }
float AFCPencilCharacter::GetWeaponInertia() const { return Weapon ? Weapon->Inertia : 0.f; }

void AFCPencilCharacter::OpenWeaponEditor()
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC || bEditorOpen) return;
	if (!EditorWidget) EditorWidget = CreateWidget<UFCWeaponEditorWidget>(PC, UFCWeaponEditorWidget::StaticClass());
	if (!EditorWidget) return;
	EditorWidget->OpenFor(this);
	EditorWidget->AddToViewport(100);
	bEditorOpen = true;
	UGameplayStatics::SetGamePaused(this, true);
	FInputModeGameAndUI Mode;
	Mode.SetWidgetToFocus(EditorWidget->TakeWidget());
	Mode.SetHideCursorDuringCapture(false);
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	PC->SetInputMode(Mode);
	PC->bShowMouseCursor = true;
}

void AFCPencilCharacter::CloseWeaponEditor()
{
	if (!bEditorOpen) return;
	bEditorOpen = false;
	if (EditorWidget) EditorWidget->RemoveFromParent();
	UGameplayStatics::SetGamePaused(this, false);
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		FInputModeGameAndUI Mode;
		Mode.SetHideCursorDuringCapture(false);
		Mode.SetLockMouseToViewportBehavior(EMouseLockMode::LockInFullscreen);
		PC->SetInputMode(Mode);
		PC->bShowMouseCursor = true;
	}
	if (bRetryAfterEditor && Flow == EFCFlow::Cut) { bRetryAfterEditor = false; RestartTake(); }
}

void AFCPencilCharacter::EditorSetCell(int32 X, int32 Y, int32 V)
{
	OpenWeaponEditor();
	if (EditorWidget) EditorWidget->EditorSetCell(X, Y, V);
}

bool AFCPencilCharacter::EditorApply()
{
	OpenWeaponEditor();
	return EditorWidget ? EditorWidget->EditorApply() : false;
}

FString AFCPencilCharacter::EditorGetStatsText()
{
	OpenWeaponEditor();
	return EditorWidget ? EditorWidget->EditorGetStatsText() : FString();
}

// ---------------------------------------------------------------- juice: debris, dust, impact frame
int32 AFCPencilCharacter::GetActiveDebrisCount() const { return Fx ? Fx->GetActiveDebrisCount() : 0; }

void AFCPencilCharacter::SpawnHitDebris(const FVector& Pt, const FVector& Tangent, int32 Stage, const FLinearColor& Main)
{
	if (Fx) Fx->SpawnDebris(Pt, Tangent, Stage, Main, bReducedEffects);
}

void AFCPencilCharacter::TriggerImpactFrame(const FVector& WorldPos)
{
	if (bReducedEffects) return;
	const double Now = FPlatformTime::Seconds();
	if (Now - LastImpactFrameTime < 0.25) return;
	LastImpactFrameTime = Now;
	UFCHUDWidget::NotifyImpactFrame(WorldPos);
}

// ------------------------------------------------------------------ title / pause / controls
void AFCPencilCharacter::SetRehearsalPropsActive(bool bOn)
{
	UWorld* W = GetWorld();
	if (!W) return;
	TArray<AActor*> Props;
	for (TActorIterator<AFCDummyTarget> It(W); It; ++It) Props.Add(*It);  // includes the parry dummy (subclass)
	for (AActor* A : Props)
	{
		A->SetActorHiddenInGame(!bOn);
		A->SetActorEnableCollision(bOn);
		A->SetActorTickEnabled(bOn);
	}
}

void AFCPencilCharacter::EnsureMenu()
{
	if (MenuW) return;
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC) return;
	MenuW = CreateWidget<UFCMenuWidget>(PC, UFCMenuWidget::StaticClass());
	if (!MenuW) return;
	MenuW->SetPawn(this);
	MenuW->AddToViewport(60);
	MenuW->TakeWidget()->ForceVolatile(true);
	SetMenu(Menu);
}

void AFCPencilCharacter::SetMenu(EFCMenu M)
{
	Menu = M; MenuSel = 0;
	if (MenuW) MenuW->SetVisibility(M == EFCMenu::None ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Visible);
}

void AFCPencilCharacter::PressStart()
{
	if (!IsOnTitle()) return;
	SetMenu(EFCMenu::None);
	if (MenuW) MenuW->ShowCornerControls(6.f);
	UE_LOG(LogTemp, Log, TEXT("FC: title -> Start"));
}

void AFCPencilCharacter::TogglePause()
{
	if (IsOnTitle() || bEditorOpen || bMapTrans || bEndingShown) return;  // no pause mid-transition / on the ending card (the pawn would stop ticking and never open the level)
	if (Menu == EFCMenu::None)
	{
		bLeftHeld = bRightHeld = bJumpHeld = false;
		Swing->LeftReleased();
		SetMenu(EFCMenu::Pause);
		bMenuPaused = true;
		UGameplayStatics::SetGamePaused(this, true);
	}
	else
	{
		SetMenu(EFCMenu::None);
		bMenuPaused = false;
		UGameplayStatics::SetGamePaused(this, false);
	}
}

void AFCPencilCharacter::KeyEscape()
{
	if (bEditorOpen) return;
	if (Menu == EFCMenu::None || Menu == EFCMenu::Pause) TogglePause();
	else MenuBack();
}

void AFCPencilCharacter::MenuBack()
{
	if (Menu == EFCMenu::TitleControls) SetMenu(EFCMenu::Title);
	else if (Menu == EFCMenu::PauseControls) SetMenu(EFCMenu::Pause);
}

void AFCPencilCharacter::MenuMove(int32 D)
{
	if (Menu != EFCMenu::Title && Menu != EFCMenu::Pause) return;
	const int32 N = UFCMenuWidget::ItemsFor(Menu == EFCMenu::Title).Num();
	MenuSel = (MenuSel + D + N) % N;
}

void AFCPencilCharacter::MenuActivate(int32 I)
{
	if (Menu == EFCMenu::TitleControls || Menu == EFCMenu::PauseControls) { MenuBack(); return; }
	if (Menu == EFCMenu::Title)
	{
		if (I == 0) PressStart();
		else if (I == 1) SetMenu(EFCMenu::TitleControls);
		else if (I == 2) UKismetSystemLibrary::QuitGame(this, Cast<APlayerController>(GetController()), EQuitPreference::Quit, false);
	}
	else if (Menu == EFCMenu::Pause)
	{
		if (I == 0) TogglePause();
		else if (I == 1) SetMenu(EFCMenu::PauseControls);
		else if (I == 2)
		{
			TogglePause();
			if (Flow == EFCFlow::Rehearsal) ResetToRehearsal(); else EnterScene1();
		}
		else if (I == 3)
		{
			bMenuPaused = false;
			UGameplayStatics::SetGamePaused(this, false);
			if (!FCLevelFlow::IsRehearsalMap(this) && FCLevelFlow::RehearsalMapExists())
			{
				SaveProgress();
				UGameplayStatics::OpenLevel(this, FName(FCLevelFlow::RehearsalMapPath()), true);  // no options: the rehearsal map shows its title screen
				return;
			}
			ResetToRehearsal();
			SetMenu(EFCMenu::Title);
		}
	}
}

// ---------------------------------------------------------------- [H3] cores / parts / progression test hooks
void AFCPencilCharacter::H3ApplyProgression()
{
	const UFCProgression* PG = UFCProgression::Get(this);
	if (H3BaseMaxHP < 0) H3BaseMaxHP = MaxPlayerHP;
	const int32 NewMax = FMath::Clamp(H3BaseMaxHP + (PG ? PG->BonusHP() : 0), 1, 8);  // HUD tracks up to 8 hearts
	if (NewMax != MaxPlayerHP)
	{
		PlayerHP = FMath::Clamp(PlayerHP + (NewMax - MaxPlayerHP), 1, NewMax);
		MaxPlayerHP = NewMax;
	}
	if (Swing) Swing->RefreshLoadout();
}

FString AFCPencilCharacter::GetSwingStateText() const { return Swing ? Swing->GetDebugText() : FString(); }

bool AFCPencilCharacter::SetCore(const FString& Name)
{
	UFCProgression* PG = UFCProgression::Get(this);
	const int32 C = FCProg::FindCore(Name);
	return PG && C >= 0 && PG->SetCore(C);
}

FString AFCPencilCharacter::GetCoreName() const
{
	const UFCProgression* PG = UFCProgression::Get(this);
	return FCProg::Core(PG ? (int32)PG->GetCore() : 0).Key;
}

bool AFCPencilCharacter::AddPart(const FString& Name)
{
	const UFCProgression* PG = UFCProgression::Get(this);
	const int32 Pi = FCProg::FindPart(Name);
	if (!PG || Pi < 0 || !Weapon || !PG->IsPartUnlocked(Pi)) return false;
	const FFCPartDef& D = FCProg::Part(Pi);
	TArray<FString> Rows = Weapon->Art;
	if (Rows.Num() == 0 || FCProg::CountPart(Rows, Pi) >= D.MaxCount) return false;
	const int32 G = AFCDotWeapon::MaxGrid;
	int32 HR = 0;
	for (int32 r = 0; r < Rows.Num(); ++r) if (Rows[r].Contains(TEXT("H"))) { HR = r; break; }
	for (FString& R : Rows) while (R.Len() < G) R.AppendChar('.');
	auto Filled = [&](int32 r, int32 c) { return r >= 0 && c >= 0 && r < Rows.Num() && c < G && Rows[r][c] != '.'; };
	// Empty cell touching the weapon, as far toward the tip (+column) as possible, then closest to the handle row.
	int32 BR = -1, BC = -1;
	for (int32 r = 0; r < FMath::Min(Rows.Num(), G); ++r)
		for (int32 c = 0; c < G; ++c)
		{
			if (Filled(r, c) || !(Filled(r - 1, c) || Filled(r + 1, c) || Filled(r, c - 1) || Filled(r, c + 1))) continue;
			if (c > BC || (c == BC && FMath::Abs(r - HR) < FMath::Abs(BR - HR))) { BR = r; BC = c; }
		}
	if (BR < 0) return false;
	Rows[BR][BC] = D.Art;
	Weapon->BuildFromArt(Rows, Weapon->PresetName);
	if (Swing) Swing->ResetToRest();
	if (bProgressLoaded) SaveProgress();
	return true;
}

void AFCPencilCharacter::ClearParts()
{
	if (!Weapon) return;
	TArray<FString> Rows = Weapon->Art;
	for (FString& R : Rows)
		for (int32 i = 0; i < R.Len(); ++i)
			if (FCProg::PartFromArt(R[i]) >= 0) R[i] = '.';
	Weapon->BuildFromArt(Rows, Weapon->PresetName);
	if (Swing) Swing->ResetToRest();
	if (bProgressLoaded) SaveProgress();
}

int32 AFCPencilCharacter::GetProgressPoints() const
{
	const UFCProgression* PG = UFCProgression::Get(this);
	return PG ? PG->GetPoints() : 0;
}

bool AFCPencilCharacter::BuyUpgrade(const FString& Name)
{
	UFCProgression* PG = UFCProgression::Get(this);
	const int32 U = FCProg::FindUpgrade(Name);
	return PG && U >= 0 && PG->BuyUpgrade(U);
}

void AFCPencilCharacter::RespecUpgrades()
{
	if (UFCProgression* PG = UFCProgression::Get(this)) PG->Respec();
}

FString AFCPencilCharacter::GetChallengeStates() const
{
	const UFCProgression* PG = UFCProgression::Get(this);
	return PG ? PG->GetChallengeStates() : FString();
}

void AFCPencilCharacter::UnlockAll()
{
	if (UFCProgression* PG = UFCProgression::Get(this)) PG->UnlockAll();
}
