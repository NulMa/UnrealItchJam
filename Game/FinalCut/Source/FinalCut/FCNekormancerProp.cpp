#include "FCNekormancerProp.h"
#include "FCSpriteComponent.h"
#include "FCCat.h"
#include "FCPencilCharacter.h"
#include "FCSwingComponent.h"
#include "FCSound.h"
#include "FCHUDWidget.h"
#include "FCStageShow.h"
#include "FCTelegraph.h"
#include "FCUIStyle.h"
#include "EngineUtils.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
struct FTexRect { int32 X0, Y0, X1, Y1; };  // texels in the sprite frame, origin top-left

// From docs/spike-hitboxes.json (5 cm per texel).
const FTexRect RBody[] = { {214,0,241,16}, {105,16,249,48}, {6,48,249,64}, {1,64,225,80}, {1,80,207,96}, {2,96,188,112}, {48,112,156,128}, {61,128,156,144}, {80,144,117,160}, {75,160,89,176} };
const FTexRect RHandA[] = { {2,96,49,144}, {7,144,18,160} };
const FTexRect RHandB[] = { {191,48,254,80}, {208,80,248,96} };
// Malttugi (talchum boss) silhouettes, from the art bounding bands (Tools/gen_malttugi_art.py). Same box counts as above.
const FTexRect TBody[] = { {105,0,155,18}, {93,18,164,36}, {82,36,176,54}, {83,54,185,72}, {81,72,188,90}, {82,90,188,108}, {86,108,171,126}, {23,126,235,144}, {21,144,237,162}, {23,162,234,181} };
const FTexRect THandA[] = { {25,80,69,127}, {0,127,50,174} };
const FTexRect THandB[] = { {186,35,232,81}, {208,81,256,128} };
static_assert(UE_ARRAY_COUNT(TBody) == UE_ARRAY_COUNT(RBody) && UE_ARRAY_COUNT(THandA) == UE_ARRAY_COUNT(RHandA) && UE_ARRAY_COUNT(THandB) == UE_ARRAY_COUNT(RHandB), "box counts are fixed at construction");
const FTexRect RBaitA[] = { {6,0,59,48}, {5,48,42,56}, {6,56,28,64} };
const FTexRect RBaitB[] = { {47,0,58,8}, {13,8,59,32}, {6,32,44,56}, {6,56,13,64} };

UTexture2D* FCLoadTex(const TCHAR* Name)
{
	UTexture2D* T = LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/AniDoodle/Sprites/%s.%s"), Name, Name));
	if (!T) UE_LOG(LogTemp, Error, TEXT("FC: missing texture %s"), Name);
	return T;
}

void MakeBoxes(AActor* Owner, USceneComponent* Root, TArray<TObjectPtr<UBoxComponent>>& Out, const TCHAR* Prefix, int32 Count)
{
	for (int32 i = 0; i < Count; ++i)
	{
		UBoxComponent* B = Owner->CreateDefaultSubobject<UBoxComponent>(*FString::Printf(TEXT("%s%d"), Prefix, i));
		B->SetupAttachment(Root);
		B->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		B->SetCollisionResponseToAllChannels(ECR_Ignore);
		B->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);  // weapon sweeps hit; the player is never blocked
		B->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
		B->SetGenerateOverlapEvents(false);
		B->SetBoxExtent(FVector(10.f));
		B->SetHiddenInGame(true);
		Out.Add(B);
	}
}

/** Offset (cm, sprite-local X/Z) of a frame texel from the sprite quad centre. */
FVector TexelOffset(const UFCSpriteComponent* S, float Tx, float Ty)
{
	const FVector2D Sz = S->GetSizeCm();
	return FVector(Tx * S->CmPerTexel - Sz.X * 0.5f, 0.f, Sz.Y * 0.5f - Ty * S->CmPerTexel);
}

void PlaceBoxes(const UFCSpriteComponent* S, const TArray<TObjectPtr<UBoxComponent>>& Boxes, const FTexRect* R, const FVector2D& Mul, float Side)
{
	const FVector Ctr = S->GetRelativeLocation();
	for (int32 i = 0; i < Boxes.Num(); ++i)
	{
		const FTexRect& r = R[i];
		FVector O = TexelOffset(S, (r.X0 + r.X1) * 0.5f, (r.Y0 + r.Y1) * 0.5f);
		O.X *= Mul.X * Side; O.Z *= Mul.Y;
		Boxes[i]->SetRelativeLocation(Ctr + O);
		Boxes[i]->SetBoxExtent(FVector((r.X1 - r.X0) * 0.5f * S->CmPerTexel * Mul.X, 100.f, (r.Y1 - r.Y0) * 0.5f * S->CmPerTexel * Mul.Y), false);
	}
}

/** Bottom-centre of the opaque art (union of boxes), as an offset from the sprite centre. */
FVector ArtBottomCenter(const UFCSpriteComponent* S, const FTexRect* R, int32 N)
{
	int32 MinX = MAX_int32, MaxX = 0, MaxY = 0;
	for (int32 i = 0; i < N; ++i) { MinX = FMath::Min(MinX, R[i].X0); MaxX = FMath::Max(MaxX, R[i].X1); MaxY = FMath::Max(MaxY, R[i].Y1); }
	return TexelOffset(S, (MinX + MaxX) * 0.5f, (float)MaxY);
}
}

namespace
{
/** Half size (cm) of the opaque art union of a texel-rect table. */
FVector2D NekoArtHalfSize(const UFCSpriteComponent* S, const FTexRect* R, int32 N)
{
	int32 MinX = MAX_int32, MaxX = 0, MinY = MAX_int32, MaxY = 0;
	for (int32 i = 0; i < N; ++i) { MinX = FMath::Min(MinX, R[i].X0); MaxX = FMath::Max(MaxX, R[i].X1); MinY = FMath::Min(MinY, R[i].Y0); MaxY = FMath::Max(MaxY, R[i].Y1); }
	return FVector2D((MaxX - MinX) * 0.5f * S->CmPerTexel, (MaxY - MinY) * 0.5f * S->CmPerTexel);
}
inline float NekoSmooth(float A) { A = FMath::Clamp(A, 0.f, 1.f); return A * A * (3.f - 2.f * A); }
const FLinearColor NekoStunCol(0.6f, 1.f, 1.f, 1.f);
}

UTexture2D* AFCNekormancerProp::LoadKitTex(const FString& Name, const TCHAR* Fallback)
{
	if (Name.IsEmpty() || Name.Equals(Fallback, ESearchCase::CaseSensitive)) return FCLoadTex(Fallback);
	if (UTexture2D* T = LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/AniDoodle/Sprites/%s.%s"), *Name, *Name))) return T;
	UE_LOG(LogTemp, Warning, TEXT("FC: missing boss texture %s, falling back to %s"), *Name, Fallback);
	return FCLoadTex(Fallback);
}

FVector AFCNekormancerProp::HandArtBottomOffset(int32 I) const
{
	return I == 0 ? ArtBottomCenter(HandA, bAltRects ? THandA : RHandA, UE_ARRAY_COUNT(RHandA)) : ArtBottomCenter(HandB, bAltRects ? THandB : RHandB, UE_ARRAY_COUNT(RHandB));
}

FVector2D AFCNekormancerProp::HandArtHalfSize(int32 I) const
{
	return I == 0 ? NekoArtHalfSize(HandA, bAltRects ? THandA : RHandA, UE_ARRAY_COUNT(RHandA)) : NekoArtHalfSize(HandB, bAltRects ? THandB : RHandB, UE_ARRAY_COUNT(RHandB));
}

AFCNekormancerProp::AFCNekormancerProp()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));  // origin = ground contact point

	MakeBoxes(this, RootComponent, BodyBoxes, TEXT("BodyBox"), UE_ARRAY_COUNT(RBody));
	MakeBoxes(this, RootComponent, HandABoxes, TEXT("HandABox"), UE_ARRAY_COUNT(RHandA));
	MakeBoxes(this, RootComponent, HandBBoxes, TEXT("HandBBox"), UE_ARRAY_COUNT(RHandB));
	MakeBoxes(this, RootComponent, BaitABoxes, TEXT("BaitABox"), UE_ARRAY_COUNT(RBaitA));
	MakeBoxes(this, RootComponent, BaitBBoxes, TEXT("BaitBBox"), UE_ARRAY_COUNT(RBaitB));

	Body = CreateDefaultSubobject<UFCSpriteComponent>(TEXT("Body"));
	Body->SetupAttachment(RootComponent);
	Body->bPivotBottom = true;
	HandA = CreateDefaultSubobject<UFCSpriteComponent>(TEXT("HandA"));
	HandA->SetupAttachment(RootComponent);
	HandB = CreateDefaultSubobject<UFCSpriteComponent>(TEXT("HandB"));
	HandB->SetupAttachment(RootComponent);
	BaitA = CreateDefaultSubobject<UFCSpriteComponent>(TEXT("BaitA"));
	BaitA->SetupAttachment(RootComponent);
	BaitB = CreateDefaultSubobject<UFCSpriteComponent>(TEXT("BaitB"));
	BaitB->SetupAttachment(RootComponent);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	LineA = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LineA"));
	LineB = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LineB"));
	for (UStaticMeshComponent* L : { LineA.Get(), LineB.Get() })
	{
		L->SetupAttachment(RootComponent);
		if (Cube.Succeeded()) L->SetStaticMesh(Cube.Object);
		L->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		L->SetCastShadow(false);
	}
	// [H6] HP from the DPS budget (see FFCBossTuning); BeginPlay re-derives so edited tuning wins.
	MaxHP = Tuning.DerivedMaxHP();
	CatReflectDamage = FMath::RoundToFloat(MaxHP * Tuning.ReflectDamagePct);
}

