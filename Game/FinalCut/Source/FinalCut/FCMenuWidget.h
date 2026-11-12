#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "FCMenuWidget.generated.h"

class AFCPencilCharacter;

/** Project name shown on the title card (placeholder: change here only). */
namespace FCUI
{
	inline const TCHAR* GameTitle = TEXT("DIRECTOR'S CUT");
	inline const TCHAR* GameSubtitle = TEXT("a scrapped picture, re-shot");
}

/** Title screen, pause menu, controls card and the compact rehearsal controls hint. Painted with Slate draw elements. */
UCLASS()
class UFCMenuWidget : public UUserWidget
{
	GENERATED_BODY()
public:
	virtual bool Initialize() override;
	virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
	virtual FReply NativeOnMouseMove(const FGeometry& G, const FPointerEvent& E) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& G, const FPointerEvent& E) override;

	void SetPawn(AFCPencilCharacter* P) { Pawn = P; }
	/** Compact controls card in the corner for Secs real seconds. */
	void ShowCornerControls(float Secs);
	static TArray<FString> ItemsFor(bool bTitle);

private:
	int32 HitItem(const FGeometry& G, const FVector2D& ScreenPos) const;
	TWeakObjectPtr<AFCPencilCharacter> Pawn;
	double CornerStart = -1000.0;
	float CornerLen = 6.f;
};
