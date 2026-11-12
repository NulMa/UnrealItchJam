#pragma once
#include "CoreMinimal.h"
#include "FCUIStyle.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Layout/Geometry.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/SlateBrush.h"

namespace FCUI
{
	inline float EaseOut(float t) { t = FMath::Clamp(t, 0.f, 1.f); return 1.f - FMath::Cube(1.f - t); }
	inline float EaseIn(float t) { t = FMath::Clamp(t, 0.f, 1.f); return t * t; }

	/** Thin wrapper over FSlateDrawElement; every call gets its own layer so draw order == call order. */
	struct FPainter
	{
		const FGeometry& G;
		FSlateWindowElementList& Out;
		int32 Layer;

		void Box(float x, float y, float w, float h, const FLinearColor& C)
		{
			if (C.A <= 0.f || w <= 0.f || h <= 0.f) return;
			static const FSlateColorBrush White(FLinearColor::White);
			FSlateDrawElement::MakeBox(Out, ++Layer, G.ToPaintGeometry(FVector2f(w, h), FSlateLayoutTransform(FVector2f(x, y))), &White, ESlateDrawEffect::None, C);
		}
		/** Box rotated about its own centre (angle in radians, clockwise on screen). */
		void RotBox(float cx, float cy, float w, float h, float Rad, const FLinearColor& C)
		{
			if (C.A <= 0.f) return;
			static const FSlateColorBrush White(FLinearColor::White);
			FSlateDrawElement::MakeRotatedBox(Out, ++Layer, G.ToPaintGeometry(FVector2f(w, h), FSlateLayoutTransform(FVector2f(cx - w * 0.5f, cy - h * 0.5f))), &White, ESlateDrawEffect::None, Rad, FVector2f(w * 0.5f, h * 0.5f), FSlateDrawElement::RelativeToElement, C);
		}
		void Dot(float cx, float cy, float d, const FLinearColor& C)
		{
			if (C.A <= 0.f) return;
			static const FSlateRoundedBoxBrush Round(FLinearColor::White, 64.f);
			FSlateDrawElement::MakeBox(Out, ++Layer, G.ToPaintGeometry(FVector2f(d, d), FSlateLayoutTransform(FVector2f(cx - d * 0.5f, cy - d * 0.5f))), &Round, ESlateDrawEffect::None, C);
		}
		void Frame(float x, float y, float w, float h, float th, const FLinearColor& C)
		{
			Box(x, y, w, th, C); Box(x, y + h - th, w, th, C); Box(x, y, th, h, C); Box(x + w - th, y, th, h, C);
		}
		void Line(const FVector2f& A, const FVector2f& B, const FLinearColor& C, float Th)
		{
			if (C.A <= 0.f) return;
			TArray<FVector2f> Pts; Pts.Add(A); Pts.Add(B);
			FSlateDrawElement::MakeLines(Out, ++Layer, G.ToPaintGeometry(), Pts, ESlateDrawEffect::None, C, true, Th);
		}
		void Polyline(const TArray<FVector2f>& Pts, const FLinearColor& C, float Th)
		{
			if (C.A <= 0.f || Pts.Num() < 2) return;
			FSlateDrawElement::MakeLines(Out, ++Layer, G.ToPaintGeometry(), Pts, ESlateDrawEffect::None, C, true, Th);
		}
		/** Solid triangle drawn as a stack of 1-px rows. Up: apex on top. Size = base width. */
		void Tri(float cx, float top, float size, bool bUp, const FLinearColor& C)
		{
			const int32 Rows = FMath::Max(2, FMath::RoundToInt(size * 0.5f));
			for (int32 r = 0; r < Rows; ++r)
			{
				const float w = size * (float)(bUp ? r + 1 : Rows - r) / Rows;
				Box(cx - w * 0.5f, top + r, w, 1.f, C);
			}
		}
		static FVector2f Measure(const FString& S, const FSlateFontInfo& F)
		{
			if (!FSlateApplication::IsInitialized()) return FVector2f(S.Len() * F.Size * 0.5f, (float)F.Size);
			const TSharedRef<FSlateFontMeasure> M = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
			return FVector2f(M->Measure(S, F));
		}
		/** Anchor (0..1) selects which point of the text box sits at Pos. Angle in degrees, Scale about the box centre. */
		void Text(const FString& S, const FSlateFontInfo& F, FVector2f Pos, const FLinearColor& C, FVector2f Anchor = FVector2f(0.5f, 0.f), float AngleDeg = 0.f, float Scale = 1.f)
		{
			if (C.A <= 0.f || S.IsEmpty()) return;
			const FVector2f Sz = Measure(S, F);
			const FVector2f TL = Pos - Sz * Anchor;
			if (FMath::IsNearlyZero(AngleDeg) && FMath::IsNearlyEqual(Scale, 1.f))
			{
				FSlateDrawElement::MakeText(Out, ++Layer, G.ToPaintGeometry(Sz, FSlateLayoutTransform(TL)), S, F, ESlateDrawEffect::None, C);
				return;
			}
			const FSlateRenderTransform RT(Concatenate(FScale2D(Scale), FQuat2D(FMath::DegreesToRadians(AngleDeg))));
			const FGeometry Child = G.MakeChild(Sz, FSlateLayoutTransform(TL), RT, FVector2f(0.5f, 0.5f));
			FSlateDrawElement::MakeText(Out, ++Layer, Child.ToPaintGeometry(), S, F, ESlateDrawEffect::None, C);
		}
	};
}
