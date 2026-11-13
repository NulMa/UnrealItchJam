#include "FCUIStyle.h"
#include "Engine/FontFace.h"
#include "Fonts/CompositeFont.h"
#include "Styling/CoreStyle.h"

namespace
{
	struct FFaceEntry
	{
		TSharedPtr<FCompositeFont> Composite;
		bool bTried = false;
	};
	FFaceEntry GFaces[3];

	const TCHAR* FacePath(FCUI::EFont F)
	{
		switch (F)
		{
		case FCUI::EFont::Title: return TEXT("/Game/FinalCut/UI/Fonts/LondrinaSolid-Regular.LondrinaSolid-Regular");
		case FCUI::EFont::Body: return TEXT("/Game/FinalCut/UI/Fonts/CourierPrime-Bold.CourierPrime-Bold");
		default: return TEXT("/Game/FinalCut/UI/Fonts/PixelifySans-Regular.PixelifySans-Regular");
		}
	}
}

FSlateFontInfo FCUI::Font(EFont Which, int32 Size, int32 OutlinePx)
{
	// [H9] Courier Prime (monospace) advances ~1.25x wider than the old hand font every layout was sized for.
	if (Which == EFont::Body) Size = FMath::Max(8, FMath::RoundToInt(Size * 0.82f));
	FFaceEntry& E = GFaces[(int32)Which];
	if (!E.bTried)
	{
		E.bTried = true;
		if (UFontFace* Face = LoadObject<UFontFace>(nullptr, FacePath(Which)))
		{
			Face->AddToRoot();
			E.Composite = MakeShared<FCompositeFont>();
			E.Composite->DefaultTypeface.Fonts.Emplace(FTypefaceEntry(FName("Regular")));
			E.Composite->DefaultTypeface.Fonts.Last().Font = FFontData(Face);
		}
		else UE_LOG(LogTemp, Warning, TEXT("FCUI: missing font face %s"), FacePath(Which));
	}
	FFontOutlineSettings Outline;
	if (OutlinePx > 0) { Outline.OutlineSize = OutlinePx; Outline.OutlineColor = FLinearColor(0.10f, 0.086f, 0.07f, 0.85f); }
	if (E.Composite.IsValid()) return FSlateFontInfo(E.Composite, (float)Size, FName("Regular"), Outline);
	FSlateFontInfo Fallback = FCoreStyle::GetDefaultFontStyle("Regular", Size);
	Fallback.OutlineSettings = Outline;
	return Fallback;
}