void AFCNekormancerProp::BeginPlay()
{
	Super::BeginPlay();
	// [H6] DPS-budget HP + fixed-share reflect damage.
	if (Tuning.bDeriveMaxHP) MaxHP = Tuning.DerivedMaxHP();
	if (Tuning.ReflectDamagePct > 0.f) CatReflectDamage = FMath::Max(1.f, FMath::RoundToFloat(MaxHP * Tuning.ReflectDamagePct));
	UE_LOG(LogTemp, Log, TEXT("FC: %s MaxHP %.0f (TTK %.0fs x DPS %.1f x uptime %.2f), reflect %.0f"), *Kit.DisplayName, MaxHP, Tuning.TargetTTKSeconds, Tuning.ExpectedDPS, Tuning.UptimeFraction, CatReflectDamage);

	// [H6] the 4-frame sheets are real idle loops: play them (hands slightly off-tempo so they never tick in lockstep).
	Body->SetSprite(LoadKitTex(Kit.Body, TEXT("Nekormancer_Body")), 4, IdleFPS);
	HandA->SetSprite(LoadKitTex(Kit.HandA, TEXT("Nekormancer_HandA")), 4, IdleFPS * 0.91f);
	HandB->SetSprite(LoadKitTex(Kit.HandB, TEXT("Nekormancer_handB")), 4, IdleFPS * 1.09f);
	BaitA->SetSprite(LoadKitTex(Kit.BaitA, TEXT("Nekormancer_BaitA")), 1, 0.f);
	BaitB->SetSprite(LoadKitTex(Kit.BaitB, TEXT("Nekormancer_BaitB")), 1, 0.f);

	const FVector2D S = Body->GetSizeCm();
	HandHeight = S.Y * 0.5f - 300.f;  // follow the sunk body
	Body->SetAnchor(FVector(0, -30, -300.f));  // frame has ~4 m of empty space under the art: sink it so the giant body fits the side-view frame  // slightly behind hands/weapon (camera is at +Y)
	HX[0] = -HandSpread; HX[1] = HandSpread; HZ[0] = HZ[1] = HandHeight;
	BossHP = MaxHP;

	// Depth ink: body sits far back (light graphite), hands / baits / lines / cats in front (dark ink).
	Body->SetInkColor(UFCSpriteComponent::DepthInk(-300.f));
	for (UFCSpriteComponent* C : { HandA.Get(), HandB.Get(), BaitA.Get(), BaitB.Get() }) C->SetInkColor(UFCSpriteComponent::DepthInk(0.f));
	// Solid silhouette plates (flood-filled line art) so the boss reads as a figure, not just lines.
	for (UFCSpriteComponent* C : { HandA.Get(), HandB.Get(), BaitA.Get(), BaitB.Get() }) C->EnableFill(FLinearColor(0.045f, 0.035f, 0.035f, 1.f));
	Body->EnableFill(Kit.BodyFill);
	if (UMaterialInterface* Solid = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/FinalCut/Materials/M_SolidUnlit.M_SolidUnlit")))
		for (UStaticMeshComponent* L : { LineA.Get(), LineB.Get() })
		{
			UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Solid, L);
			M->SetVectorParameterValue(TEXT("Color"), UFCSpriteComponent::DepthInk(0.f));
			L->SetMaterial(0, M);
			L->SetRenderCustomDepth(true); L->SetCustomDepthStencilValue(1);  // keep the dark line out of the PP blank-paper threshold
		}
	if (!Kit.bHasBaits)  // variant without baits on lines (talchum fans): hide them and keep their boxes out of weapon sweeps
	{
		for (UFCSpriteComponent* C : { BaitA.Get(), BaitB.Get() }) C->SetVisibility(false);
		LineA->SetVisibility(false); LineB->SetVisibility(false);
		for (const TArray<TObjectPtr<UBoxComponent>>* Arr : { &BaitABoxes, &BaitBBoxes })
			for (UBoxComponent* B : *Arr) B->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	if (bDormant) SetDormant(true);
}

void AFCNekormancerProp::EndPlay(const EEndPlayReason::Type Reason)
{
	if (SlowHandle.IsValid()) { FTSTicker::GetCoreTicker().RemoveTicker(SlowHandle); SlowHandle.Reset(); }
	ClearStrikes();
	FFCTelegraph::ClearWorld(GetWorld());
	Super::EndPlay(Reason);
}

void AFCNekormancerProp::SetDormant(bool bOn)
{
	bDormant = bOn;
	StepT = 0.f;
	const FLinearColor Tint = bOn ? FLinearColor(0.62f, 0.62f, 0.62f, 1.f) : FLinearColor::White;
	for (UFCSpriteComponent* C : { Body.Get(), HandA.Get(), HandB.Get(), BaitA.Get(), BaitB.Get() }) if (C) C->SetTint(Tint);
}

namespace
{
const FLinearColor AccentCol(1.f, 0.3f, 0.02f, 1.f);
}

FString AFCNekormancerProp::GetPatternName() const { return PatternNameImpl(); }

FString AFCNekormancerProp::PatternNameImpl() const
{
	if (Step == EStep::Dead) return TEXT("Dead");
	if (bPhaseTrans) return TEXT("PhaseTransition");
	if (IsStaggered()) return TEXT("Staggered");
	if (Step == EStep::Idle) return TEXT("Idle");
	switch (Pat)
	{
	case EPat::Reposition: return TEXT("Reposition");
	case EPat::Swap: return TEXT("Swap");
	case EPat::CatDash: return TEXT("CatDash");
	case EPat::BaitDangle: return TEXT("BaitDangle");
	case EPat::PawSlam: return TEXT("PawSlam");
	case EPat::CardVolley: return TEXT("CardVolley");
	case EPat::HatPop: return TEXT("HatPop");
	case EPat::Crossfire: return TEXT("CrossfireDash");
	case EPat::KittenRain: return TEXT("KittenRain");
	case EPat::GrandFinale: return TEXT("GrandFinale");
	case EPat::Opening: return TEXT("Opening");
	default: return TEXT("Idle");
	}
}

FVector AFCNekormancerProp::GetBodyCenter() const { return Body->GetComponentLocation(); }

FVector AFCNekormancerProp::BaitWorld(int32 I) const { return (I == 0 ? BaitA : BaitB)->GetComponentLocation(); }

bool AFCNekormancerProp::OverlapsBody(const FVector& P, float Radius) const
{
	for (const UBoxComponent* B : BodyBoxes)
	{
		const FVector C = B->GetComponentLocation(), E = B->GetScaledBoxExtent();
		if (FMath::Abs(P.X - C.X) <= E.X + Radius && FMath::Abs(P.Z - C.Z) <= E.Z + Radius) return true;
	}
	return false;
}

AFCPencilCharacter* AFCNekormancerProp::Pencil() const { return Cast<AFCPencilCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)); }
float AFCNekormancerProp::PlaneY() const { const AFCPencilCharacter* P = Pencil(); return P ? P->GetActorLocation().Y : GetActorLocation().Y; }
float AFCNekormancerProp::BodySpriteX() const { return BodyOff.X; }
float AFCNekormancerProp::HXForArtWorldX(int32 I, float WorldX) const { return WorldX - GetActorLocation().X - HandOffX[I] - HandArtBottomOffset(I).X; }

// ================================================================== [H6] damage model
void AFCNekormancerProp::ReceiveFCHit(float Damage, int32 Stage, const FVector& Dir)
{
	if (Step == EStep::Dead || bDormant) return;
	if (!FMath::IsFinite(Damage)) Damage = 0.f;
	// Test hook (AFCPencilCharacter::ForceBossDefeat sends 2 x MaxHP): kill outright, past every gate.
	if (Damage >= MaxHP * 1.99f)
	{
		TotalDamage += BossHP; TotalDealt += BossHP;
		BossHP = 0.f;
		Die();
		return;
	}
	ApplyBossDamage(Damage, false, -1.f);
	if (bPhaseTrans && PhaseT > 0.f) { FlashV = FMath::Max(FlashV, 0.35f); return; }  // invulnerable: tiny flash, no recoil
	PunchVel -= PunchStrength * (Stage + 1.f);
	FlashV = 1.f; FlashRate = 1.f / (0.06f + 0.02f * FMath::Clamp(Stage, 0, 2));
	HitKickV += (Dir.X >= 0.f ? 1.f : -1.f) * 80.f * (FMath::Clamp(Stage, 0, 2) + 1.f);  // brief knock in the hit direction
}

float AFCNekormancerProp::GateHP() const
{
	if (!bPhase2) return MaxHP * Tuning.PhaseGatePct;
	if (Tuning.DesperationPct > 0.f && !bDesperationDone) return MaxHP * Tuning.DesperationPct;
	return 0.f;
}

