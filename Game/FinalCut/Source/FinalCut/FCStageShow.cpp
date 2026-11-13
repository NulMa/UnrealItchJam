#include "FCStageShow.h"
#include "FCLevelFlow.h"
#include "FCPencilCharacter.h"
#include "FCNekormancerProp.h"
#include "FCHUDWidget.h"
#include "FCSound.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundBase.h"
#include "Kismet/GameplayStatics.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Misc/App.h"
#include "Misc/PackageName.h"

namespace
{
/** Single table of show sound names (variants are "<Prefix>_<0..Count-1>" under /Game/FinalCut/Audio). Swap in a real drumroll here. */
struct FShowSfx
{
	const TCHAR* RollPrefix; int32 RollCount;
	const TCHAR* CymbalA; int32 CymbalACount;
	const TCHAR* CymbalB; int32 CymbalBCount;
	const TCHAR* LandThud; int32 LandThudCount;
	const TCHAR* ApplausePrefix; int32 ApplauseCount;
};
const FShowSfx GShowSfx = { TEXT("hit_s"), 5, TEXT("hit_m"), 5, TEXT("hit_l_thud"), 5, TEXT("hit_l_thud"), 5, TEXT("hit_s"), 5 };

TWeakObjectPtr<AFCStageShow> GShow;
USoundBase* Snd(const TCHAR* N) { return LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/FinalCut/Audio/%s.%s"), N, N)); }
float Ease(float t) { t = FMath::Clamp(t, 0.f, 1.f); return t * t * (3.f - 2.f * t); }
}

AFCStageShow::AFCStageShow()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;  // after the pencil wrote this frame's MPC_Stage values
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

void AFCStageShow::BeginPlay()
{
	Super::BeginPlay();
	GShow = this;
	LoadSeen();
	SetMusic(TEXT("bgm_backstage"), 0.26f);
}

void AFCStageShow::SetMusic(const TCHAR* Name, float Volume)
{
	const FString N = Name ? FString(Name) : FString();
	if (N == CurMusic) return;
	CurMusic = N;
	if (Music) { Music->FadeOut(0.8f, 0.f); Music = nullptr; }
	if (N.IsEmpty()) return;
	if (USoundBase* S = Snd(*N))
	{
		Music = UGameplayStatics::SpawnSound2D(this, S, Volume, 1.f, 0.f, nullptr, false, true);
		if (Music) Music->FadeIn(0.6f, Volume);
	}
}

void AFCStageShow::StopRoll()
{
	if (Roll) { Roll->FadeOut(0.12f, 0.f); Roll = nullptr; }
}

void AFCStageShow::EndPlay(const EEndPlayReason::Type Reason)
{
	if (GShow.Get() == this) GShow.Reset();
	Super::EndPlay(Reason);
}

AFCPencilCharacter* AFCStageShow::Pencil() const { return Cast<AFCPencilCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)); }

// ------------------------------------------------------------------ statics
bool AFCStageShow::TryBeginEntrance(UWorld*) { if (AFCStageShow* S = GShow.Get()) { S->BeginEntrance(); return true; } return false; }
void AFCStageShow::TryBeginExit(UWorld*) { if (AFCStageShow* S = GShow.Get()) S->BeginExit(); }
bool AFCStageShow::IsExitBusy() { AFCStageShow* S = GShow.Get(); return S && S->State == EFCShowState::Exit; }
FString AFCStageShow::StateName() { AFCStageShow* S = GShow.Get(); return S ? S->GetShowState() : FString(TEXT("Idle")); }

// [H6] boss-fight light / music hooks
void AFCStageShow::SetFightLight(float BossSpotMul, float PlayerSpotMul, bool bAimBossSpot, const FVector& AimWorld, float AimRadius)
{
	AFCStageShow* S = GShow.Get();
	if (!S) return;
	S->bFightLight = true;
	S->FLBoss = FMath::Max(0.f, BossSpotMul); S->FLPlayer = FMath::Max(0.f, PlayerSpotMul);
	S->bFLAim = bAimBossSpot; S->FLAimW = AimWorld; S->FLAimR = AimRadius;
}

void AFCStageShow::ClearFightLight() { if (AFCStageShow* S = GShow.Get()) { S->bFightLight = false; S->bFLAim = false; } }

