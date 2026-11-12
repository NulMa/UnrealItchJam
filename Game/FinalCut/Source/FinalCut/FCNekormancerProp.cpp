#include "FCNekormancerProp.h"
#include "FCSpriteComponent.h"
#include "FCCat.h"
#include "FCPencilCharacter.h"
#include "FCSwingComponent.h"
#include "FCSound.h"
#include "FCHUDWidget.h"
#include "EngineUtils.h"
#include "Engine/Engine.h"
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
}

void AFCNekormancerProp::BeginPlay()
{
	Super::BeginPlay();
	Body->SetSprite(LoadKitTex(Kit.Body, TEXT("Nekormancer_Body")), 4, 0.f);  // no line boil on the boss (held frame)
	HandA->SetSprite(LoadKitTex(Kit.HandA, TEXT("Nekormancer_HandA")), 4, 0.f);
	HandB->SetSprite(LoadKitTex(Kit.HandB, TEXT("Nekormancer_handB")), 4, 0.f);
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
	if (Step == EStep::Idle) return TEXT("Idle");
	switch (Pat)
	{
	case EPat::Reposition: return TEXT("Reposition");
	case EPat::Swap: return TEXT("Swap");
	case EPat::CatDash: return TEXT("CatDash");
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

void AFCNekormancerProp::ReceiveFCHit(float Damage, int32 Stage, const FVector& Dir)
{
	if (Step == EStep::Dead || bDormant) return;
	if (!FMath::IsFinite(Damage)) Damage = 0.f;
	TotalDamage += Damage;
	BossHP = FMath::Max(0.f, BossHP - Damage);
	PunchVel -= PunchStrength * (Stage + 1.f);
	FlashV = 1.f; FlashRate = 1.f / (0.06f + 0.02f * FMath::Clamp(Stage, 0, 2));
	if (!bPhase2 && BossHP <= MaxHP * 0.5f && BossHP > 0.f)
	{
		bPhase2 = true;
		OnPhase2();
	}
	if (BossHP <= 0.f) Die();
}

void AFCNekormancerProp::OnPhase2()
{
	UE_LOG(LogTemp, Log, TEXT("FC: BOSS PHASE 2"));
	UFCHUDWidget::NotifyBanner(Kit.PhaseBanner);
}

void AFCNekormancerProp::CatImpact(const FVector& Pt, const FVector& Dir)
{
	AFCPencilCharacter* P = Cast<AFCPencilCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	FFCSound::PlayAt(this, TEXT("hit_m"), 5, Pt, 1.f, 0.9f);
	FFCSound::PlayAt(this, TEXT("hit_l_thud"), 5, Pt, 1.f, 0.8f);
	UFCHUDWidget::NotifyDamage(Pt + FVector(0, 0, 150.f), CatReflectDamage, 2);
	if (P)
	{
		if (P->Swing) P->Swing->PlayTimeFx(P->Swing->HitStopLarge, true);
		P->AddCameraShake(P->Swing ? P->Swing->ShakeLarge : 28.f, 0.4f);
		P->AddCameraKick(Dir, 45.f);
	}
	UE_LOG(LogTemp, Log, TEXT("FC: reflected cat hit boss for %.0f"), CatReflectDamage);
	ReceiveFCHit(CatReflectDamage, 2, FVector(Dir.X, 0.f, Dir.Z));
}

void AFCNekormancerProp::SetPartTint(const FLinearColor& C, bool bA, bool bB)
{
	if (bA) { HandA->SetTint(C); BaitA->SetTint(C); }
	if (bB) { HandB->SetTint(C); BaitB->SetTint(C); }
}

float AFCNekormancerProp::TelegraphLen() const
{
	const float Mul = bPhase2 ? 0.75f : 1.f;
	switch (Pat)
	{
	case EPat::Reposition: return 0.5f * Mul;
	case EPat::Swap: return 0.4f * Mul;
	case EPat::CatDash: return 0.7f * Mul;
	default: return 0.5f;
	}
}

float AFCNekormancerProp::HandZForBotZ(int32 I, float BotZ) const
{
	const UFCSpriteComponent* H = I == 0 ? HandA.Get() : HandB.Get();
	const FTexRect* R = I == 0 ? (bAltRects ? THandA : RHandA) : (bAltRects ? THandB : RHandB);
	const int32 N = I == 0 ? UE_ARRAY_COUNT(RHandA) : UE_ARRAY_COUNT(RHandB);
	return BotZ - ArtBottomCenter(H, R, N).Z;
}

void AFCNekormancerProp::BeginTelegraph()
{
	Step = EStep::Telegraph; StepT = 0.f;
	if (Pat == EPat::CatDash)
	{
		AFCPencilCharacter* P = Cast<AFCPencilCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
		int32 Bait = FMath::RandRange(0, 1);
		if (LastPat == EPat::CatDash && DashesLeft > 0) Bait = 1 - LastBait;  // second dash uses the other bait
		LastBait = Bait;
		--DashesLeft;
		SetPartTint(AccentCol, Bait == 0, Bait == 1);
		if (P)
		{
			const FVector B = BaitWorld(Bait), PL = P->GetActorLocation();
			FVector Away = FVector(PL.X - B.X, 0.f, PL.Z - B.Z).GetSafeNormal();
			if (Away.IsNearlyZero()) Away = FVector(-1, 0, 0);
			FVector Spawn = PL + Away * 1600.f;
			Spawn.Z = FMath::Max(Spawn.Z, 60.f);
			Spawn.Y = PL.Y + 40.f;
			FActorSpawnParameters SP; SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			if (AFCCat* C = GetWorld()->SpawnActor<AFCCat>(Spawn, FRotator::ZeroRotator, SP))
			{
				C->Init(this, Spawn, FVector(B.X, Spawn.Y, B.Z), TelegraphLen());
				CurCat = C;
			}
		}
	}
	else SetPartTint(AccentCol, true, true);
}

void AFCNekormancerProp::BeginActive()
{
	Step = EStep::Active; StepT = 0.f;
	SetPartTint(FLinearColor::White, true, true);
	if (Pat == EPat::Reposition)
	{
		AFCPencilCharacter* P = Cast<AFCPencilCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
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
}

void AFCNekormancerProp::BeginRecovery()
{
	Step = EStep::Recovery; StepT = 0.f;
	SetPartTint(FLinearColor::White, true, true);
}

void AFCNekormancerProp::ForcePattern(const FString& Name)
{
	if (Step == EStep::Dead || bDormant) return;
	if (ForcePatternImpl(Name)) return;
	EPat N = EPat::None;
	if (Name.Equals(TEXT("Reposition"), ESearchCase::IgnoreCase)) N = EPat::Reposition;
	else if (Name.Equals(TEXT("Swap"), ESearchCase::IgnoreCase)) N = EPat::Swap;
	else if (Name.Equals(TEXT("CatDash"), ESearchCase::IgnoreCase)) N = EPat::CatDash;
	if (N == EPat::None) { UE_LOG(LogTemp, Warning, TEXT("FC: ForcePattern unknown '%s'"), *Name); return; }
	SetPartTint(FLinearColor::White, true, true);
	// Snap an interrupted glide to its current values (HX/HZ already hold them).
	LastPat = Pat == EPat::None ? N : Pat;
	Pat = N;
	DashesLeft = (N == EPat::CatDash) ? (bPhase2 ? 2 : 1) : 0;
	LastPat = EPat::None;  // forced: no alternate-bait memory
	BeginTelegraph();
}

void AFCNekormancerProp::UpdateAI(float Dt)
{
	if (Step == EStep::Dead) return;
	if (bDormant) { StepT = 0.f; return; }
	StepT += Dt;
	switch (Step)
	{
	case EStep::Idle:
		if (StepT >= (bPhase2 ? 0.8f : 1.2f))
		{
			static const EPat All[] = { EPat::Reposition, EPat::Swap, EPat::CatDash };
			static const float W[] = { 2.f, 2.f, 4.f };
			float Tot = 0.f;
			for (int32 i = 0; i < 3; ++i) if (All[i] != Pat) Tot += W[i];  // Pat still holds the previous pattern
			float R = FMath::FRandRange(0.f, Tot);
			EPat Pick = EPat::CatDash;
			for (int32 i = 0; i < 3; ++i)
			{
				if (All[i] == Pat) continue;
				if (R <= W[i]) { Pick = All[i]; break; }
				R -= W[i];
			}
			LastPat = Pat; Pat = Pick;
			DashesLeft = (Pat == EPat::CatDash) ? (bPhase2 ? 2 : 1) : 0;
			BeginTelegraph();
		}
		break;
	case EStep::Telegraph:
	{
		const float A = FMath::Clamp(StepT / FMath::Max(0.01f, TelegraphLen()), 0.f, 1.f);
		const float Pulse = 0.5f + 0.5f * FMath::Sin(StepT * (14.f + 30.f * A));
		const FLinearColor C = FMath::Lerp(FLinearColor::White, AccentCol, 0.4f + 0.6f * Pulse);
		if (Pat == EPat::CatDash) SetPartTint(C, LastBait == 0, LastBait == 1);
		else SetPartTint(C, true, true);
		if (StepT >= TelegraphLen()) BeginActive();
		break;
	}
	case EStep::Active:
		if (Pat == EPat::Reposition || Pat == EPat::Swap)
		{
			const float Len = Pat == EPat::Reposition ? 0.8f : 0.6f;
			const float A = FMath::Clamp(StepT / Len, 0.f, 1.f), S = A * A * (3.f - 2.f * A);
			for (int32 i = 0; i < 2; ++i) { HX[i] = FMath::Lerp(HStartX[i], HTargX[i], S); HZ[i] = FMath::Lerp(HStartZ[i], HTargZ[i], S); }
			if (A >= 1.f) BeginRecovery();
		}
		else if (Pat == EPat::CatDash)
		{
			if (!CurCat.IsValid() || StepT > 8.f)
			{
				if (DashesLeft > 0) { LastPat = EPat::CatDash; BeginTelegraph(); }
				else BeginRecovery();
			}
		}
		break;
	case EStep::Recovery:
		if (StepT >= (Pat == EPat::CatDash ? 0.5f : 0.4f)) { Step = EStep::Idle; StepT = 0.f; }
		break;
	default: break;
	}
}

void AFCNekormancerProp::Die()
{
	if (Step == EStep::Dead) return;
	Step = EStep::Dead; Pat = EPat::None;
	SetPartTint(FLinearColor::White, true, true);
	for (TActorIterator<AFCCat> It(GetWorld()); It; ++It) It->Destroy();
	DeadT = 0.f;
	if (UTexture2D* T = LoadKitTex(Kit.Dead, TEXT("Nekormancer_Dead"))) Body->PlayOnce(T, 5, 6.f);
	UE_LOG(LogTemp, Log, TEXT("FC: THAT'S A WRAP! (boss defeated)"));
	UFCHUDWidget::NotifyWrap();
	if (AFCPencilCharacter* PP = Cast<AFCPencilCharacter>(UGameplayStatics::GetPlayerPawn(this, 0))) PP->OnBossDefeated();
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
	for (TActorIterator<AFCCat> It(GetWorld()); It; ++It) It->Destroy();
	CurCat.Reset();
	BossHP = MaxHP; bPhase2 = false; TotalDamage = 0.f;
	Step = EStep::Idle; Pat = EPat::None; LastPat = EPat::None; StepT = 0.f; DashesLeft = 0;
	HX[0] = -HandSpread; HX[1] = HandSpread; HZ[0] = HZ[1] = HandHeight;
	if (UTexture2D* T = LoadKitTex(Kit.Body, TEXT("Nekormancer_Body"))) Body->SetSprite(T, 4, 0.f);
	for (UFCSpriteComponent* C : { HandA.Get(), HandB.Get() }) C->SetVisibility(true);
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
	OnResetBoss();
}

void AFCNekormancerProp::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	DeltaTime = FMath::Clamp(FMath::IsFinite(DeltaTime) ? DeltaTime : 0.f, 0.f, 1.f / 30.f);
	Time += DeltaTime;
	if (Body->GetSizeCm().IsZero()) return;
	UpdateFacing();
	UpdateAI(DeltaTime);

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
	const FVector2D BodyMul(1.f - Punch, 1.f + Punch);
	Body->SetScaleMul(BodyMul);
	for (UFCSpriteComponent* C : { Body.Get(), HandA.Get(), HandB.Get(), BaitA.Get(), BaitB.Get() }) C->SetFlash(FlashV);

	// Hands bob; baits hang from the bottom-centre of the hand ART on lines.
	const float BobA = FMath::Sin(Time * BobSpeed) * BobAmp * HandBobMul[0];
	const float BobB = FMath::Sin(Time * BobSpeed + 1.7f) * BobAmp * HandBobMul[1];
	HandA->SetAnchor(FVector(Side * HX[0], 60.f, HZ[0] + BobA - BowDip));  // BowDip: [StageShow]
	HandB->SetAnchor(FVector(Side * HX[1], 60.f, HZ[1] + BobB - BowDip));
	FVector OA = ArtBottomCenter(HandA, bAltRects ? THandA : RHandA, UE_ARRAY_COUNT(RHandA)); OA.X *= Side;
	FVector OB = ArtBottomCenter(HandB, bAltRects ? THandB : RHandB, UE_ARRAY_COUNT(RHandB)); OB.X *= Side;
	const FVector BotA = HandA->GetRelativeLocation() + OA;
	const FVector BotB = HandB->GetRelativeLocation() + OB;
	const float BaitHalfH = BaitA->GetSizeCm().Y * 0.5f;  // bait art top = frame top (y0 = 0)
	const float SwayA = 30.f * FMath::Sin(Time * 3.f), SwayB = 30.f * FMath::Sin(Time * 3.f + 1.f);
	BaitA->SetAnchor(FVector(BotA.X + SwayA, BotA.Y + 10.f, BotA.Z - LineLength - BaitHalfH));
	BaitB->SetAnchor(FVector(BotB.X + SwayB, BotB.Y + 10.f, BotB.Z - LineLength - BaitHalfH));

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

	if (GFCDebugHitboxes)
	{
		for (const TArray<TObjectPtr<UBoxComponent>>* Arr : { &BodyBoxes, &HandABoxes, &HandBBoxes, &BaitABoxes, &BaitBBoxes })
			for (UBoxComponent* B : *Arr)
				DrawDebugBox(GetWorld(), B->GetComponentLocation(), B->GetScaledBoxExtent(), FColor::Magenta, false, 0.f, 0, 2.f);
	}
}

void AFCNekormancerProp::UpdateFacing()
{
	if (Step == EStep::Dead) return;
	const AFCPencilCharacter* P = Cast<AFCPencilCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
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
