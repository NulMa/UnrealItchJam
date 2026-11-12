#include "FCNekormancerProp.h"
#include "FCSpriteComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
struct FTexRect { int32 X0, Y0, X1, Y1; };  // texels in the sprite frame, origin top-left

// From docs/spike-hitboxes.json (5 cm per texel).
const FTexRect RBody[] = { {214,0,241,16}, {105,16,249,48}, {6,48,249,64}, {1,64,225,80}, {1,80,207,96}, {2,96,188,112}, {48,112,156,128}, {61,128,156,144}, {80,144,117,160}, {75,160,89,176} };
const FTexRect RHandA[] = { {2,96,49,144}, {7,144,18,160} };
const FTexRect RHandB[] = { {191,48,254,80}, {208,80,248,96} };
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

void PlaceBoxes(const UFCSpriteComponent* S, const TArray<TObjectPtr<UBoxComponent>>& Boxes, const FTexRect* R, const FVector2D& Mul)
{
	const FVector Ctr = S->GetRelativeLocation();
	for (int32 i = 0; i < Boxes.Num(); ++i)
	{
		const FTexRect& r = R[i];
		FVector O = TexelOffset(S, (r.X0 + r.X1) * 0.5f, (r.Y0 + r.Y1) * 0.5f);
		O.X *= Mul.X; O.Z *= Mul.Y;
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
	Body->SetSprite(FCLoadTex(TEXT("Nekormancer_Body")), 4, 10.f);
	HandA->SetSprite(FCLoadTex(TEXT("Nekormancer_HandA")), 4, 10.f);
	HandB->SetSprite(FCLoadTex(TEXT("Nekormancer_handB")), 4, 10.f);
	BaitA->SetSprite(FCLoadTex(TEXT("Nekormancer_BaitA")), 1, 0.f);
	BaitB->SetSprite(FCLoadTex(TEXT("Nekormancer_BaitB")), 1, 0.f);

	const FVector2D S = Body->GetSizeCm();
	HandHeight = S.Y * 0.5f;
	Body->SetAnchor(FVector(0, -30, 0));  // slightly behind hands/weapon (camera is at +Y)
}

void AFCNekormancerProp::ReceiveFCHit(float Damage, int32 Stage, const FVector& Dir)
{
	TotalDamage += Damage;
	PunchVel -= PunchStrength * (Stage + 1.f);
	FlashV = 1.f;
}

void AFCNekormancerProp::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	DeltaTime = FMath::Clamp(FMath::IsFinite(DeltaTime) ? DeltaTime : 0.f, 0.f, 1.f / 30.f);
	Time += DeltaTime;
	if (Body->GetSizeCm().IsZero()) return;

	// Damped scale punch + flash decay.
	PunchVel += (-250.f * Punch - 18.f * PunchVel) * DeltaTime;
	Punch += PunchVel * DeltaTime;
	if (!FMath::IsFinite(Punch) || !FMath::IsFinite(PunchVel)) { Punch = PunchVel = 0.f; }
	Punch = FMath::Clamp(Punch, -0.5f, 0.5f);
	FlashV = FMath::Max(0.f, FlashV - DeltaTime * 5.f);
	const FVector2D BodyMul(1.f - Punch, 1.f + Punch);
	Body->SetScaleMul(BodyMul);
	for (UFCSpriteComponent* C : { Body.Get(), HandA.Get(), HandB.Get(), BaitA.Get(), BaitB.Get() }) C->SetFlash(FlashV);

	// Hands bob; baits hang from the bottom-centre of the hand ART on lines.
	const float BobA = FMath::Sin(Time * BobSpeed) * BobAmp;
	const float BobB = FMath::Sin(Time * BobSpeed + 1.7f) * BobAmp;
	HandA->SetAnchor(FVector(-HandSpread, 60.f, HandHeight + BobA));
	HandB->SetAnchor(FVector(HandSpread, 60.f, HandHeight + BobB));
	const FVector BotA = HandA->GetRelativeLocation() + ArtBottomCenter(HandA, RHandA, UE_ARRAY_COUNT(RHandA));
	const FVector BotB = HandB->GetRelativeLocation() + ArtBottomCenter(HandB, RHandB, UE_ARRAY_COUNT(RHandB));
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
	PlaceBoxes(Body, BodyBoxes, RBody, BodyMul);
	PlaceBoxes(HandA, HandABoxes, RHandA, One);
	PlaceBoxes(HandB, HandBBoxes, RHandB, One);
	PlaceBoxes(BaitA, BaitABoxes, RBaitA, One);
	PlaceBoxes(BaitB, BaitBBoxes, RBaitB, One);

	if (GFCDebugHitboxes)
	{
		for (const TArray<TObjectPtr<UBoxComponent>>* Arr : { &BodyBoxes, &HandABoxes, &HandBBoxes, &BaitABoxes, &BaitBBoxes })
			for (UBoxComponent* B : *Arr)
				DrawDebugBox(GetWorld(), B->GetComponentLocation(), B->GetScaledBoxExtent(), FColor::Magenta, false, 0.f, 0, 2.f);
	}
}