void AFCStageShow::SetMusicPitch(float Pitch)
{
	if (AFCStageShow* S = GShow.Get()) if (S->Music) S->Music->SetPitchMultiplier(FMath::Clamp(Pitch, 0.5f, 2.f));
}

void AFCStageShow::ApplyFightLight()
{
	static TWeakObjectPtr<UMaterialParameterCollection> MPC;
	if (!MPC.IsValid()) MPC = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/FinalCut/Materials/MPC_Stage.MPC_Stage"));
	if (!MPC.IsValid() || !GetWorld()) return;
	UMaterialParameterCollectionInstance* I = GetWorld()->GetParameterCollectionInstance(MPC.Get());
	if (!I) return;
	FLinearColor PS, BS;
	if (I->GetVectorParameterValue(TEXT("PlayerSpot"), PS)) { PS.A *= FLPlayer; I->SetVectorParameterValue(TEXT("PlayerSpot"), PS); }
	if (I->GetVectorParameterValue(TEXT("BossSpot"), BS))
	{
		if (bFLAim)
		{
			APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
			int32 SX = 0, SY = 0;
			if (PC) PC->GetViewportSize(SX, SY);
			FVector2D Scr;
			if (PC && SX > 0 && SY > 0 && PC->ProjectWorldLocationToScreen(FLAimW, Scr, false))
			{
				BS.R = FMath::Clamp((float)Scr.X / SX, -1.f, 2.f); BS.G = FMath::Clamp((float)Scr.Y / SY, -1.f, 2.f); BS.B = FLAimR;
			}
		}
		BS.A *= FLBoss;
		I->SetVectorParameterValue(TEXT("BossSpot"), BS);
	}
}

FString AFCStageShow::GetShowState() const
{
	switch (State)
	{
	case EFCShowState::Entrance: return TEXT("Entrance");
	case EFCShowState::Fight: return TEXT("Fight");
	case EFCShowState::Exit: return TEXT("Exit");
	default: return TEXT("Idle");
	}
}

// ------------------------------------------------------------------ persistence
void AFCStageShow::LoadSeen()
{
	if (UGameplayStatics::DoesSaveGameExist(UFCShowSeenSave::SlotName(), 0))
		if (UFCShowSeenSave* S = Cast<UFCShowSeenSave>(UGameplayStatics::LoadGameFromSlot(UFCShowSeenSave::SlotName(), 0)))
		{ bEntranceSeen = S->bEntranceSeen; bExitSeen = S->bExitSeen; }
}

void AFCStageShow::SaveSeen()
{
	if (UFCShowSeenSave* S = Cast<UFCShowSeenSave>(UGameplayStatics::CreateSaveGameObject(UFCShowSeenSave::StaticClass())))
	{
		S->bEntranceSeen = bEntranceSeen; S->bExitSeen = bExitSeen;
		UGameplayStatics::SaveGameToSlot(S, UFCShowSeenSave::SlotName(), 0);
	}
}

bool AFCStageShow::SkipPressed() const
{
	if (T < 0.25f) return false;
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	return PC && (PC->WasInputKeyJustPressed(EKeys::Enter) || PC->WasInputKeyJustPressed(EKeys::SpaceBar));
}

