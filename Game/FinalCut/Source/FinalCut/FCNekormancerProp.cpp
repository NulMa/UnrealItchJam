#include "FCNekormancerProp.h"
#include "FCSpriteComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "UObject/ConstructorHelpers.h"

static UTexture2D* FCLoadTex(const TCHAR* Name)
{
	UTexture2D* T = LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/AniDoodle/Sprites/%s.%s"), Name, Name));
	if (!T) UE_LOG(LogTemp, Error, TEXT("FC: missing texture %s"), Name);
	return T;
}

AFCNekormancerProp::AFCNekormancerProp()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));  // origin = ground contact point

	HitBox = CreateDefaultSubobject<UBoxComponent>(TEXT("HitBox"));
	HitBox->SetupAttachment(RootComponent);
	HitBox->SetBoxExtent(FVector(700.f, 100.f, 600.f));
	HitBox->SetRelativeLocation(FVector(0, 0, 600.f));
	HitBox->SetCollisionProfileName(TEXT("BlockAll"));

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
	HitBox->SetBoxExtent(FVector(S.X * 0.3f, 100.f, S.Y * 0.5f));
	HitBox->SetRelativeLocation(FVector(0, 0, S.Y * 0.5f));
	HandHeight = S.Y * 0.5f;
	Body->SetAnchor(FVector(0, -30, 0));  // slightly behind hands/weapon (camera is at +Y)

	// Black lines, unlit-ish: use default cube material tinted via simple scale only (colour from engine default).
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
	Time += DeltaTime;
	if (Body->GetSizeCm().IsZero()) return;

	// Damped scale punch + flash decay.
	PunchVel += (-250.f * Punch - 18.f * PunchVel) * DeltaTime;
	Punch += PunchVel * DeltaTime;
	FlashV = FMath::Max(0.f, FlashV - DeltaTime * 5.f);
	Body->SetScaleMul(FVector2D(1.f - Punch, 1.f + Punch));
	for (UFCSpriteComponent* C : { Body.Get(), HandA.Get(), HandB.Get(), BaitA.Get(), BaitB.Get() }) C->SetFlash(FlashV);

	// Hands and baits bob.
	const float BobA = FMath::Sin(Time * BobSpeed) * BobAmp;
	const float BobB = FMath::Sin(Time * BobSpeed + 1.7f) * BobAmp;
	const FVector HA(-HandSpread, 60.f, HandHeight + BobA), HB(HandSpread, 60.f, HandHeight + BobB);
	HandA->SetAnchor(HA);
	HandB->SetAnchor(HB);
	const float HandHalfH = HandA->GetSizeCm().Y * 0.5f;
	const float BaitHalfH = BaitA->GetSizeCm().Y * 0.5f;
	const float Drop = 100.f + LineLength + BaitHalfH;  // hand art sits mid-frame; ~100 cm below centre
	const FVector PA = HA + FVector(30.f * FMath::Sin(Time * 3.f), 10.f, -Drop);
	const FVector PB = HB + FVector(30.f * FMath::Sin(Time * 3.f + 1.f), 10.f, -Drop);
	BaitA->SetAnchor(PA);
	BaitB->SetAnchor(PB);

	// Vertical lines from hand bottom to bait top (cube is 100 cm, 4 cm thick).
	auto PlaceLine = [](UStaticMeshComponent* L, const FVector& Top, const FVector& Bot)
	{
		L->SetRelativeLocation((Top + Bot) * 0.5f + FVector(0, 5.f, 0));
		L->SetRelativeScale3D(FVector(0.04f, 0.04f, FMath::Abs(Top.Z - Bot.Z) / 100.f));
	};
	PlaceLine(LineA, HA - FVector(0, 0, 100.f), PA + FVector(0, 0, BaitHalfH));
	PlaceLine(LineB, HB - FVector(0, 0, 100.f), PB + FVector(0, 0, BaitHalfH));
}