void AFCNekormancerProp::ApplyBossDamage(float Raw, bool bReflect, float StaggerOverride)
{
	if (Step == EStep::Dead || bDormant || bPhaseTrans) return;  // invulnerable during the phase transition
	Raw = FMath::Max(0.f, FMath::IsFinite(Raw) ? Raw : 0.f);
	SinceHit = 0.f;
	float Mul = 1.f;
	if (!bReflect)
	{
		if (IsStaggered()) Mul *= Tuning.StaggerDamageMul;
		else if (bOpen) Mul *= OpeningMul;
		else if (Tuning.bReduceWhileAttacking && IsAttacking()) Mul *= Tuning.AttackingDamageMul;
		if (Tuning.bOpeningDiminish && (bOpen || IsStaggered()))
		{
			++OpeningHits;
			if (OpeningHits >= 5) Mul *= Tuning.DiminishMul2; else if (OpeningHits >= 3) Mul *= Tuning.DiminishMul;
		}
	}
	// Gates only (no per-hit cap): HP never passes the next gate until its transition / pattern has played.
	const float Gate = GateHP();
	float NewHP = BossHP - Raw * Mul;
	if (Gate > 0.f && NewHP < Gate) NewHP = FMath::Min(BossHP, Gate);
	NewHP = FMath::Max(0.f, NewHP);
	const float Dealt = BossHP - NewHP;
	BossHP = NewHP;
	TotalDamage += Dealt; TotalDealt += Dealt;
	if (!bReflect) TotalRaw += Raw;
	FDmgSample S; S.T = FightTime; S.Dealt = Dealt; S.Raw = bReflect ? 0.f : Raw;
	DmgLog.Add(S);

	if (!bPhase2 && BossHP <= MaxHP * Tuning.PhaseGatePct + 0.01f && BossHP > 0.f) { BeginPhaseTransition(); return; }
	if (bPhase2 && Tuning.DesperationPct > 0.f && !bDesperationDone && !bDesperationPending && !bDesperationActive && BossHP <= MaxHP * Tuning.DesperationPct + 0.01f && BossHP > 0.f)
	{
		bDesperationPending = true;
		UE_LOG(LogTemp, Log, TEXT("FC: %s desperation gate (HP %.0f)"), *Kit.DisplayName, BossHP);
		OnDesperationGate();
	}
	if (BossHP <= 0.f) { Die(); return; }
	if (!IsStaggered())
	{
		const float G = StaggerOverride >= 0.f ? StaggerOverride
			: bReflect ? Tuning.ReflectStagger
			: Tuning.StaggerPerHit + Tuning.StaggerPerPctHP * (Raw / FMath::Max(1.f, MaxHP)) * 100.f;
		AddStagger(G);
	}
}

void AFCNekormancerProp::AddStagger(float Amount)
{
	if (StaggerResistLeft > 0.f) Amount *= Tuning.StaggerResistMul;
	Stagger = FMath::Clamp(Stagger + FMath::Max(0.f, Amount), 0.f, Tuning.StaggerMax);
}

void AFCNekormancerProp::BeginStagger()
{
	StaggerLeft = FMath::Max(0.1f, Tuning.StaggerTime);
	Stagger = Tuning.StaggerMax;
	OnInterrupt();
	OpeningHits = 0;
	SinkTarget = -70.f;
	SetPartTint(NekoStunCol, true, true);
	const FVector BC = GetBodyCenter();
	FFCSound::PlayOne2D(this, TEXT("sfx_impact_heavy"), 0.9f, 0.9f);
	FFCSound::PlayAt(this, TEXT("hit_l_thud"), 5, BC, 1.f, 0.75f);
	UFCHUDWidget::NotifyText(BC + FVector(0, 0, 250.f), TEXT("STAGGER!"), FCUI::ColAccent, 1.4f);
	if (AFCPencilCharacter* P = Pencil())
	{
		if (P->Swing) P->Swing->PlayTimeFx(P->Swing->HitStopLarge * 0.7f, false);
		P->AddCameraShake(16.f, 0.3f);
	}
	PunchVel -= 5.f; FlashV = 1.f; FlashRate = 3.f;
	UE_LOG(LogTemp, Log, TEXT("FC: %s STAGGERED for %.1fs"), *Kit.DisplayName, StaggerLeft);
}

void AFCNekormancerProp::EndStagger()
{
	StaggerLeft = 0.f; Stagger = 0.f;
	StaggerResistLeft = Tuning.StaggerResistTime;
	SinkTarget = 0.f;
	SetPartTint(FLinearColor::White, true, true);
	Step = EStep::Idle; StepT = 0.f; Pat = EPat::None;
}

void AFCNekormancerProp::BeginPhaseTransition()
{
	bPhase2 = true;
	OnPhase2();
	bPhaseTrans = true; PhaseT = 0.f;
	Stagger = 0.f; StaggerLeft = 0.f; StaggerResistLeft = 0.f;
	OnInterrupt();
	SinkTarget = 0.f;
	UE_LOG(LogTemp, Log, TEXT("FC: %s phase transition (HP %.0f / %.0f)"), *Kit.DisplayName, BossHP, MaxHP);
	TickPhaseTransition(0.f, -1.f);
}

void AFCNekormancerProp::FinishDesperation()
{
	if (!bDesperationActive && !bDesperationPending) return;
	bDesperationActive = false; bDesperationPending = false; bDesperationDone = true;
	UE_LOG(LogTemp, Log, TEXT("FC: %s desperation done, gate released"), *Kit.DisplayName);
}

void AFCNekormancerProp::OnPhase2()
{
	UE_LOG(LogTemp, Log, TEXT("FC: BOSS PHASE 2"));
}

// Nekormancer "ENCORE!" (research 7): hit-stop + impact frame, squash, blackout + spot flicker, banner + cymbal, tempo up.
void AFCNekormancerProp::TickPhaseTransition(float T, float PrevT)
{
	auto At = [T, PrevT](float E) { return PrevT < E && T >= E; };
	AFCPencilCharacter* P = Pencil();
	const FVector BC = GetBodyCenter();
	if (At(0.f))
	{
		if (P)
		{
			if (P->Swing) P->Swing->PlayTimeFx(0.15f, false);
			if (!P->bReducedEffects) UFCHUDWidget::NotifyImpactFrame(BC);
			P->AddCameraShake(22.f, 0.4f);
			P->AddCameraKick(FVector(BC.X > P->GetActorLocation().X ? -1.f : 1.f, 0.f, 0.f), 35.f);
		}
		FFCSound::PlayAt(this, TEXT("hit_l_thud"), 5, BC, 1.f, 0.7f);
		AFCStageShow::SetFightLight(0.f, 0.5f);  // house + boss spot out
		PunchVel -= 8.f; FlashV = 1.f; FlashRate = 2.f;
	}
	if (At(0.45f)) PunchVel += 10.f;  // inflate -> shrink
	if (At(0.8f)) FFCSound::PlayOne2D(this, TEXT("sfx_slidewhistle"), 0.8f, 1.f);
	if (T >= 0.8f && T < 2.2f) AFCStageShow::SetFightLight(FMath::Fmod(T, 0.16f) < 0.08f ? 1.4f : 0.15f, 0.5f);  // spot flicker
	if (At(1.3f))
	{
		UFCHUDWidget::NotifyBanner(Kit.PhaseBanner);
		FFCSound::PlayOne2D(this, TEXT("sfx_cymbal"), 0.9f, 1.f);
		FFCSound::PlayOne2D(this, TEXT("sfx_sparkle"), 0.6f, 1.f);
		if (P) P->AddCameraShake(14.f, 0.3f);
		PunchVel -= 4.f;
	}
	if (At(2.2f)) { AFCStageShow::SetFightLight(1.2f, 1.f); AFCStageShow::SetMusicPitch(1.08f); }
}

void AFCNekormancerProp::OnPhaseTransitionEnd()
{
	SetPartTint(FLinearColor::White, true, true);
	Bag.Reset(); CycleAttacks = 0; LastAttack = EPat::None;
	bCrossfireDemo = true;  // first phase-2 attack demos the new rule slowly
	StartPattern(EPat::Crossfire);
}

void AFCNekormancerProp::CatImpact(const FVector& Pt, const FVector& Dir, float DamageOverride, float StaggerOverride)
{
	const float D = DamageOverride > 0.f ? DamageOverride : CatReflectDamage;
	AFCPencilCharacter* P = Pencil();
	FFCSound::PlayAt(this, TEXT("hit_m"), 5, Pt, 1.f, 0.9f);
	FFCSound::PlayAt(this, TEXT("hit_l_thud"), 5, Pt, 1.f, 0.8f);
	if (!bPhaseTrans) UFCHUDWidget::NotifyDamage(Pt + FVector(0, 0, 150.f), D, 2);
	if (P)
	{
		if (P->Swing) P->Swing->PlayTimeFx(P->Swing->HitStopLarge, true);
		P->AddCameraShake(P->Swing ? P->Swing->ShakeLarge : 28.f, 0.4f);
		P->AddCameraKick(Dir, 45.f);
	}
	UE_LOG(LogTemp, Log, TEXT("FC: reflected hit on boss for %.0f (fixed)"), D);
	if (Step == EStep::Dead || bDormant) return;
	ApplyBossDamage(D, true, StaggerOverride);
	PunchVel -= PunchStrength * 3.f;
	FlashV = 1.f; FlashRate = 1.f / 0.1f;
	HitKickV += (Dir.X >= 0.f ? 1.f : -1.f) * 240.f;
}

// ================================================================== [H6] DPS measurement
float AFCNekormancerProp::GetRollingDPS() const
{
	float Sum = 0.f;
	for (const FDmgSample& S : DmgLog) if (S.T >= FightTime - 5.f) Sum += S.Dealt;
	return Sum / FMath::Clamp(FightTime, 1.f, 5.f);
}

float AFCNekormancerProp::GetRollingRawDPS() const
{
	float Sum = 0.f;
	for (const FDmgSample& S : DmgLog) if (S.T >= FightTime - 5.f) Sum += S.Raw;
	return Sum / FMath::Clamp(FightTime, 1.f, 5.f);
}

void AFCNekormancerProp::LogDPS() const
{
	UE_LOG(LogTemp, Log, TEXT("FC DPS [%s] rolling5s dealt %.1f raw %.1f | avg %.1f | total dealt %.0f raw %.0f | t %.1fs | HP %.0f/%.0f | stagger %.0f%% | %s"),
		*Kit.DisplayName, GetRollingDPS(), GetRollingRawDPS(), GetAverageDPS(), TotalDealt, TotalRaw, FightTime, BossHP, MaxHP, GetStagger01() * 100.f, *GetPatternName());
}

void AFCNekormancerProp::ResetDPS()
{
	DmgLog.Reset(); FightTime = 0.f; TotalDealt = 0.f; TotalRaw = 0.f; NextDPSLog = 5.f;
}