// ------------------------------------------------------------------ curtain
void AFCStageShow::BuildCurtain(const FVector& BossBase)
{
	for (UStaticMeshComponent* C : Flats) if (C) C->DestroyComponent();
	Flats.Reset(); FlatBaseLoc.Reset();
	static UStaticMesh* Mesh = nullptr;
	static UMaterialInterface* Mat = nullptr;
	if (!Mesh) Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/FinalCut/Props/Merged/SM_proscenium_curtain_bay/StaticMeshes/SM_proscenium_curtain_bay.SM_proscenium_curtain_bay"));
	if (!Mat) Mat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/FinalCut/Materials/MI_Toon_Set.MI_Toon_Set"));
	if (!Mesh) { UE_LOG(LogTemp, Error, TEXT("FCStageShow: curtain mesh missing")); return; }
	const FBoxSphereBounds B = Mesh->GetBounds();
	const FVector Ext = B.BoxExtent * 2.0;
	const float FlatW = CurtainWidth * 0.5f + 60.f;  // slight overlap in the middle
	CurtainTravel = CurtainHeight + 150.f;
	for (int32 i = 0; i < 2; ++i)
	{
		UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
		M->SetStaticMesh(Mesh);
		if (Mat)
		{
			UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(Mat, this);
			// Best-effort red tint: the toon set material's colour parameter name is not verified.
			for (const TCHAR* N : { TEXT("Color"), TEXT("BaseColor"), TEXT("Tint"), TEXT("Base Color") }) D->SetVectorParameterValue(N, CurtainTint);
			M->SetMaterial(0, D);
		}
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		M->SetCastShadow(false);
		M->SetupAttachment(GetRootComponent());
		const FVector Scale(FlatW / FMath::Max(1.0, Ext.X), 1.0, CurtainHeight / FMath::Max(1.0, Ext.Z));
		M->SetRelativeScale3D(Scale);  // world-aligned: mesh X along world X (width), mesh Z up
		M->RegisterComponent();
		const float Cx = BossBase.X + (i == 0 ? -1.f : 1.f) * CurtainWidth * 0.25f;
		const FVector Center(Cx, BossBase.Y + CurtainYOffset + i * 2.f, BossBase.Z + CurtainHeight * 0.5f - 20.f);
		const FVector Loc = Center - Scale * B.Origin;
		M->SetWorldLocation(Loc);
		Flats.Add(M); FlatBaseLoc.Add(Loc);
	}
}

void AFCStageShow::SetCurtainRise(float A)
{
	for (int32 i = 0; i < Flats.Num(); ++i) if (Flats[i]) Flats[i]->SetWorldLocation(FlatBaseLoc[i] + FVector(0, 0, A * CurtainTravel));
}

// ------------------------------------------------------------------ lights
void AFCStageShow::ApplyStageOverrides()
{
	static TWeakObjectPtr<UMaterialParameterCollection> MPC;
	if (!MPC.IsValid()) MPC = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/FinalCut/Materials/MPC_Stage.MPC_Stage"));
	if (!MPC.IsValid() || !GetWorld()) return;
	UMaterialParameterCollectionInstance* I = GetWorld()->GetParameterCollectionInstance(MPC.Get());
	if (!I) return;
	FLinearColor PS, BS; float Dark = 0.f;
	// [H7] spotlights only in the Scene-1 theatre; elsewhere the entrance just dims (no blackout, no spot cones)
	const bool bSpotMap = FCLevelFlow::IsStageMap(this);
	const float SpotKeep = bSpotMap ? 1.f : 0.f;
	if (I->GetVectorParameterValue(TEXT("PlayerSpot"), PS)) { PS.A *= PlayerSpotMul * SpotKeep; I->SetVectorParameterValue(TEXT("PlayerSpot"), PS); }
	if (I->GetVectorParameterValue(TEXT("BossSpot"), BS)) { BS.A *= BossSpotMul * SpotKeep; I->SetVectorParameterValue(TEXT("BossSpot"), BS); }
	I->GetScalarParameterValue(TEXT("StageDark"), Dark);
	I->SetScalarParameterValue(TEXT("StageDark"), FMath::Max(Dark, bSpotMap ? DarkAmt : 0.45f * DarkAmt));
}

// ------------------------------------------------------------------ entrance
void AFCStageShow::BeginEntrance()
{
	AFCPencilCharacter* P = Pencil();
	if (!P || !P->GetBoss()) return;
	BossRef = P->GetBoss();
	State = EFCShowState::Entrance; T = 0.f;
	bCymbalDone = false; bWoke = false; NextRollAt = DarkFade; RollHits = 0; bTitleActive = false;
	DarkAmt = 0.f; BossSpotMul = 0.f; PlayerSpotMul = 0.f;
	P->bShowLock = true;
	BossRef->SetDormant(true);  // stays dormant (no AI, no damage) until the title card ends
	BuildCurtain(BossRef->GetActorLocation());
	SetCurtainRise(0.f);
	SetMusic(nullptr);
	UE_LOG(LogTemp, Log, TEXT("FCStageShow: entrance"));
}

