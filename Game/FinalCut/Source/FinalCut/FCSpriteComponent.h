#pragma once
#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "FCSpriteComponent.generated.h"

class UTexture2D;
class UMaterialInstanceDynamic;

/** Flipbook sprite quad in the XZ play plane (faces -Y camera). Fixed 5 cm per texel. */
UCLASS(ClassGroup = (FC))
class UFCSpriteComponent : public UStaticMeshComponent
{
	GENERATED_BODY()
public:
	UFCSpriteComponent();
	virtual void OnRegister() override;

	void SetSprite(UTexture2D* Tex, int32 Frames, float FPS);
	void SetFlip(bool bFlip);
	void SetFlash(float Flash);
	void SetTint(const FLinearColor& Tint);
	void SetInkColor(const FLinearColor& Ink);
	/** Play a clip once from now and hold the last frame (SetSprite restores looping). */
	void PlayOnce(UTexture2D* Tex, int32 Frames, float FPS);
	/** Ink value by depth: RelY >= 0 (near camera) dark ink, 300 cm further back (RelY = -300) light graphite. */
	static FLinearColor DepthInk(float RelY);
	/** Relative location of the pivot (bottom-center if bPivotBottom, else center). */
	void SetAnchor(const FVector& RelLoc);
	FVector2D GetSizeCm() const { return SizeCm; }
	/** Extra scale multiplier (e.g. hit punch) on top of the fixed pixel size. */
	void SetScaleMul(const FVector2D& Mul);
	/** Tilt in the XZ plane (positive = top toward +X). */
	void SetTiltDeg(float Deg);
	/** Optional opaque-art rect (texels in one frame, origin top-left): the rect centre, not the frame centre, sits on the anchor. */
	void SetContentRect(int32 X0, int32 Y0, int32 X1, int32 Y1);

	UPROPERTY(EditAnywhere, Category = "Sprite") bool bPivotBottom = false;
	UPROPERTY(EditAnywhere, Category = "Sprite") float CmPerTexel = 5.f;

private:
	void EnsureMID();
	void ApplyLocation();
	void ApplyScale();

	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MID;
	UPROPERTY() TObjectPtr<UTexture2D> CurTex;
	int32 CurFrames = 0;
	float CurFPS = 0.f;
	bool bFlipState = false;
	float FlashState = 0.f;
	FLinearColor InkState = FLinearColor(0.97f, 0.96f, 0.94f, 1.f);  // default: white figure (player); boss/cats override
	FVector2D SizeCm = FVector2D::ZeroVector;
	FVector2D ScaleMul = FVector2D(1.0, 1.0);
	FVector Anchor = FVector::ZeroVector;
	bool bHasContent = false;
	FIntRect ContentRect;
	FVector2D FrameTexels = FVector2D::ZeroVector;
};
