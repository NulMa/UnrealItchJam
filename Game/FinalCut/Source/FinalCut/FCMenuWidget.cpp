#include "FCMenuWidget.h"
#include "FCUIStyle.h"
#include "FCUIPaint.h"
#include "FCPencilCharacter.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"

using namespace FCUI;
using FCUI::FPainter;

namespace
{
const TCHAR* ControlKeys[] = { TEXT("A / D"), TEXT("Space"), TEXT("Shift"), TEXT("LMB"), TEXT("RMB"), TEXT("Tab"), TEXT("Esc"), TEXT("H") };
const TCHAR* ControlActs[] = { TEXT("move"), TEXT("jump"), TEXT("dash"), TEXT("swing / charge"), TEXT("parry"), TEXT("editing room"), TEXT("pause"), TEXT("hitboxes") };

void PaperCardM(FPainter& P, float x, float y, float w, float h)
{
	P.Box(x + 7, y + 8, w, h, WithA(ColLine, 0.3f));
	P.Box(x, y, w, h, WithA(ColBg, 0.98f));
	P.Frame(x, y, w, h, 4.f, ColLine);
	P.Frame(x + 9, y + 9, w - 18, h - 18, 1.f, ColGrayLt);
}

// Card rect (x, y, w, h) for the menu.
FVector4f CardRect(const FVector2f& Sz, bool bTitle, float S)
{
	const float W = (bTitle ? 760.f : 560.f) * S, H = (bTitle ? 600.f : 520.f) * S;
	return FVector4f((Sz.X - W) * 0.5f, (Sz.Y - H) * 0.5f, W, H);
}

FBox2f ItemRect(const FVector2f& Sz, bool bTitle, float S, int32 I)
{
	const FVector4f C = CardRect(Sz, bTitle, S);
	const float W = 380.f * S, H = 54.f * S, Y0 = C.Y + (bTitle ? 300.f : 150.f) * S;
	const float X = C.X + (C.Z - W) * 0.5f, Y = Y0 + I * (H + 12.f * S);
	return FBox2f(FVector2f(X, Y), FVector2f(X + W, Y + H));
}
}

bool UFCMenuWidget::Initialize()
{
	const bool bRes = Super::Initialize();
	if (!WidgetTree) WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"), RF_Transient);
	if (!WidgetTree->RootWidget) WidgetTree->RootWidget = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
	SetVisibility(ESlateVisibility::HitTestInvisible);
	return bRes;
}

TArray<FString> UFCMenuWidget::ItemsFor(bool bTitle)
{
	if (bTitle) return { TEXT("Start"), TEXT("Controls"), TEXT("Quit") };
	return { TEXT("Resume"), TEXT("Controls"), TEXT("Restart take"), TEXT("Quit to title") };
}

void UFCMenuWidget::ShowCornerControls(float Secs) { CornerStart = FPlatformTime::Seconds(); CornerLen = Secs; }

int32 UFCMenuWidget::HitItem(const FGeometry& G, const FVector2D& ScreenPos) const
{
	const AFCPencilCharacter* Pl = Pawn.Get();
	if (!Pl) return -1;
	const EFCMenu M = Pl->GetMenu();
	if (M != EFCMenu::Title && M != EFCMenu::Pause) return -1;
	const bool bTitle = M == EFCMenu::Title;
	const FVector2f Sz = G.GetLocalSize(), L = FVector2f(G.AbsoluteToLocal(ScreenPos));
	const float S = FMath::Clamp(Sz.Y / 1080.f, 0.5f, 2.f);
	const int32 N = ItemsFor(bTitle).Num();
	for (int32 i = 0; i < N; ++i)
	{
		const FBox2f R = ItemRect(Sz, bTitle, S, i);
		if (L.X >= R.Min.X && L.X <= R.Max.X && L.Y >= R.Min.Y && L.Y <= R.Max.Y) return i;
	}
	return -1;
}

FReply UFCMenuWidget::NativeOnMouseMove(const FGeometry& G, const FPointerEvent& E)
{
	if (AFCPencilCharacter* Pl = Pawn.Get())
	{
		const int32 I = HitItem(G, E.GetScreenSpacePosition());
		if (I >= 0) Pl->MenuHover(I);
	}
	return FReply::Unhandled();
}