// ================================================================== [H6] strikes / projectiles
void AFCNekormancerProp::AddStrike(const FFCZone& InZ, float At, float Len, const FVector& Knock)
{
	FStrike S;
	S.Z = InZ;
	S.Z.WindUp = FMath::Max(0.05f, At - AtkT);
	S.Z.Hold = Len;
	S.At = At; S.Len = Len; S.Knock = Knock;
	S.Zone = FFCTelegraph::Add(this, S.Z);
	Strikes.Add(S);
}

void AFCNekormancerProp::TickStrikes()
{
	AFCPencilCharacter* P = Pencil();
	int32 HitIdx = INDEX_NONE;
	for (int32 k = 0; k < Strikes.Num() && P; ++k)
	{
		const FStrike& S = Strikes[k];
		if (S.bDone || AtkT < S.At || AtkT > S.At + S.Len) continue;
		if (FFCTelegraph::Overlaps(S.Z, P)) { HitIdx = k; break; }
	}
	if (HitIdx != INDEX_NONE)
	{
		const FVector Knock = Strikes[HitIdx].Knock;
		const FString Name = GetPatternName();
		if (P->TakeHit(1, Knock))  // may change the flow (death card); touch Strikes only by index afterwards
		{
			if (Strikes.IsValidIndex(HitIdx)) Strikes[HitIdx].bDone = true;
			P->AddCameraKick(FVector(Knock.X, 0.f, 0.f), 25.f);
			UE_LOG(LogTemp, Log, TEXT("FC: %s strike hit player (%s)"), *Kit.DisplayName, *Name);
		}
	}
	Strikes.RemoveAll([this](const FStrike& S) { return AtkT > S.At + S.Len + 0.5f; });
}

void AFCNekormancerProp::ClearStrikes()
{
	for (const FStrike& S : Strikes) FFCTelegraph::Remove(S.Zone);
	Strikes.Reset();
}

AFCCat* AFCNekormancerProp::SpawnCat(const FVector& Spawn, const FVector& Bait, float Telegraph, const FFCCatOpts& Opts)
{
	UWorld* W = GetWorld();
	if (!W) return nullptr;
	FActorSpawnParameters SP; SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AFCCat* C = W->SpawnActor<AFCCat>(Spawn, FRotator::ZeroRotator, SP);
	if (!C) return nullptr;
	C->InitEx(this, Spawn, Bait, Telegraph, Opts);
	Cats.Add(C);
	return C;
}

bool AFCNekormancerProp::AnyCatAlive() const
{
	for (const TWeakObjectPtr<AFCCat>& C : Cats) if (C.IsValid() && !C->IsReflected()) return true;
	return false;
}

void AFCNekormancerProp::OnInterrupt()
{
	ClearStrikes();
	for (const TWeakObjectPtr<AFCCat>& C : Cats) if (C.IsValid() && !C->IsReflected() && !C->IsFriendly()) C->Destroy();
	Cats.Reset(); CurCat.Reset();
	BaitSwayMul = 1.f; bHoldHandOff = false;
	SetPartTint(FLinearColor::White, true, true);
	for (UFCSpriteComponent* H : { HandA.Get(), HandB.Get() }) if (H) H->SetTiltDeg(0.f);
	Step = EStep::Idle; Pat = EPat::None; StepT = 0.f; AtkT = 0.f;
	bOpen = false; OpeningMul = 1.f; AnticTarget = 0.f;
}

void AFCNekormancerProp::TickInterrupted(float Dt)
{
	const bool bUp = bPhaseTrans && PhaseT < 2.6f;
	for (int32 i = 0; i < 2; ++i)
	{
		HX[i] = FMath::FInterpTo(HX[i], i == 0 ? -HandSpread : HandSpread, Dt, 3.f);
		const float TZ = bUp ? HandHeight + 320.f : IsStaggered() ? HandZForBotZ(i, 60.f) : HandHeight;
		HZ[i] = FMath::FInterpTo(HZ[i], TZ, Dt, bUp ? 6.f : 4.f);
		HandBobMul[i] = FMath::FInterpTo(HandBobMul[i], IsStaggered() ? 0.25f : 1.f, Dt, 5.f);
		BaitDrop01[i] = FMath::FInterpTo(BaitDrop01[i], 0.f, Dt, 8.f);
	}
	if (bUp) { const float Pl = 0.5f + 0.5f * FMath::Sin(PhaseT * 18.f); SetPartTint(FMath::Lerp(FLinearColor::White, AccentCol, 0.3f + 0.5f * Pl), true, true); }
}

// ================================================================== Nekormancer patterns
void AFCNekormancerProp::SetPartTint(const FLinearColor& C, bool bA, bool bB)
{
	if (bA) { HandA->SetTint(C); BaitA->SetTint(C); }
	if (bB) { HandB->SetTint(C); BaitB->SetTint(C); }
}

/** Wind-up lengths (s). Research 7: light ~0.6, medium 0.8-1.0, heavy 2.0; phase 2 x Tuning.Phase2TelegraphMul. */
float AFCNekormancerProp::TelegraphLen() const
{
	float L = 0.5f;
	switch (Pat)
	{
	case EPat::Reposition: L = 0.5f; break;
	case EPat::Swap: L = 0.4f; break;
	case EPat::CatDash: L = 0.9f; break;
	case EPat::BaitDangle: L = 1.0f; break;
	case EPat::PawSlam: L = 0.8f; break;
	case EPat::CardVolley: L = 0.6f; break;
	case EPat::HatPop: L = 0.75f; break;
	case EPat::Crossfire: L = bCrossfireDemo ? 1.2f : 0.7f; break;
	case EPat::KittenRain: L = 0.8f; break;
	case EPat::GrandFinale: return 2.0f;
	case EPat::Opening: return 0.05f;
	default: break;
	}
	if (bPhase2 && !(Pat == EPat::Crossfire && bCrossfireDemo)) L *= Tuning.Phase2TelegraphMul;
	return L;
}

float AFCNekormancerProp::HandZForBotZ(int32 I, float BotZ) const
{
	const UFCSpriteComponent* H = I == 0 ? HandA.Get() : HandB.Get();
	const FTexRect* R = I == 0 ? (bAltRects ? THandA : RHandA) : (bAltRects ? THandB : RHandB);
	const int32 N = I == 0 ? UE_ARRAY_COUNT(RHandA) : UE_ARRAY_COUNT(RHandB);
	return BotZ - ArtBottomCenter(H, R, N).Z;
}

AFCNekormancerProp::EPat AFCNekormancerProp::NextFromBag()
{
	if (Bag.Num() == 0)
	{
		if (!bPhase2)
		{
			if (CyclesDone < 2) Bag = { EPat::CatDash, EPat::PawSlam };  // build-up: teach the reflect + the planted-hand opening first
			else Bag = { EPat::BaitDangle, EPat::CatDash, EPat::PawSlam, EPat::CardVolley, EPat::HatPop };
		}
		else Bag = { EPat::CatDash, EPat::PawSlam, EPat::CardVolley, EPat::HatPop, EPat::Crossfire, EPat::KittenRain };
		for (int32 i = Bag.Num() - 1; i > 0; --i) Bag.Swap(i, FMath::RandRange(0, i));
		if (Bag.Num() > 1 && Bag.Last() == LastAttack) Bag.Swap(Bag.Num() - 1, 0);  // never the same attack twice in a row
	}
	const EPat N = Bag.Pop();
	LastAttack = N;
	return N;
}

void AFCNekormancerProp::StartPattern(EPat N)
{
	LastPat = Pat; Pat = N;
	DashesLeft = (N == EPat::CatDash) ? (bPhase2 ? 2 : 1) : 0;
	BeginTelegraph();
}