void AFCStageShow::FinishEntrance(bool bSkipped)
{
	if (bTitleActive || bSkipped) UFCHUDWidget::NotifyTitleCard(FString(), FString());
	bTitleActive = false;
	for (UStaticMeshComponent* C : Flats) if (C) C->SetVisibility(false);
	DarkAmt = 0.f; BossSpotMul = 1.f; PlayerSpotMul = 1.f;
	if (AFCPencilCharacter* P = Pencil()) P->bShowLock = false;
	if (BossRef.IsValid() && !bWoke) BossRef->SetDormant(false);
	bWoke = true;
	if (!bEntranceSeen) { bEntranceSeen = true; SaveSeen(); }
	State = EFCShowState::Fight; T = 0.f;
	StopRoll();
	// Fight music from the boss kit (Malttugi: bgm_madang); a missing track falls back silently to bgm_fight.
	FString Fight = BossRef.IsValid() ? BossRef->Kit.FightMusic : FString(TEXT("bgm_fight"));
	if (Fight.IsEmpty() || !FPackageName::DoesPackageExist(FString(TEXT("/Game/FinalCut/Audio/")) + Fight)) Fight = TEXT("bgm_fight");
	SetMusic(*Fight, 0.34f);
	UE_LOG(LogTemp, Log, TEXT("FCStageShow: fight begins%s"), bSkipped ? TEXT(" (skipped)") : TEXT(""));
}

void AFCStageShow::TickEntrance(float Dt)
{
	if (bEntranceSeen && SkipPressed()) { FinishEntrance(true); return; }
	const float RollStart = DarkFade, CymbalT = DarkFade + RollDur;
	DarkAmt = FMath::Clamp(T / FMath::Max(0.01f, DarkFade), 0.f, 1.f);
	if (!bCymbalDone)
	{
		const float Rp = FMath::Clamp((T - RollStart) / FMath::Max(0.01f, RollDur), 0.f, 1.f);
		// Curtain rises (Z up) while the boss spot fades in.
		SetCurtainRise(Ease(Rp));
		BossSpotMul = Rp * Rp;
		PlayerSpotMul = 0.f;
		// Rapid rising-pitch snare placeholder roll.
		while (T >= RollStart && NextRollAt <= T && NextRollAt < CymbalT)
		{
			const float Hp = FMath::Clamp((NextRollAt - RollStart) / FMath::Max(0.01f, RollDur), 0.f, 1.f);
			if (!Roll && RollHits == 0)
			{
				if (USoundBase* S = Snd(TEXT("sfx_drumroll"))) Roll = UGameplayStatics::SpawnSound2D(this, S, 0.75f);
				FFCSound::PlayOne2D(this, TEXT("sfx_curtain"), 0.7f, 1.1f);
			}
			(void)Hp;
			NextRollAt += FMath::Lerp(0.16f, 0.045f, Hp); ++RollHits;
		}
		if (T >= CymbalT)
		{
			bCymbalDone = true;
			SetCurtainRise(1.f); BossSpotMul = 1.f;
			StopRoll();
			FFCSound::PlayOne2D(this, TEXT("sfx_cymbal"), 0.9f, 1.f);
			FFCSound::PlayOne2D(this, TEXT("sfx_sparkle"), 0.5f, 1.f);
			if (BossRef.IsValid()) UFCHUDWidget::NotifyTitleCard(BossRef->Kit.DisplayName, BossRef->Kit.Subtitle, TitleScaleIn, TitleHold);
			else UFCHUDWidget::NotifyTitleCard(TEXT("NEKORMANCER"), TEXT("the Cat Conjurer"), TitleScaleIn, TitleHold);
			bTitleActive = true;
			if (AFCPencilCharacter* P = Pencil()) P->AddCameraShake(14.f, 0.3f);
		}
	}
	else
	{
		PlayerSpotMul = FMath::Clamp((T - CymbalT) / FMath::Max(0.01f, PlayerSpotFade), 0.f, 1.f);
		DarkAmt = 1.f;  // stay fully dark behind the title; the pencil's own fight darkness takes over after
		if (T >= CymbalT + TitleScaleIn + TitleHold) FinishEntrance(false);
	}
}

