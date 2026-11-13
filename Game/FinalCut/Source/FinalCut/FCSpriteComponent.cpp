#include "FCSpriteComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#if WITH_EDITOR
#include "TextureCompiler.h"
#endif

UFCSpriteComponent::UFCSpriteComponent()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Plane(TEXT("/Engine/BasicShapes/Plane.Plane"));
	if (Plane.Succeeded()) SetStaticMesh(Plane.Object);
	// UE roll is clockwise from behind: -90 sends plane normal (+Z) to -Y and plane +Y to +Z.
	SetRelativeRotation(FRotator(0.f, 0.f, 90.f));
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetCastShadow(false);
	SetRenderCustomDepth(true);
	SetCustomDepthStencilValue(1);  // sprites carry their own lines: skip PP ink outline
}

void UFCSpriteComponent::OnRegister()
{
	Super::OnRegister();
	EnsureMID();
}

void UFCSpriteComponent::EnsureMID()
{
	if (MID) return;
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/AniDoodle/M_SpriteFlipbook.M_SpriteFlipbook"));
	if (!Base) { UE_LOG(LogTemp, Error, TEXT("FC: M_SpriteFlipbook not found")); return; }
	MID = UMaterialInstanceDynamic::Create(Base, this);
	SetMaterial(0, MID);
	if (CurTex) MID->SetTextureParameterValue(TEXT("Tex"), CurTex);
	if (CurFrames > 0) { MID->SetScalarParameterValue(TEXT("Frames"), CurFrames); MID->SetScalarParameterValue(TEXT("FPS"), CurFPS); }
	MID->SetScalarParameterValue(TEXT("Flip"), bFlipState ? 1.f : 0.f);
	MID->SetScalarParameterValue(TEXT("Flash"), FlashState);
	MID->SetScalarParameterValue(TEXT("Loop"), 1.f);
	MID->SetVectorParameterValue(TEXT("InkColor"), InkState);
}

void UFCSpriteComponent::SetSprite(UTexture2D* Tex, int32 Frames, float FPS)
{
	if (!Tex) { UE_LOG(LogTemp, Warning, TEXT("FC: SetSprite null texture")); return; }
	Frames = FMath::Max(1, Frames);
	SyncPlateSprite(Tex, Frames, FPS, false);
	EnsureMID();
	const bool bSame = (Tex == CurTex && Frames == CurFrames);
	CurTex = Tex; CurFrames = Frames; CurFPS = FPS;
	if (!MID) return;
	MID->SetScalarParameterValue(TEXT("FPS"), FPS);
	MID->SetScalarParameterValue(TEXT("Loop"), 1.f);
	if (bSame) return;
	MID->SetTextureParameterValue(TEXT("Tex"), Tex);
	MID->SetScalarParameterValue(TEXT("Frames"), Frames);
#if WITH_EDITOR
	// Editor compiles textures asynchronously; until done the resource is a 32x32 placeholder.
	FTextureCompilingManager::Get().FinishCompilation({ Tex });
#endif
	SizeCm = FVector2D((Tex->GetSurfaceWidth() / Frames) * CmPerTexel, Tex->GetSurfaceHeight() * CmPerTexel);  // full size, not streamed mip
	FrameTexels = FVector2D(Tex->GetSurfaceWidth() / Frames, Tex->GetSurfaceHeight());
	ApplyScale();
	ApplyLocation();
}

void UFCSpriteComponent::SetFlip(bool bFlip)
{
	if (bFlip == bFlipState && MID) return;
	bFlipState = bFlip;
	if (Plate) Plate->SetFlip(bFlip);
	if (MID) MID->SetScalarParameterValue(TEXT("Flip"), bFlip ? 1.f : 0.f);
	ApplyLocation();
}

void UFCSpriteComponent::SetFlash(float Flash)
{
	if (Flash == FlashState && MID) return;
	FlashState = Flash;
	if (MID) MID->SetScalarParameterValue(TEXT("Flash"), Flash);
}

void UFCSpriteComponent::SetTint(const FLinearColor& Tint)
{
	EnsureMID();
	if (MID) MID->SetVectorParameterValue(TEXT("Tint"), Tint);
}

void UFCSpriteComponent::SetAnchor(const FVector& RelLoc)
{
	Anchor = RelLoc;
	ApplyLocation();
	if (Plate) Plate->SetAnchor(RelLoc);
}

void UFCSpriteComponent::SetScaleMul(const FVector2D& Mul)
{
	ScaleMul = FVector2D(FMath::IsFinite(Mul.X) ? FMath::Clamp(Mul.X, 0.1, 4.0) : 1.0, FMath::IsFinite(Mul.Y) ? FMath::Clamp(Mul.Y, 0.1, 4.0) : 1.0);
	ApplyScale();
	ApplyLocation();
	if (Plate) Plate->SetScaleMul(ScaleMul * (PlateMode == 2 ? PlateScale : 1.f));
}

void UFCSpriteComponent::ApplyScale()
{
	// Plane is 100x100 in XY; after the roll X -> world X (width), Y -> world Z (height).
	SetRelativeScale3D(FVector(SizeCm.X * ScaleMul.X / 100.0, SizeCm.Y * ScaleMul.Y / 100.0, 1.0));
}