void AFCNekormancerProp::BeginTelegraph()
{
	Step = EStep::Telegraph; StepT = 0.f; AtkT = 0.f; bAtkFlag = false;
	Cats.RemoveAll([](const TWeakObjectPtr<AFCCat>& C) { return !C.IsValid(); });
	AFCPencilCharacter* P = Pencil();
	const FVector A = GetActorLocation();
	const FVector PL = P ? P->GetActorLocation() : A + FVector(-1000.f, 0.f, 100.f);
	const float Y = PlaneY(), F = FloorZ(), Tl = TelegraphLen();
	AtkDirX = PL.X >= GetBodyCenter().X ? 1.f : -1.f;
	AnticTarget = (Pat == EPat::Reposition || Pat == EPat::Swap || Pat == EPat::Opening) ? 0.f : -AtkDirX * AnticipationCm;  // pull back before striking
	const FVector Knock(AtkDirX, 0.f, 0.3f);
	const float CatY = PL.Y + 40.f;
	auto Lane = [&](float SpawnX, float Z, float ToX, float WindUp, bool bGold, float Overshoot, float Radius = 90.f, float Speed = 0.f, float Scale = 1.f)
	{
		FFCCatOpts O; O.bParryable = bGold; O.Overshoot = Overshoot; O.Radius = Radius; O.Speed = Speed; O.Scale = Scale;
		return SpawnCat(FVector(SpawnX, CatY, Z), FVector(ToX, CatY, Z), WindUp, O);
	};

	switch (Pat)
	{
	case EPat::Reposition:
	{
		const float Dx = PL.X - A.X;  // drift toward the player's side, never away (research 3.2)
		StartDrift(FMath::Clamp(Dx * 0.25f + FMath::FRandRange(-150.f, 150.f), -DriftRange, DriftRange), DriftTime);
		SetPartTint(AccentCol, true, true);
		break;
	}
	case EPat::Swap: SetPartTint(AccentCol, true, true); break;
	case EPat::CatDash:
	{
		int32 Bait = FMath::RandRange(0, 1);
		if (LastPat == EPat::CatDash && DashesLeft > 0) Bait = 1 - LastBait;  // second dash uses the other bait
		LastBait = Bait;
		--DashesLeft;
		SetPartTint(AccentCol, Bait == 0, Bait == 1);
		if (P)
		{
			const FVector B = BaitWorld(Bait);
			FVector Away = FVector(PL.X - B.X, 0.f, PL.Z - B.Z).GetSafeNormal();
			if (Away.IsNearlyZero()) Away = FVector(-1, 0, 0);
			FVector Spawn = PL + Away * 1600.f;
			Spawn.Z = FMath::Max(Spawn.Z, 60.f);
			Spawn.Y = PL.Y + 40.f;
			FFCCatOpts O;  // gold: always parryable (the lesson of the fight)
			CurCat = SpawnCat(Spawn, FVector(B.X, Spawn.Y, B.Z), Tl, O);
			FFCSound::PlayAt(this, TEXT("whoosh"), 3, Spawn, 0.6f, 0.8f);
		}
		break;
	}
	case EPat::BaitDangle:
	{
		// One bait drops on the player, the other one side-step away: move.
		const float S = FMath::RandBool() ? 1.f : -1.f;
		float T0 = PL.X, T1 = PL.X + S * 650.f;
		if (T0 > T1) Swap(T0, T1);
		const int32 L = HX[0] <= HX[1] ? 0 : 1, R = 1 - L;
		AtkX[L] = T0; AtkX[R] = T1;
		bHoldHandOff = true;
		BaitSwayMul = 0.f;
		for (int32 i = 0; i < 2; ++i) { HStartX[i] = HX[i]; HStartZ[i] = HZ[i]; HTargX[i] = HXForArtWorldX(i, AtkX[i]); }
		const float HalfW = BaitA->GetSizeCm().X * 0.42f, H = BaitA->GetSizeCm().Y;
		for (int32 i = 0; i < 2; ++i)
			AddStrike(FFCZone::MakeRect(AtkX[i] - HalfW, AtkX[i] + HalfW, F, F + H, Tl, 0.6f, Y, 3), Tl, 0.6f, FVector(PL.X >= AtkX[i] ? 1.f : -1.f, 0.f, 0.3f));
		SetPartTint(AccentCol, true, true);
		FFCSound::PlayOne2D(this, TEXT("sfx_sparkle"), 0.5f, 0.8f);
		break;
	}
	case EPat::PawSlam:
	{
		AtkHand = 1 - AtkHand;
		AtkX[0] = PL.X;
		bHoldHandOff = true;
		const FVector2D HS = HandArtHalfSize(AtkHand);
		AddStrike(FFCZone::MakeRect(AtkX[0] - HS.X, AtkX[0] + HS.X, F, F + HS.Y * 2.f + 40.f, Tl, 0.15f, Y, 0), Tl, 0.15f, Knock);
		SetPartTint(AccentCol, AtkHand == 0, AtkHand == 1);
		FFCSound::PlayOne2D(this, TEXT("whoosh_0"), 0.7f, 0.6f);
		break;
	}
	case EPat::CardVolley:
	{
		// No card art: three dash cats from the hat side on alternating lanes (low = jump, high = stay down). The middle one is gold.
		const float SX = GetBodyCenter().X + AtkDirX * 250.f;
		const float Zs[3] = { F + 95.f, F + 330.f, F + 95.f };
		const float Step2 = 0.375f * (bPhase2 ? Tuning.Phase2TelegraphMul : 1.f);
		for (int32 i = 0; i < 3; ++i) Lane(SX, Zs[i], PL.X + AtkDirX * 300.f, Tl + i * Step2, i == 1, 1800.f);
		SetPartTint(AccentCol, true, true);
		FFCSound::PlayOne2D(this, TEXT("sfx_cards"), 0.8f, 1.f);
		break;
	}
	case EPat::HatPop:
	{
		PunchVel -= 6.f;  // the hat "inflates"
		FFCSound::PlayOne2D(this, TEXT("sfx_boing"), 0.8f, 1.f);
		Lane(GetBodyCenter().X + AtkDirX * 200.f, F + 55.f, PL.X + AtkDirX * 200.f, Tl, false, 2000.f, 55.f, 1700.f, 0.6f);  // kitten along the floor: jump
		SetPartTint(AccentCol, true, true);
		break;
	}
	case EPat::Crossfire:
	{
		const bool bLowLeft = FMath::RandBool(), bGoldLeft = FMath::RandBool();
		const float ZL = bLowLeft ? F + 95.f : F + 330.f, ZR = bLowLeft ? F + 330.f : F + 95.f;
		Lane(PL.X - 1700.f, ZL, PL.X, Tl, bGoldLeft, 1700.f);
		Lane(PL.X + 1700.f, ZR, PL.X, Tl, !bGoldLeft, 1700.f);
		SetPartTint(AccentCol, true, true);
		FFCSound::PlayOne2D(this, TEXT("whoosh_1"), 0.8f, 0.7f);
		break;
	}
	case EPat::KittenRain:
	{
		// No rabbit art: kittens drop in 4 of 5 columns, lit in the order they fall (0.4 s apart). The empty column is safe.
		TArray<float> Slots = { -800.f, -400.f, 0.f, 400.f, 800.f };
		Slots.RemoveAt(FMath::RandRange(0, Slots.Num() - 1));
		for (int32 i = Slots.Num() - 1; i > 0; --i) Slots.Swap(i, FMath::RandRange(0, i));
		for (int32 k = 0; k < Slots.Num(); ++k)
		{
			const float X = PL.X + Slots[k];
			FFCCatOpts O; O.bParryable = false; O.Overshoot = 0.f; O.Radius = 80.f; O.Speed = 3000.f; O.Scale = 0.7f;
			SpawnCat(FVector(X, CatY, F + 1400.f), FVector(X, CatY, F + 20.f), Tl + k * 0.4f, O);
		}
		SetPartTint(AccentCol, true, true);
		FFCSound::PlayOne2D(this, TEXT("sfx_bell"), 0.7f, 1.f);
		break;
	}
	case EPat::GrandFinale:
	{
		// Desperation: lights out, one spotlit safe lane; everything else is hit by both hands. Then one last gold cat.
		const float S = FMath::RandBool() ? 1.f : -1.f;
		AtkX[0] = PL.X + S * FMath::FRandRange(450.f, 750.f);  // safe lane centre
		const float SafeHalf = 280.f;
		AddStrike(FFCZone::MakeRect(AtkX[0] - 2800.f, AtkX[0] - SafeHalf, F, F + 700.f, Tl, 0.25f, Y, 3), Tl, 0.25f, FVector(-1.f, 0.f, 0.3f));
		AddStrike(FFCZone::MakeRect(AtkX[0] + SafeHalf, AtkX[0] + 2800.f, F, F + 700.f, Tl, 0.25f, Y, 3), Tl, 0.25f, FVector(1.f, 0.f, 0.3f));
		AFCStageShow::SetFightLight(0.f, 0.25f, true, FVector(AtkX[0], Y, F + 150.f), 0.3f);
		UFCHUDWidget::NotifyBanner(TEXT("GRAND FINALE!"));
		FFCSound::PlayOne2D(this, TEXT("sfx_drumroll"), 0.8f, 1.f);
		SetPartTint(AccentCol, true, true);
		break;
	}
	case EPat::Opening:
	{
		bOpen = true; OpeningMul = 1.f; OpeningHits = 0;
		SinkTarget = -45.f;
		FFCSound::PlayOne2D(this, TEXT("sfx_slidewhistle"), 0.6f, 0.75f);  // the magician runs out of breath
		break;
	}
	default: break;
	}
}

void AFCNekormancerProp::BeginActive()
{
	Step = EStep::Active; StepT = 0.f; bAtkFlag = false;
	AnticTarget = 0.f;
	if (Pat != EPat::Reposition && Pat != EPat::Swap && Pat != EPat::Opening) PunchVel -= 3.f;  // anticipation released: squash
	SetPartTint(FLinearColor::White, true, true);
	if (Pat == EPat::Reposition)
	{
		AFCPencilCharacter* P = Pencil();
		const float PX = P ? (P->GetActorLocation().X - GetActorLocation().X) : 0.f;  // hands are not mirrored
		const int32 L = HX[0] <= HX[1] ? 0 : 1, R = 1 - L;
		for (int32 i = 0; i < 2; ++i) { HStartX[i] = HX[i]; HStartZ[i] = HZ[i]; }
		HTargX[L] = PX - FMath::FRandRange(350.f, 900.f);
		HTargX[R] = PX + FMath::FRandRange(350.f, 900.f);
		const float MinBot = LineLength + BaitA->GetSizeCm().Y * 0.5f + 10.f;  // keep the bait above the floor
		for (int32 i = 0; i < 2; ++i) HTargZ[i] = HandZForBotZ(i, FMath::Max(FMath::FRandRange(100.f, 500.f), MinBot));
	}
	else if (Pat == EPat::Swap)
	{
		for (int32 i = 0; i < 2; ++i) { HStartX[i] = HX[i]; HStartZ[i] = HZ[i]; HTargX[i] = HX[1 - i]; HTargZ[i] = HZ[1 - i]; }
	}
	else if (Pat == EPat::PawSlam) { HStartZ[AtkHand] = HZ[AtkHand]; FFCSound::PlayOne2D(this, TEXT("whoosh_2"), 0.8f, 0.7f); }
	else if (Pat == EPat::GrandFinale) { for (int32 i = 0; i < 2; ++i) { HStartZ[i] = HZ[i]; HStartX[i] = HX[i]; } }
}