// ------------------------------------------------------------------ exit
void AFCStageShow::BeginExit()
{
	AFCPencilCharacter* P = Pencil();
	if (State == EFCShowState::Entrance)  // killed during the entrance (test hook): clean up first
	{
		UFCHUDWidget::NotifyTitleCard(FString(), FString());
		bTitleActive = false; bWoke = true;
		if (P) P->bShowLock = false;
	}
	DarkAmt = 0.f; BossSpotMul = 1.f; PlayerSpotMul = 1.f;
	bFightLight = false; bFLAim = false;  // [H6]
	if (P && P->GetBoss()) BossRef = P->GetBoss();
	if (!BossRef.IsValid()) { State = EFCShowState::Idle; return; }
	BuildCurtain(BossRef->GetActorLocation());
	SetCurtainRise(1.f);
	State = EFCShowState::Exit; T = 0.f;
	SetMusic(nullptr);
	bBowStarted = false; bCurtainFalling = false; ApplauseAcc = 0.f; ApplauseT = -1.f;
	UE_LOG(LogTemp, Log, TEXT("FCStageShow: exit"));
}

void AFCStageShow::FinishExit()
{
	if (BossRef.IsValid()) BossRef->SetBow(false, 0.f);
	for (UStaticMeshComponent* C : Flats) if (C) C->SetVisibility(false);
	if (!bExitSeen) { bExitSeen = true; SaveSeen(); }
	State = EFCShowState::Idle; T = 0.f;
	SetMusic(TEXT("bgm_backstage"), 0.26f);
	UE_LOG(LogTemp, Log, TEXT("FCStageShow: exit done"));
}

void AFCStageShow::TickExit(float Dt)
{
	if (bExitSeen && SkipPressed()) { FinishExit(); return; }
	const float BowEnd = DeathSheetWait + BowDur, FallEnd = BowEnd + CurtainFallDur;
	if (T >= DeathSheetWait && BossRef.IsValid())
	{
		if (!bBowStarted) { bBowStarted = true; ApplauseT = 0.f; FFCSound::PlayOne2D(this, TEXT("sfx_applause"), 0.8f, 1.f); }
		const float Bp = FMath::Clamp((T - DeathSheetWait) / FMath::Max(0.01f, BowDur), 0.f, 1.f);
		BossRef->SetBow(Bp < 1.f, BowDepth * FMath::Sin(PI * Bp));  // dip down and back up once, then hands go away again
	}
	if (T >= BowEnd)
	{
		const float Fp = FMath::Clamp((T - BowEnd) / FMath::Max(0.01f, CurtainFallDur), 0.f, 1.f);
		SetCurtainRise(1.f - Fp * Fp);  // accelerates like it's dropping
		if (!bCurtainFalling && Fp < 1.f) { bCurtainFalling = true; FFCSound::PlayOne2D(this, TEXT("sfx_curtain"), 0.7f, 0.85f); }
		if (Fp >= 1.f && bCurtainFalling)
		{
			bCurtainFalling = false;
			FFCSound::Play2D(this, GShowSfx.LandThud, GShowSfx.LandThudCount, 0.6f, 0.9f);
		}
	}
	// Quiet applause placeholder: scattered small hits at random pitches.
	if (ApplauseT >= 0.f && ApplauseT < ApplauseDur)
	{
		ApplauseT += Dt;
		ApplauseAcc += Dt * 9.f;
		while (ApplauseAcc >= 1.f)
		{
			ApplauseAcc -= 1.f;

		}
	}
	if (T >= FallEnd && (ApplauseT < 0.f || ApplauseT >= ApplauseDur)) FinishExit();
}

// ------------------------------------------------------------------ tick
void AFCStageShow::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	float Dt = FApp::GetDeltaTime();  // real time: unaffected by the slow-mo
	Dt = FMath::Clamp(FMath::IsFinite(Dt) ? Dt : 0.f, 0.f, 0.1f);
	switch (State)
	{
	case EFCShowState::Entrance: T += Dt; TickEntrance(Dt); ApplyStageOverrides(); break;
	case EFCShowState::Exit: T += Dt; TickExit(Dt); break;
	default: if (bFightLight) ApplyFightLight(); break;  // [H6]
	}
}
