#pragma once
#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"

/** UI style: palette + typography (see docs/ui-ux.md). */
namespace FCUI
{
	inline const FLinearColor ColBg = FLinearColor::FromSRGBColor(FColor(0x14, 0x14, 0x18));
	inline const FLinearColor ColLine = FLinearColor::FromSRGBColor(FColor(0xED, 0xED, 0xED));
	inline const FLinearColor ColGrayLt = FLinearColor::FromSRGBColor(FColor(0x8A, 0x8A, 0x90));
	inline const FLinearColor ColGrayDk = FLinearColor::FromSRGBColor(FColor(0x3A, 0x3A, 0x40));
	inline const FLinearColor ColAccent = FLinearColor::FromSRGBColor(FColor(0xFF, 0x5A, 0x1F));
	inline const FLinearColor ColCyan = FLinearColor::FromSRGBColor(FColor(0x36, 0xE0, 0xE0));

	enum class EFont : uint8 { Title, Body, Pixel };

	/** Font from the UFontFace assets, wrapped in a code-built composite font. Falls back to the engine default if missing. */
	FSlateFontInfo Font(EFont Which, int32 Size, int32 OutlinePx = 0);

	inline FLinearColor WithA(const FLinearColor& C, float A) { return FLinearColor(C.R, C.G, C.B, C.A * A); }
}