void AFCNekormancerProp::BeginRecovery()
{
	Step = EStep::Recovery; StepT = 0.f;
	SetPartTint(FLinearColor::White, true, true);
	for (UFCSpriteComponent* H : { HandA.Get(), HandB.Get() }) if (H) H->SetTiltDeg(0.f);
	for (int32 i = 0; i < 2; ++i) { HStartX[i] = HX[i]; HStartZ[i] = HZ[i]; }
}

void AFCNekormancerProp::ForcePattern(const FString& Name)
{
	if (Step == EStep::Dead || bDormant || bPhaseTrans) return;
	if (ForcePatternImpl(Name)) return;
	struct FName2Pat { const TCHAR* N; EPat P; };
	static const FName2Pat Table[] = {
		{ TEXT("Reposition"), EPat::Reposition }, { TEXT("Swap"), EPat::Swap }, { TEXT("CatDash"), EPat::CatDash },
		{ TEXT("BaitDangle"), EPat::BaitDangle }, { TEXT("PawSlam"), EPat::PawSlam }, { TEXT("CardVolley"), EPat::CardVolley },
		{ TEXT("HatPop"), EPat::HatPop }, { TEXT("CrossfireDash"), EPat::Crossfire }, { TEXT("Crossfire"), EPat::Crossfire },
		{ TEXT("KittenRain"), EPat::KittenRain }, { TEXT("GrandFinale"), EPat::GrandFinale }, { TEXT("Opening"), EPat::Opening } };
	EPat N = EPat::None;
	for (const FName2Pat& E : Table) if (Name.Equals(E.N, ESearchCase::IgnoreCase)) { N = E.P; break; }
	if (N == EPat::None) { UE_LOG(LogTemp, Warning, TEXT("FC: ForcePattern unknown '%s'"), *Name); return; }
	if (IsStaggered()) EndStagger();
	ClearStrikes();
	SetPartTint(FLinearColor::White, true, true);
	bOpen = false; SinkTarget = 0.f; bHoldHandOff = false; BaitSwayMul = 1.f;
	Pat = EPat::None;  // forced: no alternate-bait memory
	StartPattern(N);
	LastPat = EPat::None;
}

void AFCNekormancerProp::UpdateAI(float Dt)
{
	if (Step == EStep::Dead) return;
	if (bDormant) { StepT = 0.f; return; }
	StepT += Dt; AtkT += Dt;
	TickStrikes();
	AFCPencilCharacter* P = Pencil();
	const float PX = P ? P->GetActorLocation().X : GetActorLocation().X - 1000.f;

	// Desperation preempts at the next calm moment.
	if (bDesperationPending && (Step == EStep::Idle || Pat == EPat::Opening || Pat == EPat::Reposition || Pat == EPat::Swap))
	{
		bDesperationPending = false; bDesperationActive = true;
		bOpen = false; SinkTarget = 0.f;
		ClearStrikes();
		StartPattern(EPat::GrandFinale);
		return;
	}

	switch (Step)
	{
	case EStep::Idle:
		if (StepT >= (bPhase2 ? 0.6f : 0.9f))
		{
			EPat N;
			if (bRepositionNext) { bRepositionNext = false; N = EPat::Reposition; }
			else if (CycleAttacks >= (bPhase2 ? 3 : 2)) { N = EPat::Opening; CycleAttacks = 0; ++CyclesDone; }  // guaranteed opening every cycle
			else { N = NextFromBag(); ++CycleAttacks; }
			StartPattern(N);
		}
		break;

	case EStep::Telegraph:
	{
		const float Tl = TelegraphLen();
		const float A = FMath::Clamp(StepT / FMath::Max(0.01f, Tl), 0.f, 1.f);
		const float Pulse = 0.5f + 0.5f * FMath::Sin(StepT * (14.f + 30.f * A));
		const FLinearColor C = FMath::Lerp(FLinearColor::White, AccentCol, 0.4f + 0.6f * Pulse);  // hand flash channel
		if (Pat == EPat::CatDash) SetPartTint(C, LastBait == 0, LastBait == 1);
		else if (Pat == EPat::PawSlam) SetPartTint(C, AtkHand == 0, AtkHand == 1);
		else if (Pat != EPat::Opening) SetPartTint(C, true, true);

		if (Pat == EPat::BaitDangle)
		{
			const float S = NekoSmooth(StepT / FMath::Max(0.05f, Tl * 0.7f));
			for (int32 i = 0; i < 2; ++i) HX[i] = FMath::Lerp(HStartX[i], HTargX[i], S);
		}
		else if (Pat == EPat::PawSlam)
		{
			const int32 i = AtkHand;
			if (A < 0.6f && Strikes.Num() > 0)  // tracks the player for 60% of the wind-up, then locks (the zone moves with it)
			{
				AtkX[0] = FMath::FInterpTo(AtkX[0], PX, Dt, 6.f);
				FStrike& S = Strikes.Last();
				const float HalfW = (S.Z.Max.X - S.Z.Min.X) * 0.5f;
				S.Z.Min.X = AtkX[0] - HalfW; S.Z.Max.X = AtkX[0] + HalfW;
				FFCTelegraph::Update(S.Zone, S.Z);
			}
			HX[i] = FMath::FInterpTo(HX[i], HXForArtWorldX(i, AtkX[0]), Dt, 14.f);
			HZ[i] = FMath::FInterpTo(HZ[i], HandZForBotZ(i, 900.f), Dt, 8.f);
			HandBobMul[i] = FMath::FInterpTo(HandBobMul[i], 0.f, Dt, 10.f);
			if (UFCSpriteComponent* H = i == 0 ? HandA.Get() : HandB.Get()) H->SetTiltDeg(4.f * A * FMath::Sin(StepT * 50.f));  // trembling wind-up
		}
		else if (Pat == EPat::GrandFinale)
		{
			for (int32 i = 0; i < 2; ++i)
			{
				HZ[i] = FMath::FInterpTo(HZ[i], HandHeight + 350.f, Dt, 4.f);
				HX[i] = FMath::FInterpTo(HX[i], HXForArtWorldX(i, AtkX[0] + (i == 0 ? -900.f : 900.f)), Dt, 3.f);
			}
		}
		if (StepT >= Tl) BeginActive();
		break;
	}

	case EStep::Active:
		switch (Pat)
		{
		case EPat::Reposition:
		case EPat::Swap:
		{
			const float Len = Pat == EPat::Reposition ? 0.8f : 0.6f;
			const float A = FMath::Clamp(StepT / Len, 0.f, 1.f), S = A * A * (3.f - 2.f * A);
			for (int32 i = 0; i < 2; ++i) { HX[i] = FMath::Lerp(HStartX[i], HTargX[i], S); HZ[i] = FMath::Lerp(HStartZ[i], HTargZ[i], S); }
			if (A >= 1.f) BeginRecovery();
			break;
		}
		case EPat::CatDash:
			if (!CurCat.IsValid() || StepT > 8.f)
			{
				if (DashesLeft > 0) { LastPat = EPat::CatDash; BeginTelegraph(); }
				else BeginRecovery();
			}
			break;
		case EPat::BaitDangle:
		{
			const float T = StepT;
			const float D = T < 0.15f ? T / 0.15f : T < 0.6f ? 1.f : 1.f - (T - 0.6f) / 0.4f;
			BaitDrop01[0] = BaitDrop01[1] = FMath::Clamp(D, 0.f, 1.f);
			if (!bAtkFlag && T >= 0.15f) { bAtkFlag = true; FFCSound::PlayAt(this, TEXT("hit_m"), 5, BaitWorld(0), 0.8f, 0.8f); if (P) P->AddCameraShake(8.f, 0.15f); }
			if (T >= 1.f) { BaitDrop01[0] = BaitDrop01[1] = 0.f; BaitSwayMul = 1.f; bHoldHandOff = false; BeginRecovery(); }
			break;
		}
		case EPat::PawSlam:
		{
			const int32 i = AtkHand;
			const float T = StepT;
			if (T < 0.1f) HZ[i] = FMath::Lerp(HStartZ[i], HandZForBotZ(i, 0.f), T / 0.1f);
			else if (T < 1.3f)
			{
				HZ[i] = HandZForBotZ(i, 0.f);
				if (!bAtkFlag)
				{
					bAtkFlag = true; bOpen = true;  // planted hand = short opening (hit it, build stagger)
					FFCSound::PlayOne2D(this, TEXT("sfx_punch_cartoon"), 0.9f, 0.8f);
					FFCSound::PlayAt(this, TEXT("hit_l_thud"), 5, FVector(AtkX[0], PlaneY(), FloorZ()), 0.9f, 0.8f);
					if (P) P->AddCameraShake(14.f, 0.25f);
				}
			}
			else
			{
				bOpen = false;
				HZ[i] = FMath::FInterpTo(HZ[i], HandHeight, Dt, 6.f);
				HandBobMul[i] = FMath::FInterpTo(HandBobMul[i], 1.f, Dt, 4.f);
				if (T >= 1.7f) { bHoldHandOff = false; BeginRecovery(); }
			}
			break;
		}
		case EPat::CardVolley:
		case EPat::HatPop:
		case EPat::Crossfire:
		case EPat::KittenRain:
			if ((!AnyCatAlive() && StepT > 0.2f) || StepT > 6.f) { bCrossfireDemo = false; BeginRecovery(); }
			break;
		case EPat::GrandFinale:
		{
			const float T = StepT;
			for (int32 i = 0; i < 2; ++i) HZ[i] = T < 0.08f ? FMath::Lerp(HStartZ[i], HandZForBotZ(i, 0.f), T / 0.08f) : FMath::FInterpTo(HZ[i], HandZForBotZ(i, 0.f), Dt, 10.f);
			if (!bAtkFlag && T >= 0.08f)
			{
				bAtkFlag = true;
				FFCSound::PlayOne2D(this, TEXT("sfx_cymbal"), 1.f, 0.8f);
				FFCSound::PlayAt(this, TEXT("hit_l_thud"), 5, GetBodyCenter(), 1.f, 0.6f);
				if (P) { P->AddCameraShake(30.f, 0.5f); if (!P->bReducedEffects) UFCHUDWidget::NotifyImpactFrame(GetBodyCenter()); }
			}
			if (T >= 0.35f && bDesperationActive) FinishDesperation();  // gate released before the reflect chance
			if (T >= 0.4f && DashesLeft == 0)
			{
				DashesLeft = 1;  // spawned-once flag for this pattern
				AFCStageShow::SetFightLight(1.2f, 1.f);
				FFCCatOpts O; O.bParryable = true; O.ReflectDamage = MaxHP * Tuning.FinaleReflectPct;
				const float F = FloorZ(), CY = PlaneY() + 40.f;
				SpawnCat(FVector(GetBodyCenter().X + AtkDirX * 250.f, CY, F + 95.f), FVector(AtkX[0], CY, F + 95.f), 0.6f, O);
			}
			if (T >= 0.6f && !AnyCatAlive()) BeginRecovery();
			if (T > 6.f) BeginRecovery();
			break;
		}
		case EPat::Opening:
		{
			for (int32 i = 0; i < 2; ++i)
			{
				HZ[i] = FMath::FInterpTo(HZ[i], HandZForBotZ(i, 40.f), Dt, 4.f);  // hands sag to the floor: tired
				HandBobMul[i] = FMath::FInterpTo(HandBobMul[i], 0.3f, Dt, 4.f);
			}
			if (StepT >= 2.2f) { bOpen = false; SinkTarget = 0.f; bRepositionNext = true; BeginRecovery(); }
			break;
		}
		default: BeginRecovery(); break;
		}
		break;

	case EStep::Recovery:
	{
		// Hands that ended low drift back up toward the rest height.
		const bool bLowEnd = Pat == EPat::PawSlam || Pat == EPat::GrandFinale || Pat == EPat::Opening;
		if (bLowEnd) for (int32 i = 0; i < 2; ++i) { HZ[i] = FMath::FInterpTo(HZ[i], HandHeight, Dt, 5.f); HandBobMul[i] = FMath::FInterpTo(HandBobMul[i], 1.f, Dt, 5.f); }
		const float Len = Pat == EPat::CatDash ? 0.5f : Pat == EPat::GrandFinale ? 0.8f : bLowEnd ? 0.5f : 0.4f;
		if (StepT >= Len) { Step = EStep::Idle; StepT = 0.f; }
		break;
	}
	default: break;
	}
}