FReply UFCMenuWidget::NativeOnMouseButtonDown(const FGeometry& G, const FPointerEvent& E)
{
	AFCPencilCharacter* Pl = Pawn.Get();
	if (!Pl || Pl->GetMenu() == EFCMenu::None) return FReply::Unhandled();
	if (E.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		const EFCMenu M = Pl->GetMenu();
		if (M == EFCMenu::TitleControls || M == EFCMenu::PauseControls) { Pl->MenuBack(); return FReply::Handled(); }
		const int32 I = HitItem(G, E.GetScreenSpacePosition());
		if (I >= 0) Pl->MenuActivate(I);
	}
	return FReply::Handled();
}

int32 UFCMenuWidget::NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& Out, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const int32 Max = FMath::Max(Super::NativePaint(Args, AllottedGeometry, MyCullingRect, Out, LayerId, InWidgetStyle, bParentEnabled), LayerId) + 1;
	FPainter P{ AllottedGeometry, Out, Max };
	const FVector2f Sz = AllottedGeometry.GetLocalSize();
	const double Now = FPlatformTime::Seconds();
	const AFCPencilCharacter* Pl = Pawn.Get();
	if (!Pl || Sz.X < 10.f) return Max + 100000;
	const float S = FMath::Clamp(Sz.Y / 1080.f, 0.5f, 2.f);
	const EFCMenu M = Pl->GetMenu();
	const bool bTitle = M == EFCMenu::Title || M == EFCMenu::TitleControls;
	const bool bControls = M == EFCMenu::TitleControls || M == EFCMenu::PauseControls;

	// Compact corner hint (rehearsal start).
	if (M == EFCMenu::None)
	{
		const float Age = (float)(Now - CornerStart);
		if (Age >= 0.f && Age < CornerLen)
		{
			const float A = FMath::Min(1.f, Age / 0.3f) * FMath::Min(1.f, (CornerLen - Age) / 0.5f);
			const float W = 440.f * S, RowH = 25.f * S, H = 52.f * S + RowH * 4, X = 24.f * S, Y = Sz.Y - H - 24.f * S;
			P.Box(X + 4, Y + 5, W, H, WithA(ColLine, 0.25f * A));
			P.Box(X, Y, W, H, WithA(ColBg, 0.95f * A));
			P.Frame(X, Y, W, H, 3.f, WithA(ColLine, A));
			P.Text(TEXT("CONTROLS"), Font(EFont::Pixel, FMath::RoundToInt(13 * S), 0), FVector2f(X + 16.f * S, Y + 10.f * S), WithA(ColGrayLt, A), FVector2f(0.f, 0.f));
			for (int32 i = 0; i < 8; ++i)
			{
				const int32 Col = i / 4, Row = i % 4;
				const float cx = X + 16.f * S + Col * (W * 0.5f - 6.f * S), cy = Y + 34.f * S + Row * RowH;
				P.Text(ControlKeys[i], Font(EFont::Body, FMath::RoundToInt(19 * S), 0), FVector2f(cx, cy), WithA(ColAccent, A), FVector2f(0.f, 0.f));
				P.Text(ControlActs[i], Font(EFont::Body, FMath::RoundToInt(17 * S), 0), FVector2f(cx + 62.f * S, cy + 1.f), WithA(ColLine, A), FVector2f(0.f, 0.f));
			}
		}
		return Max + 100000;
	}

	// Darkened stage.
	if (bTitle)
	{
		// Dark everywhere except a single spotlight cone from the top centre.
		const float Row = 6.f, ApexHalf = 40.f * S, BotHalf = Sz.X * 0.30f;
		const FLinearColor Dark(0.03f, 0.025f, 0.02f, 0.88f);
		for (float y = 0.f; y < Sz.Y; y += Row)
		{
			const float t = y / Sz.Y, Half = FMath::Lerp(ApexHalf, BotHalf, t);
			const float Cx = Sz.X * 0.5f;
			P.Box(0, y, Cx - Half - 14.f, Row, Dark);
			P.Box(Cx + Half + 14.f, y, Sz.X - (Cx + Half + 14.f), Row, Dark);
			P.Box(Cx - Half - 14.f, y, 14.f, Row, WithA(Dark, 0.5f));   // soft edge
			P.Box(Cx + Half, y, 14.f, Row, WithA(Dark, 0.5f));
			P.Box(Cx - Half, y, Half * 2.f, Row, FLinearColor(1.f, 0.93f, 0.7f, 0.07f * (1.f - t * 0.5f)));  // warm light
		}
	}
	else P.Box(0, 0, Sz.X, Sz.Y, FLinearColor(0.03f, 0.025f, 0.02f, 0.62f));

	if (bControls)
	{
		const float W = 640.f * S, H = 560.f * S, X = (Sz.X - W) * 0.5f, Y = (Sz.Y - H) * 0.5f;
		PaperCardM(P, X, Y, W, H);
		P.Text(TEXT("CONTROLS"), Font(EFont::Title, FMath::RoundToInt(72 * S), 0), FVector2f(Sz.X * 0.5f, Y + 28.f * S), ColLine, FVector2f(0.5f, 0.f));
		for (int32 i = 0; i < 8; ++i)
		{
			const float cy = Y + 140.f * S + i * 46.f * S;
			P.Text(ControlKeys[i], Font(EFont::Body, FMath::RoundToInt(32 * S), 0), FVector2f(X + 70.f * S, cy), ColAccent, FVector2f(0.f, 0.f));
			P.Text(ControlActs[i], Font(EFont::Body, FMath::RoundToInt(30 * S), 0), FVector2f(X + 230.f * S, cy), ColLine, FVector2f(0.f, 0.f));
		}
		P.Text(TEXT("Esc / click: back"), Font(EFont::Pixel, FMath::RoundToInt(14 * S), 0), FVector2f(Sz.X * 0.5f, Y + H - 40.f * S), ColGrayLt, FVector2f(0.5f, 0.f));
		return Max + 100000;
	}

	const FVector4f C = CardRect(Sz, bTitle, S);
	PaperCardM(P, C.X, C.Y, C.Z, C.W);
	if (bTitle)
	{
		P.Text(GameTitle, Font(EFont::Title, FMath::RoundToInt(104 * S), 0), FVector2f(Sz.X * 0.5f, C.Y + 60.f * S), ColLine, FVector2f(0.5f, 0.f), -2.f);
		P.Box(C.X + 120.f * S, C.Y + 200.f * S, C.Z - 240.f * S, 3.f, ColLine);
		P.Text(GameSubtitle, Font(EFont::Body, FMath::RoundToInt(36 * S), 0), FVector2f(Sz.X * 0.5f, C.Y + 222.f * S), ColGrayLt, FVector2f(0.5f, 0.f));
	}
	else P.Text(TEXT("PAUSED"), Font(EFont::Title, FMath::RoundToInt(84 * S), 0), FVector2f(Sz.X * 0.5f, C.Y + 36.f * S), ColLine, FVector2f(0.5f, 0.f), -2.f);

	const TArray<FString> Items = ItemsFor(bTitle);
	for (int32 i = 0; i < Items.Num(); ++i)
	{
		const FBox2f R = ItemRect(Sz, bTitle, S, i);
		const bool bSel = i == Pl->GetMenuSel();
		const float W = R.Max.X - R.Min.X, H = R.Max.Y - R.Min.Y;
		if (bSel)
		{
			P.Box(R.Min.X, R.Min.Y, W, H, ColLine);
			P.Text(Items[i], Font(EFont::Body, FMath::RoundToInt(38 * S), 0), FVector2f(R.Min.X + W * 0.5f, R.Min.Y + 3.f * S), ColBg, FVector2f(0.5f, 0.f));
			P.Tri(R.Min.X - 18.f * S, R.Min.Y + H * 0.5f - 8.f * S, 16.f * S, true, ColAccent);
		}
		else
		{
			P.Frame(R.Min.X, R.Min.Y, W, H, 2.f, ColGrayLt);
			P.Text(Items[i], Font(EFont::Body, FMath::RoundToInt(36 * S), 0), FVector2f(R.Min.X + W * 0.5f, R.Min.Y + 4.f * S), ColLine, FVector2f(0.5f, 0.f));
		}
	}
	P.Text(bTitle ? TEXT("Enter / click: select      W / S: move") : TEXT("Esc: resume      Enter / click: select"), Font(EFont::Pixel, FMath::RoundToInt(13 * S), 0), FVector2f(Sz.X * 0.5f, C.Y + C.W - 36.f * S), ColGrayLt, FVector2f(0.5f, 0.f));
	return Max + 100000;
}