void UFCSpriteComponent::ApplyLocation()
{
	FVector Off = bPivotBottom ? FVector(0.0, 0.0, SizeCm.Y * ScaleMul.Y * 0.5) : FVector::ZeroVector;
	if (bHasContent && FrameTexels.X > 0.0)
	{
		// Content centre relative to frame centre (texels; +X right, +Z up); mirrored when flipped.
		const double Cx = (ContentRect.Min.X + ContentRect.Max.X) * 0.5 - FrameTexels.X * 0.5;
		const double Cz = FrameTexels.Y * 0.5 - (ContentRect.Min.Y + ContentRect.Max.Y) * 0.5;
		Off += FVector(-(bFlipState ? -Cx : Cx) * CmPerTexel * ScaleMul.X, 0.0, -Cz * CmPerTexel * ScaleMul.Y);
	}
	SetRelativeLocation(Anchor + Off + (bIsPlate ? FVector(0.0, -3.0, 0.0) : FVector::ZeroVector));
}

void UFCSpriteComponent::SetContentRect(int32 X0, int32 Y0, int32 X1, int32 Y1)
{
	bHasContent = X1 > X0 && Y1 > Y0;
	ContentRect = FIntRect(X0, Y0, X1, Y1);
	ApplyLocation();
	if (Plate) Plate->SetContentRect(X0, Y0, X1, Y1);
}

void UFCSpriteComponent::SetTiltDeg(float Deg)
{
	if (!FMath::IsFinite(Deg)) Deg = 0.f;
	TiltState = Deg;
	if (Plate) Plate->SetTiltDeg(Deg);
	SetRelativeRotation(FQuat(FVector(0.f, 1.f, 0.f), FMath::DegreesToRadians(Deg)) * FQuat(FRotator(0.f, 0.f, 90.f)));
}

void UFCSpriteComponent::SetInkColor(const FLinearColor& Ink)
{
	InkState = Ink;
	EnsureMID();
	if (MID) MID->SetVectorParameterValue(TEXT("InkColor"), Ink);
}

void UFCSpriteComponent::PlayOnce(UTexture2D* Tex, int32 Frames, float FPS)
{
	if (!Tex) return;
	SetSprite(Tex, Frames, FPS);
	SyncPlateSprite(Tex, FMath::Max(1, Frames), FPS, true);
	if (!MID) return;
	// SetSprite early-outs on same tex; params below are always (re)set so the clip restarts.
	MID->SetScalarParameterValue(TEXT("Loop"), 0.f);
	MID->SetScalarParameterValue(TEXT("StartTime"), GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f);
}

FLinearColor UFCSpriteComponent::DepthInk(float RelY)
{
	const float T = FMath::Clamp(-RelY / 300.f, 0.f, 1.f);  // 0 at/in front of reference, 1 = 300 cm back
	// Boss reads as a slightly red-tinted white figure on the dark/gray set; further back = dimmer and more muted.
	return FMath::Lerp(FLinearColor(1.0f, 0.86f, 0.84f, 1.f), FLinearColor(0.70f, 0.57f, 0.55f, 1.f), T);
}

void UFCSpriteComponent::EnableFill(const FLinearColor& Ink) { MakePlate(1, 1.f, Ink); }
void UFCSpriteComponent::EnableRim(float Scale, const FLinearColor& Ink) { MakePlate(2, Scale, Ink); }

void UFCSpriteComponent::MakePlate(int32 Mode, float Scale, const FLinearColor& Ink)
{
	if (bIsPlate || Plate || !GetOwner() || !GetAttachParent()) return;
	PlateMode = Mode; PlateScale = Scale; PlateInk = Ink;
	Plate = NewObject<UFCSpriteComponent>(GetOwner(), NAME_None, RF_Transient);
	Plate->bIsPlate = true;
	Plate->bPivotBottom = bPivotBottom;
	Plate->CmPerTexel = CmPerTexel;
	Plate->SetCustomDepthStencilValue(1);
	Plate->SetTranslucentSortPriority(TranslucencySortPriority - 5);
	Plate->SetInkColor(Ink);
	Plate->AttachToComponent(GetAttachParent(), FAttachmentTransformRules::KeepRelativeTransform);
	Plate->RegisterComponent();
	Plate->SetFlip(bFlipState);
	Plate->SetTiltDeg(TiltState);
	if (bHasContent) Plate->SetContentRect(ContentRect.Min.X, ContentRect.Min.Y, ContentRect.Max.X, ContentRect.Max.Y);
	if (CurTex) SyncPlateSprite(CurTex, CurFrames, CurFPS, false);
	Plate->SetAnchor(Anchor);
	Plate->SetScaleMul(ScaleMul * (PlateMode == 2 ? PlateScale : 1.f));
	RefreshPlateVis();
}

void UFCSpriteComponent::SyncPlateSprite(UTexture2D* Tex, int32 Frames, float FPS, bool bOnce)
{
	if (!Plate || !Tex) return;
	UTexture2D* T = Tex;
	if (PlateMode == 1)
	{
		if (Tex != PlateSrc)
		{
			PlateSrc = Tex;
			const FString N = Tex->GetName() + TEXT("_Fill");
			PlateTex = LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/AniDoodle/Sprites/%s.%s"), *N, *N));
		}
		T = PlateTex;
	}
	bPlateNoTex = (T == nullptr);
	RefreshPlateVis();
	if (!T) return;
	if (bOnce) Plate->PlayOnce(T, Frames, FPS); else Plate->SetSprite(T, Frames, FPS);
}

void UFCSpriteComponent::RefreshPlateVis()
{
	if (Plate) Plate->SetVisibility(IsVisible() && !bPlateNoTex, false);
}

void UFCSpriteComponent::OnVisibilityChanged()
{
	Super::OnVisibilityChanged();
	RefreshPlateVis();
}

void UFCSpriteComponent::SetPlateHighlight(bool bOn, const FLinearColor& Col)
{
	if (!Plate || bPlateHighlight == bOn) return;
	bPlateHighlight = bOn;
	Plate->SetInkColor(bOn ? Col : PlateInk);
}