void AFCNekormancerProp::Die()
{
	if (Step == EStep::Dead) return;
	OnInterrupt();
	Step = EStep::Dead; Pat = EPat::None;
	bPhaseTrans = false; StaggerLeft = 0.f; bOpen = false; SinkTarget = 0.f;
	StartDrift(0.f, 0.8f);  // glide home so the curtain call lines up with the actor
	FFCTelegraph::ClearWorld(GetWorld());
	AFCStageShow::ClearFightLight();
	AFCStageShow::SetMusicPitch(1.f);
	SetPartTint(FLinearColor::White, true, true);
	for (TActorIterator<AFCCat> It(GetWorld()); It; ++It) It->Destroy();
	DeadT = 0.f;
	if (UTexture2D* T = LoadKitTex(Kit.Dead, TEXT("Nekormancer_Dead"))) Body->PlayOnce(T, 5, 6.f);
	UE_LOG(LogTemp, Log, TEXT("FC: THAT'S A WRAP! (boss defeated)"));
	LogDPS();
	UFCHUDWidget::NotifyWrap();
	if (AFCPencilCharacter* PP = Pencil()) PP->OnBossDefeated();
	// Slow-mo for 0.5 real seconds (re-asserted every real tick so other hit-stop users can't cut it short).
	if (SlowHandle.IsValid()) FTSTicker::GetCoreTicker().RemoveTicker(SlowHandle);
	float Left = 0.5f;
	TWeakObjectPtr<AFCNekormancerProp> Self(this);
	SlowHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Self, Left](float RealDt) mutable
	{
		Left -= FMath::Min(RealDt, 0.05f);
		if (Left > 0.f && Self.IsValid()) { UGameplayStatics::SetGlobalTimeDilation(Self.Get(), 0.2f); return true; }
		if (Self.IsValid()) UGameplayStatics::SetGlobalTimeDilation(Self.Get(), 1.f);
		return false;
	}), 0.f);
}

// [StageShow] bow after death: hands come back (baits/lines stay hidden), dip down and up, then vanish again.
void AFCNekormancerProp::SetBow(bool bOn, float DipCm)
{
	if (bOn && !bBowActive)
		for (UFCSpriteComponent* C : { HandA.Get(), HandB.Get() }) { C->SetScaleMul(FVector2D(1.0, 1.0)); C->SetVisibility(true); }
	if (!bOn && bBowActive)
		for (UFCSpriteComponent* C : { HandA.Get(), HandB.Get() }) C->SetVisibility(false);
	bBowActive = bOn; BowDip = bOn ? DipCm : 0.f;
}

void AFCNekormancerProp::ResetBoss()
{
	if (SlowHandle.IsValid()) { FTSTicker::GetCoreTicker().RemoveTicker(SlowHandle); SlowHandle.Reset(); }
	ClearStrikes();
	FFCTelegraph::ClearWorld(GetWorld());
	AFCStageShow::ClearFightLight();
	AFCStageShow::SetMusicPitch(1.f);
	for (TActorIterator<AFCCat> It(GetWorld()); It; ++It) It->Destroy();
	Cats.Reset();
	CurCat.Reset();
	BossHP = MaxHP; bPhase2 = false; TotalDamage = 0.f;
	Step = EStep::Idle; Pat = EPat::None; LastPat = EPat::None; StepT = 0.f; DashesLeft = 0;
	HX[0] = -HandSpread; HX[1] = HandSpread; HZ[0] = HZ[1] = HandHeight;
	if (UTexture2D* T = LoadKitTex(Kit.Body, TEXT("Nekormancer_Body"))) Body->SetSprite(T, 4, IdleFPS);
	for (UFCSpriteComponent* C : { HandA.Get(), HandB.Get() }) { C->SetVisibility(true); C->SetTiltDeg(0.f); }
	if (Kit.bHasBaits)
	{
		for (UFCSpriteComponent* C : { BaitA.Get(), BaitB.Get() }) C->SetVisibility(true);
		LineA->SetVisibility(true); LineB->SetVisibility(true);
	}
	DeadT = -1.f; Body->SetVisibility(true);
	bBowActive = false; BowDip = 0.f;  // [StageShow]
	for (UFCSpriteComponent* C : { HandA.Get(), HandB.Get(), BaitA.Get(), BaitB.Get() }) C->SetScaleMul(FVector2D(1.0, 1.0));
	SetPartTint(FLinearColor::White, true, true);
	HandBobMul[0] = HandBobMul[1] = 1.f;
	// [H6] damage model / sequencer / life
	Stagger = 0.f; StaggerLeft = 0.f; StaggerResistLeft = 0.f; SinceHit = 100.f;
	bPhaseTrans = false; PhaseT = 0.f;
	bDesperationPending = bDesperationActive = bDesperationDone = false;
	bOpen = false; OpeningMul = 1.f; OpeningHits = 0;
	ResetDPS();
	Bag.Reset(); LastAttack = EPat::None; CycleAttacks = 0; CyclesDone = 0; bCrossfireDemo = false; bRepositionNext = false;
	BaitDrop01[0] = BaitDrop01[1] = 0.f; BaitSwayMul = 1.f; bHoldHandOff = false; AtkT = 0.f;
	DriftFrom = DriftTo = DriftX = 0.f; DriftT = 1.f; AnticX = AnticTarget = 0.f; HitKick = HitKickV = 0.f; SinkZ = SinkTarget = 0.f;
	BodyOff = FVector2D::ZeroVector;
	for (int32 i = 0; i < 2; ++i) { HandOffX[i] = 0.f; HandOffZ[i] = 0.f; }
	OnResetBoss();
}

// ================================================================== [H6] life
void AFCNekormancerProp::StartDrift(float ToX, float Dur)
{
	DriftFrom = DriftX; DriftTo = ToX; DriftT = 0.f; DriftDur = FMath::Max(0.05f, Dur);
}

void AFCNekormancerProp::UpdateLife(float Dt)
{
	if (DriftT < 1.f) { DriftT = FMath::Min(1.f, DriftT + Dt / DriftDur); DriftX = FMath::Lerp(DriftFrom, DriftTo, NekoSmooth(DriftT)); }
	AnticX = FMath::FInterpTo(AnticX, AnticTarget, Dt, 7.f);
	HitKickV += (-220.f * HitKick - 20.f * HitKickV) * Dt;
	HitKick = FMath::Clamp(HitKick + HitKickV * Dt, -60.f, 60.f);
	if (!FMath::IsFinite(HitKick) || !FMath::IsFinite(HitKickV)) HitKick = HitKickV = 0.f;
	SinkZ = FMath::FInterpTo(SinkZ, SinkTarget, Dt, 5.f);
	FloatMul = FMath::FInterpTo(FloatMul, IsDead() ? 0.f : 1.f, Dt, 3.f);
	// Sine float as an offset on the (drifting) anchor; Lissajous X/Z phases (research 3.2).
	const float FX = FloatXAmp * FMath::Sin(2.f * PI * FloatXHz * Time + 1.3f) * FloatMul;
	const float FZ = FloatZAmp * FMath::Sin(2.f * PI * FloatZHz * Time) * FloatMul;
	BodyOff = FVector2D(DriftX + FX + AnticX + HitKick, SinkZ + FZ);
	// Hands follow the body with a lag (follow-through); held still while an attack aims them at world points.
	if (!bHoldHandOff)
		for (int32 i = 0; i < 2; ++i)
		{
			const float K = HandLagSpeed * (i == 0 ? 1.f : 0.8f);
			HandOffX[i] = FMath::FInterpTo(HandOffX[i], DriftX + FX * 0.6f, Dt, K);
			HandOffZ[i] = FMath::FInterpTo(HandOffZ[i], FZ * 0.8f + SinkZ * 0.5f, Dt, K);
		}
}

// ================================================================== tick
void AFCNekormancerProp::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	DeltaTime = FMath::Clamp(FMath::IsFinite(DeltaTime) ? DeltaTime : 0.f, 0.f, 1.f / 30.f);
	Time += DeltaTime;
	if (Body->GetSizeCm().IsZero()) return;
	UpdateFacing();

	// [H6] shared boss clock: fight time / DPS log, stagger meter, phase transition; then the AI (or the interrupted pose).
	if (IsDead() || bDormant) UpdateAI(DeltaTime);
	else
	{
		FightTime += DeltaTime; SinceHit += DeltaTime;
		if (bLogDPS && FightTime >= NextDPSLog)
		{
			NextDPSLog = FightTime + 5.f;
			if (GetRollingDPS() > 0.f || GetRollingRawDPS() > 0.f) LogDPS();
		}
		DmgLog.RemoveAll([this](const FDmgSample& S) { return S.T < FightTime - 6.f; });
		if (IsStaggered())
		{
			StaggerLeft -= DeltaTime;
			Stagger = Tuning.StaggerMax * FMath::Clamp(StaggerLeft / FMath::Max(0.1f, Tuning.StaggerTime), 0.f, 1.f);
			if (StaggerLeft <= 0.f) EndStagger();
		}
		else
		{
			StaggerResistLeft = FMath::Max(0.f, StaggerResistLeft - DeltaTime);
			if (SinceHit > Tuning.StaggerDecayDelay) Stagger = FMath::Max(0.f, Stagger - Tuning.StaggerDecayPerSec * DeltaTime);
			if (Stagger >= Tuning.StaggerMax && !bPhaseTrans && !bDesperationActive && !bDesperationPending) BeginStagger();
		}
		if (bPhaseTrans)
		{
			const float Prev = PhaseT;
			PhaseT += DeltaTime;
			TickPhaseTransition(PhaseT, Prev);
			if (PhaseT >= Tuning.PhaseTransitionTime)
			{
				bPhaseTrans = false;
				UE_LOG(LogTemp, Log, TEXT("FC: %s phase transition done"), *Kit.DisplayName);
				OnPhaseTransitionEnd();
			}
		}
		if (bPhaseTrans || IsStaggered()) TickInterrupted(DeltaTime);
		else UpdateAI(DeltaTime);
	}
	UpdateLife(DeltaTime);

	// Death: hands / baits / lines shrink away, body plays the 5-frame clip (6 fps) then hides 0.4 s after the last frame.
	if (DeadT >= 0.f)
	{
		DeadT += DeltaTime;
		const float F = FMath::Clamp(DeadT / 0.4f, 0.f, 1.f);
		if (!bBowActive)  // [StageShow] the bow keeps the hands alive
		for (UFCSpriteComponent* C : { HandA.Get(), HandB.Get(), BaitA.Get(), BaitB.Get() })
		{
			C->SetScaleMul(FVector2D(1.0 - 0.9 * F, 1.0 - 0.9 * F));
			if (F >= 1.f) C->SetVisibility(false);
		}
		if (F >= 1.f) { LineA->SetVisibility(false); LineB->SetVisibility(false); }
		if (DeadT >= 5.f / 6.f + 0.4f) Body->SetVisibility(false);
	}

	// Damped scale punch + flash decay.
	PunchVel += (-250.f * Punch - 18.f * PunchVel) * DeltaTime;
	Punch += PunchVel * DeltaTime;
	if (!FMath::IsFinite(Punch) || !FMath::IsFinite(PunchVel)) { Punch = PunchVel = 0.f; }
	Punch = FMath::Clamp(Punch, -0.5f, 0.5f);
	FlashV = FMath::Max(0.f, FlashV - DeltaTime * FlashRate);
	const float Side = 1.f;  // hands/baits/lines never mirror; only the body does
	const float BodySide = bFlipped ? -1.f : 1.f;
	const float Breath = 1.f + 0.02f * FMath::Sin(2.f * PI * FloatZHz * Time + 0.6f) * FloatMul;  // [H6] breathing
	const FVector2D BodyMul(1.f - Punch, (1.f + Punch) * Breath);
	Body->SetScaleMul(BodyMul);
	Body->SetAnchor(FVector(BodyOff.X, -30.f, -300.f + BodyOff.Y));  // [H6] float / drift / anticipation / hit kick
	for (UFCSpriteComponent* C : { Body.Get(), HandA.Get(), HandB.Get(), BaitA.Get(), BaitB.Get() }) C->SetFlash(FlashV);

	// Hands bob; baits hang from the bottom-centre of the hand ART on lines.
	const float BobA = FMath::Sin(Time * BobSpeed) * BobAmp * HandBobMul[0];
	const float BobB = FMath::Sin(Time * BobSpeed + 1.7f) * BobAmp * HandBobMul[1];
	HandA->SetAnchor(FVector(Side * HX[0] + HandOffX[0], 60.f, HZ[0] + HandOffZ[0] + BobA - BowDip));  // BowDip: [StageShow]
	HandB->SetAnchor(FVector(Side * HX[1] + HandOffX[1], 60.f, HZ[1] + HandOffZ[1] + BobB - BowDip));
	FVector OA = ArtBottomCenter(HandA, bAltRects ? THandA : RHandA, UE_ARRAY_COUNT(RHandA)); OA.X *= Side;
	FVector OB = ArtBottomCenter(HandB, bAltRects ? THandB : RHandB, UE_ARRAY_COUNT(RHandB)); OB.X *= Side;
	const FVector BotA = HandA->GetRelativeLocation() + OA;
	const FVector BotB = HandB->GetRelativeLocation() + OB;
	const float BaitHalfH = BaitA->GetSizeCm().Y * 0.5f;  // bait art top = frame top (y0 = 0)
	const float SwayA = 30.f * FMath::Sin(Time * 3.f) * BaitSwayMul, SwayB = 30.f * FMath::Sin(Time * 3.f + 1.f) * BaitSwayMul;
	// [H6] Bait drop: the line pays out until the bait bottom touches the floor (actor-relative Z 0).
	const float DropA = BaitDrop01[0] * FMath::Max(0.f, BotA.Z - LineLength - 2.f * BaitHalfH);
	const float DropB = BaitDrop01[1] * FMath::Max(0.f, BotB.Z - LineLength - 2.f * BaitHalfH);
	BaitA->SetAnchor(FVector(BotA.X + SwayA, BotA.Y + 10.f, BotA.Z - LineLength - DropA - BaitHalfH));
	BaitB->SetAnchor(FVector(BotB.X + SwayB, BotB.Y + 10.f, BotB.Z - LineLength - DropB - BaitHalfH));

	// Vertical lines from hand-art bottom to bait top (cube is 100 cm, 4 cm thick).
	auto PlaceLine = [](UStaticMeshComponent* L, const FVector& Top, const FVector& Bot)
	{
		L->SetRelativeLocation((Top + Bot) * 0.5f + FVector(0, 5.f, 0));
		L->SetRelativeScale3D(FVector(0.04f, 0.04f, FMath::Abs(Top.Z - Bot.Z) / 100.f));
	};
	PlaceLine(LineA, BotA, BaitA->GetRelativeLocation() + FVector(0, 0, BaitHalfH));
	PlaceLine(LineB, BotB, BaitB->GetRelativeLocation() + FVector(0, 0, BaitHalfH));

	// Silhouette hitboxes follow the (bobbing / punched) sprites.
	const FVector2D One(1.0, 1.0);
	PlaceBoxes(Body, BodyBoxes, bAltRects ? TBody : RBody, BodyMul, BodySide);
	PlaceBoxes(HandA, HandABoxes, bAltRects ? THandA : RHandA, One, Side);
	PlaceBoxes(HandB, HandBBoxes, bAltRects ? THandB : RHandB, One, Side);
	PlaceBoxes(BaitA, BaitABoxes, RBaitA, One, Side);
	PlaceBoxes(BaitB, BaitBBoxes, RBaitB, One, Side);

	// Hitbox view (H): highlight the hittable silhouettes themselves (fill plates), never raw boxes (user 11/13).
	for (UFCSpriteComponent* C : { Body.Get(), HandA.Get(), HandB.Get(), BaitA.Get(), BaitB.Get() })
		if (C) C->SetPlateHighlight(GFCDebugHitboxes, FLinearColor(0.85f, 0.25f, 0.04f, 1.f));
}

void AFCNekormancerProp::UpdateFacing()
{
	if (Step == EStep::Dead) return;
	const AFCPencilCharacter* P = Pencil();
	if (!P) return;
	const float Dx = P->GetActorLocation().X - GetBodyCenter().X;
	if (!FMath::IsFinite(Dx)) return;
	if (PlayerSide == 0) PlayerSide = Dx >= 0.f ? 1 : -1;
	else if (FMath::Abs(Dx) > 150.f && (Dx > 0.f) != (PlayerSide > 0)) PlayerSide = Dx > 0.f ? 1 : -1;
	const bool bNewFlip = (PlayerSide > 0) == bArtFacesLeft;
	if (bNewFlip == bFlipped && bFacingInit) return;
	if (bFacingInit) PunchVel -= 2.5f;  // tiny squash punch on the flip
	bFacingInit = true; bFlipped = bNewFlip;
	Body->SetFlip(bFlipped);
}
