#include "FCWeaponEditorWidget.h"
#include "FCPencilCharacter.h"
#include "FCSwingComponent.h"
#include "FCUIStyle.h"
#include "FCUIPaint.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Border.h"
#include "Components/BorderSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/SizeBox.h"
#include "Kismet/GameplayStatics.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateBrush.h"
#include "Widgets/SLeafWidget.h"
#include "InputCoreTypes.h"
#include "FCProgression.h"          // [H3]
#include "Components/WrapBox.h"     // [H3]
#include "Components/WrapBoxSlot.h" // [H3]
#include "Components/ScrollBox.h"

using namespace FCUI;

// [H3]
void UFCEditorBtnRelay::Click() { if (UFCWeaponEditorWidget* E = Editor.Get()) E->OnRelay(Id); }

FLinearColor UFCWeaponEditorWidget::EditorColor(int32 V)
{
	return V == 5 ? FLinearColor(0.95f, 0.45f, 0.12f) : AFCDotWeapon::CellColorOf(WeaponValOf(V));
}

namespace
{
	const TCHAR* SlotName = TEXT("WeaponPresets");

	/** Heatmap ramp inside the palette: weak = muted gray-blue, strong = accent. */
	FLinearColor HeatColor(float t)
	{
		static const FLinearColor Weak = FLinearColor::FromSRGBColor(FColor(0x6A, 0x72, 0x82));
		return FMath::Lerp(Weak, ColAccent, FMath::Clamp(t, 0.f, 1.f));
	}
	FLinearColor Srgb(uint8 R, uint8 G, uint8 B) { return FLinearColor::FromSRGBColor(FColor(R, G, B)); }
}

// ---------------------------------------------------------------- Slate grid (graph paper)
class SFCWeaponGrid : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SFCWeaponGrid) {}
		SLATE_ARGUMENT(TWeakObjectPtr<UFCWeaponEditorWidget>, Editor)
	SLATE_END_ARGS()

	void Construct(const FArguments& A) { Editor = A._Editor; }

	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(UFCWeaponEditorWidget::N * UFCWeaponEditorWidget::CellPx, UFCWeaponEditorWidget::N * UFCWeaponEditorWidget::CellPx + UFCWeaponEditorWidget::LegendPx); }
	virtual bool SupportsKeyboardFocus() const override { return false; }

	virtual FReply OnMouseButtonDown(const FGeometry& G, const FPointerEvent& E) override
	{
		UFCWeaponEditorWidget* W = Editor.Get();
		if (!W) return FReply::Unhandled();
		if (E.GetEffectingButton() != EKeys::LeftMouseButton && E.GetEffectingButton() != EKeys::RightMouseButton) return FReply::Unhandled();
		bErase = E.GetEffectingButton() == EKeys::RightMouseButton;
		W->BeginStroke();
		Paint(G, E);
		return FReply::Handled().CaptureMouse(AsShared());
	}
	virtual FReply OnMouseMove(const FGeometry& G, const FPointerEvent& E) override
	{
		if (!HasMouseCapture()) return FReply::Unhandled();
		Paint(G, E);
		return FReply::Handled();
	}
	virtual FReply OnMouseButtonUp(const FGeometry& G, const FPointerEvent& E) override
	{
		if (!HasMouseCapture()) return FReply::Unhandled();
		if (UFCWeaponEditorWidget* W = Editor.Get()) W->EndStroke();
		return FReply::Handled().ReleaseMouseCapture();
	}

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& G, const FSlateRect& Clip, FSlateWindowElementList& Out, int32 LayerId, const FWidgetStyle& Style, bool bParentEnabled) const override
	{
		UFCWeaponEditorWidget* E = Editor.Get();
		if (!E) return LayerId;
		FPainter P{ G, Out, LayerId };
		const int32 N = UFCWeaponEditorWidget::N;
		const float C = UFCWeaponEditorWidget::CellPx;
		const float Full = N * C;

		// graph paper: dark sheet, light-gray rules, heavier every 4th line
		P.Box(0, 0, Full, Full, Srgb(0xE6, 0xD6, 0xB0));
		for (int32 i = 0; i <= N; ++i)
		{
			const FLinearColor Col = WithA(ColGrayLt, (i % 4 == 0) ? 0.55f : 0.22f);
			P.Box(i * C - 0.5f, 0, 1.f, Full, Col);
			P.Box(0, i * C - 0.5f, Full, 1.f, Col);
		}
		P.Frame(-1, -1, Full + 2, Full + 2, 1.f, ColGrayLt);

		for (int32 y = 0; y < N; ++y)
			for (int32 x = 0; x < N; ++x)
			{
				const uint8 V = E->GetCell(x, y);
				if (!V) continue;
				FLinearColor Col = UFCWeaponEditorWidget::EditorColor(V);  // [H3] parts keep their colour
				if (E->ShowHeat() && V != 5 && V < 6) Col = FMath::Lerp(Col, HeatColor(E->GetHeatT(x, y)), V == 3 ? 0.9f : 0.85f);
				P.Box(x * C + 1, y * C + 1, C - 2, C - 2, ColLine);  // ink border on every dot
				const float In = 3.f;
				P.Box(x * C + In, y * C + In, C - 2 * In, C - 2 * In, Col);
			}
		// Handle marker
		const FIntPoint H = E->GetHandle();
		if (H.X >= 0) P.Box(H.Y * C + 6, H.X * C + 6, C - 12, C - 12, ColAccent);
		// Disconnected: accent X
		for (int32 y = 0; y < N; ++y)
			for (int32 x = 0; x < N; ++x)
				if (E->IsDisconnected(x, y))
				{
					P.Line(FVector2f(x * C + 3, y * C + 3), FVector2f((x + 1) * C - 3, (y + 1) * C - 3), ColAccent, 2.f);
					P.Line(FVector2f((x + 1) * C - 3, y * C + 3), FVector2f(x * C + 3, (y + 1) * C - 3), ColAccent, 2.f);
				}
		// Centre of mass: cyan circle
		FVector2D COM;
		if (E->GetCOMCell(COM))
		{
			TArray<FVector2f> Ring;
			const FVector2f Ctr((float)COM.X * C, (float)COM.Y * C);
			for (int32 i = 0; i <= 24; ++i)
			{
				const float A = i * (UE_TWO_PI / 24.f);
				Ring.Add(Ctr + FVector2f(FMath::Cos(A), FMath::Sin(A)) * 7.f);
			}
			P.Polyline(Ring, ColCyan, 2.f);
			P.Line(Ctr + FVector2f(-3, 0), Ctr + FVector2f(3, 0), ColCyan, 1.5f);
			P.Line(Ctr + FVector2f(0, -3), Ctr + FVector2f(0, 3), ColCyan, 1.5f);
		}

		// Heat legend under the grid
		const float LY = Full + 6.f;
		const FSlateFontInfo F = Font(EFont::Body, 16);
		if (E->ShowHeat())
		{
			P.Text(TEXT("weak"), F, FVector2f(0, LY), ColGrayLt, FVector2f(0, 0));
			const float GX = 44.f; const int32 Steps = 16;
			for (int32 i = 0; i < Steps; ++i) P.Box(GX + i * 7.f, LY + 4.f, 7.f, 12.f, HeatColor((float)i / (Steps - 1)));
			P.Text(TEXT("strong"), F, FVector2f(GX + Steps * 7.f + 8.f, LY), ColGrayLt, FVector2f(0, 0));
			P.Text(TEXT("(nominal front swing damage)"), Font(EFont::Body, 14), FVector2f(Full, LY + 1.f), WithA(ColGrayLt, 0.7f), FVector2f(1, 0));
		}
		else P.Text(TEXT("damage heatmap off"), F, FVector2f(0, LY), WithA(ColGrayLt, 0.7f), FVector2f(0, 0));
		return P.Layer + 1;
	}

private:
	void Paint(const FGeometry& G, const FPointerEvent& E)
	{
		UFCWeaponEditorWidget* W = Editor.Get();
		if (!W) return;
		const FVector2D L = G.AbsoluteToLocal(E.GetScreenSpacePosition());
		const int32 X = FMath::FloorToInt(L.X / UFCWeaponEditorWidget::CellPx), Y = FMath::FloorToInt(L.Y / UFCWeaponEditorWidget::CellPx);
		if (X >= 0 && Y >= 0 && X < UFCWeaponEditorWidget::N && Y < UFCWeaponEditorWidget::N) W->StrokeAt(X, Y, bErase);
	}
	TWeakObjectPtr<UFCWeaponEditorWidget> Editor;
	bool bErase = false;
};

TSharedRef<SWidget> UFCWeaponGridWidget::RebuildWidget()
{
	return SNew(SFCWeaponGrid).Editor(Editor);
}

void UFCWeaponGridWidget::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
}

// ---------------------------------------------------------------- Slate stat bars
class SFCStatBars : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SFCStatBars) {}
		SLATE_ARGUMENT(TWeakObjectPtr<UFCWeaponEditorWidget>, Editor)
	SLATE_END_ARGS()

	void Construct(const FArguments& A) { Editor = A._Editor; }
	static constexpr float Width = 390.f, RowH = 38.f;
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(Width, RowH * 4 + 4); }

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& G, const FSlateRect& Clip, FSlateWindowElementList& Out, int32 LayerId, const FWidgetStyle& Style, bool bParentEnabled) const override
	{
		UFCWeaponEditorWidget* E = Editor.Get();
		if (!E) return LayerId;
		FPainter P{ G, Out, LayerId };
		static const TCHAR* Labels[4] = { TEXT("SPEED"), TEXT("POWER"), TEXT("REACH"), TEXT("WEIGHT") };
		const bool bStats = E->HasStats();
		const float BarX = 92.f, BarW = 190.f, BarH = 14.f;
		for (int32 i = 0; i < 4; ++i)
		{
			const float y = i * RowH;
			P.Text(Labels[i], Font(EFont::Body, 22), FVector2f(0, y + 3), ColLine, FVector2f(0, 0));
			P.Box(BarX, y + 11, BarW, BarH, ColGrayDk);
			if (!bStats && i != 3) continue;
			const float V = FMath::Clamp(E->GetStatV(i), 0.f, 1.f);
			const bool bOver = i == 3 && E->IsOverWeight();
			P.Box(BarX, y + 11, BarW * V, BarH, bOver ? ColAccent : ColLine);
			if (E->HasDelta())
			{
				const float Base = FMath::Clamp(V - E->GetStatD(i), 0.f, 1.f);
				P.Box(BarX + BarW * Base - 1.f, y + 7, 2.f, BarH + 8, ColGrayLt);  // tick: equipped weapon
				const float D10 = E->GetStatD(i) * 10.f;
				if (FMath::Abs(D10) >= 0.05f)
				{
					const bool bUp = D10 > 0.f;
					const bool bGood = (i == 3) ? !bUp : bUp;  // lighter weight is the "good" direction
					const FLinearColor Col = bGood ? ColCyan : ColGrayLt;
					P.Tri(BarX + BarW + 20.f, y + 13, 12.f, bUp, Col);
					P.Text(FString::Printf(TEXT("%.1f"), FMath::Abs(D10)), Font(EFont::Pixel, 14), FVector2f(BarX + BarW + 32.f, y + 12), Col, FVector2f(0, 0));
				}
			}
		}
		return P.Layer + 1;
	}
private:
	TWeakObjectPtr<UFCWeaponEditorWidget> Editor;
};

TSharedRef<SWidget> UFCStatBarsWidget::RebuildWidget()
{
	TSharedRef<SFCStatBars> W = SNew(SFCStatBars).Editor(Editor);
	TWeakObjectPtr<UFCWeaponEditorWidget> E = Editor;
	W->SetToolTipText(TAttribute<FText>::CreateLambda([E]() { return E.IsValid() ? FText::FromString(E->GetRawStats()) : FText::GetEmpty(); }));
	return W;
}

// ---------------------------------------------------------------- Slate weapon preview
class SFCWeaponPreview : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SFCWeaponPreview) {}
		SLATE_ARGUMENT(TWeakObjectPtr<UFCWeaponEditorWidget>, Editor)
	SLATE_END_ARGS()

	void Construct(const FArguments& A) { Editor = A._Editor; }
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(390.f, 210.f); }

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& G, const FSlateRect& Clip, FSlateWindowElementList& Out, int32 LayerId, const FWidgetStyle& Style, bool bParentEnabled) const override
	{
		UFCWeaponEditorWidget* E = Editor.Get();
		if (!E) return LayerId;
		FPainter P{ G, Out, LayerId };
		const FVector2f Sz = G.GetLocalSize();
		P.Box(0, 0, Sz.X, Sz.Y, Srgb(0xE6, 0xD6, 0xB0));
		P.Frame(0, 0, Sz.X, Sz.Y, 1.f, ColGrayDk);
		P.Text(TEXT("PREVIEW"), Font(EFont::Body, 14), FVector2f(8, 4), ColGrayLt, FVector2f(0, 0));
		if (!E->HasStats() || E->GetPreviewCells().Num() == 0)
		{
			P.Text(TEXT("place a handle to preview the swing"), Font(EFont::Body, 18), Sz * 0.5f, ColGrayLt, FVector2f(0.5f, 0.5f));
			return P.Layer + 1;
		}
		const FFCSwingPlan& Pl = E->GetPlan();
		const float R = FMath::Max(E->GetPreviewReachCm(), 25.f);
		const float HX = 62.f, HY = Sz.Y * 0.72f;
		const float Scale = FMath::Clamp(FMath::Min3((Sz.X - HX - 14.f) / R, (HY - 26.f) / R, (Sz.Y - HY - 8.f) / (R * 0.55f)), 0.25f, 3.f);
		const float CellPxSz = FMath::Max(2.f, E->GetPreviewCellCm() * Scale);

		// sweep arc
		{
			TArray<FVector2f> Arc;
			for (int32 i = 0; i <= 20; ++i)
			{
				const float A = FMath::DegreesToRadians(FMath::Lerp(Pl.AngStart, Pl.AngEnd, i / 20.f));
				Arc.Add(FVector2f(HX + FMath::Cos(A) * R * Scale, HY - FMath::Sin(A) * R * Scale));
			}
			P.Polyline(Arc, WithA(ColGrayLt, 0.45f), 1.5f);
		}

		auto DrawPose = [&](float AngDeg, float Alpha, bool bLive)
		{
			const float Th = FMath::DegreesToRadians(AngDeg), Cs = FMath::Cos(Th), Sn = FMath::Sin(Th);
			for (const FFCPreviewCell& C : E->GetPreviewCells())
			{
				const float X = C.P.X * Cs - C.P.Y * Sn, Z = C.P.X * Sn + C.P.Y * Cs;
				FLinearColor Col = bLive ? UFCWeaponEditorWidget::EditorColor(C.V) : ColGrayLt;  // [H3] parts
				P.RotBox(HX + X * Scale, HY - Z * Scale, CellPxSz + 0.6f, CellPxSz + 0.6f, -Th, WithA(Col, Alpha));
			}
		};
		// ghosted poses along the strike arc: later poses are stronger
		for (int32 k = 0; k < 5; ++k)
		{
			const float u = k / 4.f;
			DrawPose(FMath::Lerp(Pl.AngStart, Pl.AngEnd, u), 0.10f + 0.14f * u, false);
		}
		// live loop (slowed 3x so weight differences are visible)
		const float TS = 3.f, Rest = 80.f;
		const float A = Pl.Antic * TS, S = Pl.Strike * TS, Hd = Pl.Hold * TS, Rc = Pl.Recover * TS, Pause = 0.35f;
		const float Cycle = A + S + Hd + Rc + Pause;
		const float t = (float)FMath::Fmod(FPlatformTime::Seconds(), (double)Cycle);
		float Ang = Rest;
		if (t < A) Ang = FMath::Lerp(Rest, Pl.AngStart, EaseOut(t / FMath::Max(A, 0.001f)));
		else if (t < A + S) Ang = FMath::Lerp(Pl.AngStart, Pl.AngEnd, FMath::Pow((t - A) / FMath::Max(S, 0.001f), 2.2f));
		else if (t < A + S + Hd) Ang = Pl.AngEnd;
		else if (t < A + S + Hd + Rc) { const float u = (t - A - S - Hd) / FMath::Max(Rc, 0.001f); Ang = FMath::Lerp(Pl.AngEnd, Rest, u * u * (3.f - 2.f * u)); }
		DrawPose(Ang, 1.f, true);
		P.Dot(HX, HY, 7.f, ColLine);
		return P.Layer + 1;
	}
private:
	TWeakObjectPtr<UFCWeaponEditorWidget> Editor;
};

TSharedRef<SWidget> UFCWeaponPreviewWidget::RebuildWidget()
{
	TSharedRef<SFCWeaponPreview> W = SNew(SFCWeaponPreview).Editor(Editor);
	W->ForceVolatile(true);  // repaint every frame (animation, also while the game is paused)
	return W;
}

// ---------------------------------------------------------------- Editor widget
bool UFCWeaponEditorWidget::Initialize()
{
	const bool bRes = Super::Initialize();
	if (!WidgetTree) WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"), RF_Transient);
	if (!bBuilt)
	{
		bBuilt = true;
		Cells.Init(0, N * N); Reach.Init(0, N * N); HeatT.Init(0.f, N * N);
		SetIsFocusable(true);
		BuildLayout();
	}
	return bRes;
}

UTextBlock* UFCWeaponEditorWidget::MakeText(const FString& S, int32 Size, const FLinearColor& C, bool bTitle)
{
	UTextBlock* T = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	T->SetText(FText::FromString(S));
	T->SetFont(Font(bTitle ? EFont::Title : EFont::Body, Size));
	T->SetColorAndOpacity(FSlateColor(C));
	return T;
}

void UFCWeaponEditorWidget::StyleBtn(UButton* B, bool bSelected) const
{
	if (!B) return;
	auto Br = [](const FLinearColor& C) { FSlateBrush Bsh; Bsh.DrawAs = ESlateBrushDrawType::Image; Bsh.TintColor = FSlateColor(C); return Bsh; };
	FButtonStyle St;
	St.SetNormal(Br(bSelected ? ColAccent : ColGrayDk));
	St.SetHovered(Br(bSelected ? Srgb(0xFF, 0x7E, 0x4D) : Srgb(0xD0, 0xBC, 0x90)));
	St.SetPressed(Br(bSelected ? Srgb(0xCC, 0x46, 0x18) : Srgb(0xA8, 0x94, 0x6A)));
	St.SetDisabled(Br(Srgb(0xB8, 0xA8, 0x88)));
	St.SetNormalPadding(FMargin(12.f, 4.f, 12.f, 4.f));
	St.SetPressedPadding(FMargin(12.f, 5.f, 12.f, 3.f));
	B->SetStyle(St);
	B->SetBackgroundColor(FLinearColor::White);
}

UButton* UFCWeaponEditorWidget::MakeBtn(const TCHAR* Label, UTextBlock** OutText)
{
	UButton* B = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	StyleBtn(B, false);
	UTextBlock* T = MakeText(Label, 18, ColLine);
	B->SetContent(T);
	if (OutText) *OutText = T;
	return B;
}

void UFCWeaponEditorWidget::BuildLayout()
{
	UWidgetTree* WT = WidgetTree;
	UCanvasPanel* Root = WT->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
	WT->RootWidget = Root;

	FSlateBrush Solid; Solid.DrawAs = ESlateBrushDrawType::Image; Solid.TintColor = FSlateColor(FLinearColor::White);

	UBorder* Dim = WT->ConstructWidget<UBorder>(UBorder::StaticClass());
	Dim->SetBrush(Solid); Dim->SetBrushColor(FLinearColor(0.10f, 0.086f, 0.07f, 0.4f));
	if (UCanvasPanelSlot* S = Root->AddChildToCanvas(Dim)) { S->SetAnchors(FAnchors(0, 0, 1, 1)); S->SetOffsets(FMargin(0)); }

	// panel = 2px light outline around a near-black sheet
	UBorder* Outline = WT->ConstructWidget<UBorder>(UBorder::StaticClass());
	Outline->SetBrush(Solid); Outline->SetBrushColor(ColLine);
	Outline->SetPadding(FMargin(2.f));
	// [layout] top-left aligned at the screen centre; NativeTick moves it to -Base/2 once (first frame only is off-centre), so content
	// changes (wrapped messages, unlocked parts, the Upgrades column) never shift or re-centre the panel.
	if (UCanvasPanelSlot* S = Root->AddChildToCanvas(Outline)) { S->SetAnchors(FAnchors(0.5f, 0.5f)); S->SetAlignment(FVector2D(0.f, 0.f)); S->SetAutoSize(true); S->SetPosition(FVector2D::ZeroVector); }
	PanelOutline = Outline; bPanelPlaced = false;
	UBorder* Panel = WT->ConstructWidget<UBorder>(UBorder::StaticClass());
	Panel->SetBrush(Solid); Panel->SetBrushColor(WithA(ColBg, 0.92f));
	Panel->SetPadding(FMargin(20.f, 14.f, 20.f, 16.f));
	Outline->SetContent(Panel);

	UVerticalBox* Main = WT->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Panel->SetContent(Main);

	UHorizontalBox* TitleRow = WT->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Main->AddChildToVerticalBox(TitleRow);
	TitleRowW = TitleRow;
	TitleRow->AddChildToHorizontalBox(MakeText(TEXT("EDITING ROOM"), 44, ColLine, true));
	{
		UTextBlock* Hint = MakeText(TEXT("Tab / Esc: close without applying      LMB paint   RMB erase   Ctrl+Z undo"), 16, ColGrayLt);
		if (UHorizontalBoxSlot* S = TitleRow->AddChildToHorizontalBox(Hint)) { S->SetPadding(FMargin(24, 0, 0, 8)); S->SetVerticalAlignment(VAlign_Bottom); }
	}

	UHorizontalBox* Cols = WT->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* S = Main->AddChildToVerticalBox(Cols)) S->SetPadding(FMargin(0, 8, 0, 0));

	// Left column: brushes, grid, tools
	UVerticalBox* Left = WT->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	if (UHorizontalBoxSlot* S = Cols->AddChildToHorizontalBox(Left)) S->SetVerticalAlignment(VAlign_Top);
	LeftColW = Left;
	UHorizontalBox* BrushRow = WT->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Left->AddChildToVerticalBox(BrushRow);

#define FC_ADD_BTN(Box, Label, Func, Var) { UButton* B_ = MakeBtn(TEXT(Label)); B_->OnClicked.AddDynamic(this, &UFCWeaponEditorWidget::Func); if (UHorizontalBoxSlot* S_ = Box->AddChildToHorizontalBox(B_)) S_->SetPadding(FMargin(2)); Var; }
	BrushBtns.SetNum(6);
	FC_ADD_BTN(BrushRow, "White", OnWhite, BrushBtns[1] = B_);
	FC_ADD_BTN(BrushRow, "Gray", OnGray, BrushBtns[2] = B_);
	FC_ADD_BTN(BrushRow, "Black", OnBlack, BrushBtns[3] = B_);
	FC_ADD_BTN(BrushRow, "Eraser", OnEraser, BrushBtns[0] = B_);
	FC_ADD_BTN(BrushRow, "Handle", OnHandle, BrushBtns[4] = B_);
	FC_ADD_BTN(BrushRow, "NEKO CORE", OnCore, BrushBtns[5] = B_);

	// [H3] special-part brushes (unlocked only) + weapon core selector
	{
		UHorizontalBox* PartRow = WT->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		if (UVerticalBoxSlot* S = Left->AddChildToVerticalBox(PartRow)) S->SetPadding(FMargin(0, 2, 0, 0));
		PartBtns.SetNum(FCProg::NumParts);
		for (int32 p = 0; p < FCProg::NumParts; ++p) PartBtns[p] = MakeRelayBtn(FCProg::Part(p).Name, 100 + p, PartRow);
		{	// [layout] invisible spacer button: the row keeps its height when no part is unlocked yet
			UButton* Spacer = MakeBtn(TEXT(" "));
			Spacer->SetVisibility(ESlateVisibility::Hidden);
			if (UHorizontalBoxSlot* S = PartRow->AddChildToHorizontalBox(Spacer)) S->SetPadding(FMargin(2));
		}
		UHorizontalBox* CoreRow = WT->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		if (UVerticalBoxSlot* S = Left->AddChildToVerticalBox(CoreRow)) S->SetPadding(FMargin(0, 2, 0, 0));
		if (UHorizontalBoxSlot* S = CoreRow->AddChildToHorizontalBox(MakeText(TEXT("CORE"), 16, ColGrayLt))) { S->SetPadding(FMargin(2, 0, 6, 0)); S->SetVerticalAlignment(VAlign_Center); }
		CoreBtns.SetNum(FCProg::NumCores); CoreBtnTexts.SetNum(FCProg::NumCores);
		for (int32 c = 0; c < FCProg::NumCores; ++c)
		{
			UTextBlock* T = nullptr;
			CoreBtns[c] = MakeRelayBtn(FCProg::Core(c).Key, 200 + c, CoreRow, &T);
			CoreBtnTexts[c] = T;
		}
	}

	USizeBox* GridBox = WT->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	GridBox->SetWidthOverride(N * CellPx); GridBox->SetHeightOverride(N * CellPx + LegendPx);
	UFCWeaponGridWidget* Grid = WT->ConstructWidget<UFCWeaponGridWidget>(UFCWeaponGridWidget::StaticClass());
	Grid->Editor = this;
	GridBox->SetContent(Grid);
	if (UVerticalBoxSlot* S = Left->AddChildToVerticalBox(GridBox)) S->SetPadding(FMargin(2, 8, 2, 6));

	UHorizontalBox* ToolRow = WT->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Left->AddChildToVerticalBox(ToolRow);
	FC_ADD_BTN(ToolRow, "Undo", OnUndo, (void)0);
	FC_ADD_BTN(ToolRow, "Clear", OnClear, (void)0);
	FC_ADD_BTN(ToolRow, "Heatmap", OnHeat, HeatBtn = B_);
	ProgToggleBtn = MakeRelayBtn(TEXT("Upgrades"), 700, ToolRow);  // [H3]

	// Right column: bars, raw line, preview, constraints, presets
	UVerticalBox* Right = WT->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	USizeBox* RBox = WT->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	RBox->SetWidthOverride(390.f);
	RBox->SetContent(Right);
	if (UHorizontalBoxSlot* S = Cols->AddChildToHorizontalBox(RBox)) { S->SetPadding(FMargin(28, 0, 0, 0)); S->SetVerticalAlignment(VAlign_Top); }
	RightColW = RBox;

	UFCStatBarsWidget* Bars = WT->ConstructWidget<UFCStatBarsWidget>(UFCStatBarsWidget::StaticClass());
	Bars->Editor = this;
	if (UVerticalBoxSlot* S = Right->AddChildToVerticalBox(Bars)) S->SetPadding(FMargin(0, 6, 0, 0));
	StatsText = MakeText(TEXT(""), 14, ColGrayLt);
	StatsText->SetAutoWrapText(true);
	{	// [layout] fixed height (3 lines) so the preview / presets below never move
		USizeBox* SB = WT->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		SB->SetHeightOverride(52.f); SB->SetContent(StatsText);
		if (UVerticalBoxSlot* S = Right->AddChildToVerticalBox(SB)) S->SetPadding(FMargin(0, 2, 0, 8));
	}

	UFCWeaponPreviewWidget* Prev = WT->ConstructWidget<UFCWeaponPreviewWidget>(UFCWeaponPreviewWidget::StaticClass());
	Prev->Editor = this;
	Right->AddChildToVerticalBox(Prev);

	ConstraintText = MakeText(TEXT(""), 18, ColGrayLt);
	ConstraintText->SetAutoWrapText(true);
	{	// [layout] fixed height (5 lines): messages of any length keep Presets / Save / Apply in place
		USizeBox* SB = WT->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		SB->SetHeightOverride(100.f); SB->SetContent(ConstraintText);
		if (UVerticalBoxSlot* S = Right->AddChildToVerticalBox(SB)) S->SetPadding(FMargin(0, 8, 0, 8));
	}

	Right->AddChildToVerticalBox(MakeText(TEXT("Presets"), 16, ColGrayLt));
	UHorizontalBox* SlotRow = WT->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Right->AddChildToVerticalBox(SlotRow);
	SlotBtns.SetNum(5);
	FC_ADD_BTN(SlotRow, "1", OnSlot1, SlotBtns[0] = B_);
	FC_ADD_BTN(SlotRow, "2", OnSlot2, SlotBtns[1] = B_);
	FC_ADD_BTN(SlotRow, "3", OnSlot3, SlotBtns[2] = B_);
	FC_ADD_BTN(SlotRow, "4", OnSlot4, SlotBtns[3] = B_);
	FC_ADD_BTN(SlotRow, "5", OnSlot5, SlotBtns[4] = B_);
	UHorizontalBox* ActRow = WT->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* S = Right->AddChildToVerticalBox(ActRow)) S->SetPadding(FMargin(0, 6, 0, 0));
	FC_ADD_BTN(ActRow, "Save", OnSave, (void)0);
	FC_ADD_BTN(ActRow, "Load", OnLoad, (void)0);
	FC_ADD_BTN(ActRow, "Apply", OnApply, ApplyBtn = B_);
	FC_ADD_BTN(ActRow, "Close", OnClose, (void)0);
#undef FC_ADD_BTN

	// [H3] progression column: points, upgrades (+ free respec), unlocks, challenges. Hidden until "Upgrades".
	{
		UVerticalBox* PV = WT->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		USizeBox* PB = WT->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		PB->SetWidthOverride(400.f);
		UScrollBox* PScroll = WT->ConstructWidget<UScrollBox>(UScrollBox::StaticClass());  // [layout] capped to the editor height in NativeTick
		PScroll->AddChild(PV);
		PB->SetContent(PScroll);
		if (UHorizontalBoxSlot* S = Cols->AddChildToHorizontalBox(PB)) { S->SetPadding(FMargin(28, 0, 0, 0)); S->SetVerticalAlignment(VAlign_Top); }
		PB->SetVisibility(ESlateVisibility::Collapsed);
		ProgBox = PB;
		PV->AddChildToVerticalBox(MakeText(TEXT("UPGRADES"), 30, ColLine, true));
		PointsText = MakeText(TEXT(""), 18, ColAccent);
		PointsText->SetAutoWrapText(true);
		if (UVerticalBoxSlot* S = PV->AddChildToVerticalBox(PointsText)) S->SetPadding(FMargin(0, 0, 0, 4));
		UpgradeTexts.SetNum(FCProg::NumUpgrades); UpgradeBtns.SetNum(FCProg::NumUpgrades); UpgradeBtnTexts.SetNum(FCProg::NumUpgrades);
		for (int32 u = 0; u < FCProg::NumUpgrades; ++u)
		{
			UHorizontalBox* Row = WT->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
			if (UVerticalBoxSlot* S = PV->AddChildToVerticalBox(Row)) S->SetPadding(FMargin(0, 1, 0, 1));
			UTextBlock* T = MakeText(TEXT(""), 14, ColLine);
			T->SetAutoWrapText(true);
			if (UHorizontalBoxSlot* S = Row->AddChildToHorizontalBox(T)) { S->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); S->SetVerticalAlignment(VAlign_Center); }
			UTextBlock* BT = nullptr;
			UpgradeBtns[u] = MakeRelayBtn(TEXT("+"), 300 + u, Row, &BT);
			UpgradeTexts[u] = T; UpgradeBtnTexts[u] = BT;
		}
		MakeRelayBtn(TEXT("Respec (free)"), 400, PV);
		if (UVerticalBoxSlot* S = PV->AddChildToVerticalBox(MakeText(TEXT("UNLOCKS"), 22, ColLine, true))) S->SetPadding(FMargin(0, 6, 0, 0));
		UWrapBox* WB = WT->ConstructWidget<UWrapBox>(UWrapBox::StaticClass());
		PV->AddChildToVerticalBox(WB);
		UnlockCoreBtns.SetNum(FCProg::NumCores);
		for (int32 c = 1; c < FCProg::NumCores; ++c)
			UnlockCoreBtns[c] = MakeRelayBtn(FString::Printf(TEXT("%s core  %d pt"), FCProg::Core(c).Key, FCProg::Core(c).UnlockCost), 500 + c, WB);
		UnlockPartBtns.SetNum(FCProg::NumParts);
		for (int32 p = 0; p < FCProg::NumParts; ++p)
			UnlockPartBtns[p] = MakeRelayBtn(FString::Printf(TEXT("%s  %d pt"), FCProg::Part(p).Name, FCProg::Part(p).UnlockCost), 600 + p, WB);
		UnlockHint = MakeText(TEXT("Everything unlocked."), 14, ColGrayLt);
		PV->AddChildToVerticalBox(UnlockHint);
		if (UVerticalBoxSlot* S = PV->AddChildToVerticalBox(MakeText(TEXT("CHALLENGES"), 22, ColLine, true))) S->SetPadding(FMargin(0, 6, 0, 0));
		ChallengeText = MakeText(TEXT(""), 13, ColGrayLt);
		ChallengeText->SetAutoWrapText(true);
		PV->AddChildToVerticalBox(ChallengeText);
	}
}

// [layout]
void UFCWeaponEditorWidget::NativeTick(const FGeometry& G, float Dt)
{
	Super::NativeTick(G, Dt);
	if (bPanelPlaced || !PanelOutline || !TitleRowW || !LeftColW || !RightColW) return;
	const FVector2D T = TitleRowW->GetDesiredSize(), L = LeftColW->GetDesiredSize(), R = RightColW->GetDesiredSize();
	if (L.X < 1.f || R.X < 1.f) return;  // not prepassed yet
	const float ColsH = FMath::Max(L.Y, R.Y);
	// outline 2 + panel padding (20/14/20/16) + title + 8 gap + columns (left | 28 | right)
	const FVector2D Base(4.f + 40.f + FMath::Max(T.X, L.X + 28.f + R.X), 4.f + 30.f + T.Y + 8.f + ColsH);
	if (UCanvasPanelSlot* S = Cast<UCanvasPanelSlot>(PanelOutline->Slot)) S->SetPosition(-Base * 0.5f);
	if (USizeBox* PB = Cast<USizeBox>(ProgBox)) PB->SetMaxDesiredHeight(ColsH);
	bPanelPlaced = true;
}

// [H3]
UButton* UFCWeaponEditorWidget::MakeRelayBtn(const FString& Label, int32 Id, UPanelWidget* Parent, UTextBlock** OutText)
{
	UButton* B = MakeBtn(*Label, OutText);
	UFCEditorBtnRelay* R = NewObject<UFCEditorBtnRelay>(this);
	R->Editor = this; R->Id = Id;
	Relays.Add(R);
	B->OnClicked.AddDynamic(R, &UFCEditorBtnRelay::Click);
	if (UHorizontalBox* HB = Cast<UHorizontalBox>(Parent)) { if (UHorizontalBoxSlot* S = HB->AddChildToHorizontalBox(B)) { S->SetPadding(FMargin(2)); S->SetVerticalAlignment(VAlign_Center); } }
	else if (UWrapBox* WB = Cast<UWrapBox>(Parent)) { if (UWrapBoxSlot* S = WB->AddChildToWrapBox(B)) S->SetPadding(FMargin(2)); }
	else if (UVerticalBox* VB = Cast<UVerticalBox>(Parent)) { if (UVerticalBoxSlot* S = VB->AddChildToVerticalBox(B)) { S->SetPadding(FMargin(0, 4, 0, 2)); S->SetHorizontalAlignment(HAlign_Left); } }
	else if (Parent) Parent->AddChild(B);
	return B;
}

void UFCWeaponEditorWidget::OnRelay(int32 Id)
{
	const UObject* Ctx = Pawn.IsValid() ? static_cast<const UObject*>(Pawn.Get()) : static_cast<const UObject*>(this);
	UFCProgression* PG = UFCProgression::Get(Ctx);
	NoticeStr.Reset();
	if (Id >= 100 && Id < 100 + FCProg::NumParts)
	{
		const int32 p = Id - 100;
		const FFCPartDef& D = FCProg::Part(p);
		if (PG && PG->IsPartUnlocked(p)) { Brush = 6 + p; NoticeStr = FString::Printf(TEXT("%s (%.1f kg): %s %s"), D.Name, D.MassKg, D.Desc, D.Downside); }
	}
	else if (Id >= 200 && Id < 200 + FCProg::NumCores)
	{
		const int32 c = Id - 200;
		if (PG && PG->IsCoreUnlocked(c)) { PendingCore = c; NoticeStr = TEXT("Core selected - Apply to equip."); }
		else NoticeStr = FString::Printf(TEXT("%s is locked (Upgrades > Unlocks)."), FCProg::Core(c).Name);
	}
	else if (Id >= 300 && Id < 300 + FCProg::NumUpgrades)
	{
		const int32 u = Id - 300;
		NoticeStr = (PG && PG->BuyUpgrade(u)) ? FString::Printf(TEXT("Upgraded: %s."), FCProg::Upgrade(u).Name) : FString(TEXT("Not enough points (or maxed)."));
	}
	else if (Id == 400) { if (PG) PG->Respec(); NoticeStr = TEXT("Upgrades refunded (free respec)."); }
	else if (Id >= 500 && Id < 500 + FCProg::NumCores)
	{
		const int32 c = Id - 500;
		NoticeStr = (PG && PG->BuyCore(c)) ? FString::Printf(TEXT("Unlocked: %s."), FCProg::Core(c).Name) : FString(TEXT("Not enough points."));
	}
	else if (Id >= 600 && Id < 600 + FCProg::NumParts)
	{
		const int32 p = Id - 600;
		NoticeStr = (PG && PG->BuyPart(p)) ? FString::Printf(TEXT("Unlocked: %s part."), FCProg::Part(p).Name) : FString(TEXT("Not enough points."));
	}
	else if (Id == 700)
	{
		bShowProg = !bShowProg;
		if (ProgBox) ProgBox->SetVisibility(bShowProg ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	Recompute();
}

void UFCWeaponEditorWidget::RefreshProgPanel()
{
	const UObject* Ctx = Pawn.IsValid() ? static_cast<const UObject*>(Pawn.Get()) : static_cast<const UObject*>(this);
	const UFCProgression* PG = UFCProgression::Get(Ctx);
	if (!PG) return;
	const int32 Pts = PG->GetPoints();
	if (PointsText) PointsText->SetText(FText::FromString(FString::Printf(TEXT("Points: %d   (in upgrades: %d, respec is free)"), Pts, PG->GetUpgradeSpent())));
	for (int32 u = 0; u < FCProg::NumUpgrades; ++u)
	{
		const int32 C = PG->NextCost(u);
		if (UpgradeTexts.IsValidIndex(u) && UpgradeTexts[u]) UpgradeTexts[u]->SetText(FText::FromString(PG->GetUpgradeLine(u)));
		if (UpgradeBtnTexts.IsValidIndex(u) && UpgradeBtnTexts[u]) UpgradeBtnTexts[u]->SetText(FText::FromString(C < 0 ? FString(TEXT("MAX")) : FString::Printf(TEXT("+ %d"), C)));
		if (UpgradeBtns.IsValidIndex(u) && UpgradeBtns[u]) UpgradeBtns[u]->SetIsEnabled(C >= 0 && C <= Pts);
	}
	bool bAnyLocked = false;
	for (int32 c = 1; c < FCProg::NumCores; ++c)
		if (UnlockCoreBtns.IsValidIndex(c) && UnlockCoreBtns[c])
		{
			const bool bLocked = !PG->IsCoreUnlocked(c);
			bAnyLocked |= bLocked;
			UnlockCoreBtns[c]->SetVisibility(bLocked ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
			UnlockCoreBtns[c]->SetIsEnabled(FCProg::Core(c).UnlockCost <= Pts);
		}
	for (int32 p = 0; p < FCProg::NumParts; ++p)
		if (UnlockPartBtns.IsValidIndex(p) && UnlockPartBtns[p])
		{
			const bool bLocked = !PG->IsPartUnlocked(p);
			bAnyLocked |= bLocked;
			UnlockPartBtns[p]->SetVisibility(bLocked ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
			UnlockPartBtns[p]->SetIsEnabled(FCProg::Part(p).UnlockCost <= Pts);
		}
	if (UnlockHint) UnlockHint->SetVisibility(bAnyLocked ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
	if (ChallengeText)
	{
		FString S;
		for (int32 c = 0; c < FCProg::NumChallenges; ++c) { if (c) S += TEXT("\n"); S += PG->GetChallengeLine(c); }
		ChallengeText->SetText(FText::FromString(S));
	}
	for (int32 p = 0; p < PartBtns.Num(); ++p)
		if (PartBtns[p])
		{
			PartBtns[p]->SetVisibility(PG->IsPartUnlocked(p) ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
			StyleBtn(PartBtns[p], Brush == 6 + p);
		}
	for (int32 c = 0; c < CoreBtns.Num(); ++c)
		if (CoreBtns[c])
		{
			const bool bOpen = PG->IsCoreUnlocked(c);
			CoreBtns[c]->SetIsEnabled(bOpen);
			if (CoreBtnTexts.IsValidIndex(c) && CoreBtnTexts[c]) CoreBtnTexts[c]->SetText(FText::FromString(bOpen ? FString(FCProg::Core(c).Key) : FString::Printf(TEXT("%s (locked)"), FCProg::Core(c).Key)));
			StyleBtn(CoreBtns[c], PendingCore == c);
		}
	StyleBtn(ProgToggleBtn, bShowProg);
}

void UFCWeaponEditorWidget::OpenFor(AFCPencilCharacter* P)
{
	Pawn = P;
	NoticeStr.Reset();
	UndoStack.Reset();
	Brush = 1; bHeat = true;
	{ const UFCProgression* PG = UFCProgression::Get(P ? static_cast<const UObject*>(P) : static_cast<const UObject*>(this)); PendingCore = PG ? (int32)PG->GetCore() : 0; }  // [H3]
	if (ProgBox) ProgBox->SetVisibility(bShowProg ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);  // [H3]
	LoadPresetsFromDisk();
	if (P && P->Weapon && P->Weapon->Art.Num()) LoadRows(P->Weapon->Art);
	else LoadRows(TArray<FString>());
	Recompute();
}

void UFCWeaponEditorWidget::LoadPresetsFromDisk()
{
	if (!Presets)
	{
		Presets = Cast<UFCWeaponPresets>(UGameplayStatics::LoadGameFromSlot(SlotName, 0));
		if (!Presets) Presets = Cast<UFCWeaponPresets>(UGameplayStatics::CreateSaveGameObject(UFCWeaponPresets::StaticClass()));
	}
	Presets->Slots.SetNum(5);
	for (int32 i = 0; i < 4; ++i)
		if (Presets->Slots[i].Rows.Num() == 0) Presets->Slots[i].Rows = AFCDotWeapon::PresetArt(i, Presets->Slots[i].Name);
}

void UFCWeaponEditorWidget::LoadRows(const TArray<FString>& Rows)
{
	Cells.Init(0, N * N); Handle = FIntPoint(-1, -1);
	const int32 R = FMath::Min(Rows.Num(), N);
	int32 W = 0;
	for (int32 r = 0; r < R; ++r) W = FMath::Max(W, Rows[r].Len());
	W = FMath::Min(W, N);
	const int32 R0 = (N - R) / 2, C0 = FMath::Clamp(1, 0, N - W);
	for (int32 r = 0; r < R; ++r)
		for (int32 c = 0; c < W && c < Rows[r].Len(); ++c)
		{
			uint8 V = 0;
			switch (Rows[r][c]) { case 'w': V = 1; break; case 'g': V = 2; break; case 'b': V = 3; break; case 'k': V = 5; break; case 'H': V = 2; Handle = FIntPoint(R0 + r, C0 + c); break; default: break; }
			if (!V) { const int32 WV = AFCDotWeapon::ValOfChar(Rows[r][c]); if (WV >= 5) V = (uint8)(WV + 1); }  // [H3] parts
			Cells[(R0 + r) * N + C0 + c] = V;
		}
}

TArray<FString> UFCWeaponEditorWidget::GridToRows() const
{
	TArray<FString> Rows;
	for (int32 y = 0; y < N; ++y)
	{
		FString S;
		for (int32 x = 0; x < N; ++x)
		{
			const uint8 V = Cells[y * N + x];
			TCHAR Ch = '.';
			if (Handle.X == y && Handle.Y == x) Ch = 'H';
			else if (V == 1) Ch = 'w'; else if (V == 2) Ch = 'g'; else if (V == 3) Ch = 'b'; else if (V == 5) Ch = 'k';
			else if (V >= 6) Ch = AFCDotWeapon::CharOfVal(V - 1);  // [H3] parts
			S.AppendChar(Ch);
		}
		Rows.Add(S);
	}
	return Rows;
}

void UFCWeaponEditorWidget::PushUndo()
{
	FSnap S; S.Cells = Cells; S.Handle = Handle;
	UndoStack.Add(MoveTemp(S));
	if (UndoStack.Num() > 50) UndoStack.RemoveAt(0);
}

void UFCWeaponEditorWidget::Undo()
{
	if (UndoStack.Num() == 0) { NoticeStr = TEXT("Nothing to undo."); Recompute(); return; }
	FSnap S = UndoStack.Pop();
	Cells = S.Cells; Handle = S.Handle;
	NoticeStr.Reset();
	Recompute();
}

void UFCWeaponEditorWidget::BeginStroke()
{
	StrokeStart.Cells = Cells; StrokeStart.Handle = Handle; bStroke = true;
}

void UFCWeaponEditorWidget::EndStroke()
{
	if (!bStroke) return;
	bStroke = false;
	if (StrokeStart.Cells != Cells || StrokeStart.Handle != Handle)
	{
		UndoStack.Add(StrokeStart);
		if (UndoStack.Num() > 50) UndoStack.RemoveAt(0);
	}
}

void UFCWeaponEditorWidget::StrokeAt(int32 X, int32 Y, bool bErase)
{
	SetCell(X, Y, bErase ? 0 : Brush);
	Recompute();
}

void UFCWeaponEditorWidget::SetCell(int32 X, int32 Y, int32 V)
{
	if (X < 0 || Y < 0 || X >= N || Y >= N) return;
	const bool bIsHandle = Handle.X == Y && Handle.Y == X;
	if (V == 5) { PlaceCore(X, Y); return; }
	if (V <= 0 && Cells[Y * N + X] == 5) { RemoveCore(); return; }
	if (V <= 0) { Cells[Y * N + X] = 0; if (bIsHandle) Handle = FIntPoint(-1, -1); }
	else if (V == 4 || V > 11) { Cells[Y * N + X] = 2; Handle = FIntPoint(Y, X); }  // previous handle cell stays as a gray dot ([H3] 6..11 = parts)
	else if (!bIsHandle) Cells[Y * N + X] = (uint8)V;
}

void UFCWeaponEditorWidget::RemoveCore()
{
	for (uint8& V : Cells) if (V == 5) V = 0;
}

/** Fixed 2 rows x 5 columns block centred on (X,Y); moves the existing core. Refuses to cover the handle. */
void UFCWeaponEditorWidget::PlaceCore(int32 X, int32 Y)
{
	const AFCPencilCharacter* PC = Pawn.Get();
	if (PC && !PC->HasNekoCore()) return;
	const int32 X0 = FMath::Clamp(X - 2, 0, N - 5), Y0 = FMath::Clamp(Y - 1, 0, N - 2);
	if (Handle.X >= Y0 && Handle.X < Y0 + 2 && Handle.Y >= X0 && Handle.Y < X0 + 5) return;
	RemoveCore();
	for (int32 r = 0; r < 2; ++r) for (int32 c = 0; c < 5; ++c) Cells[(Y0 + r) * N + X0 + c] = 5;
}

void UFCWeaponEditorWidget::EditorSetCell(int32 X, int32 Y, int32 V)
{
	PushUndo();
	SetCell(X, Y, V);
	Recompute();
}

void UFCWeaponEditorWidget::OnClear()
{
	PushUndo();
	Cells.Init(0, N * N); Handle = FIntPoint(-1, -1);
	Recompute();
}

void UFCWeaponEditorWidget::SelectSlot(int32 I)
{
	ActiveSlot = FMath::Clamp(I, 0, 4);
	NoticeStr = FString::Printf(TEXT("Slot %d selected."), ActiveSlot + 1);
	Recompute();
}

void UFCWeaponEditorWidget::OnSave()
{
	LoadPresetsFromDisk();
	FFCPresetSlot& S = Presets->Slots[ActiveSlot];
	S.Rows = GridToRows(); S.Name = FString::Printf(TEXT("Slot %d"), ActiveSlot + 1);
	const bool bOk = UGameplayStatics::SaveGameToSlot(Presets, SlotName, 0);
	NoticeStr = bOk ? FString::Printf(TEXT("Saved to slot %d."), ActiveSlot + 1) : TEXT("Save failed.");
	Recompute();
}

void UFCWeaponEditorWidget::OnLoad()
{
	Presets = nullptr;
	LoadPresetsFromDisk();
	const FFCPresetSlot& S = Presets->Slots[ActiveSlot];
	if (S.Rows.Num() == 0) { NoticeStr = FString::Printf(TEXT("Slot %d is empty."), ActiveSlot + 1); Recompute(); return; }
	PushUndo();
	LoadRows(S.Rows);
	NoticeStr = FString::Printf(TEXT("Loaded slot %d."), ActiveSlot + 1);
	Recompute();
}

void UFCWeaponEditorWidget::OnClose()
{
	if (AFCPencilCharacter* P = Pawn.Get()) P->CloseWeaponEditor();
}

bool UFCWeaponEditorWidget::Validate(FString& Reason) const
{
	if (Dots == 0) { Reason = TEXT("Grid is empty."); return false; }
	if (Handle.X < 0) { Reason = TEXT("Place a handle."); return false; }
	if (Disconnected > 0) { Reason = FString::Printf(TEXT("%d dot(s) not connected to the handle (X)."), Disconnected); return false; }
	if (Dots > MaxDots) { Reason = FString::Printf(TEXT("Too many dots: %d / %d."), Dots, MaxDots); return false; }
	if (TotalMass > MaxWeight + 0.001f) { Reason = FString::Printf(TEXT("Too heavy: %.1f / %.1f kg."), TotalMass, MaxWeight); return false; }
	// [H3] special parts: max count + unlocked
	const UFCProgression* PG = UFCProgression::Get(Pawn.IsValid() ? static_cast<const UObject*>(Pawn.Get()) : static_cast<const UObject*>(this));
	for (int32 p = 0; p < FCProg::NumParts; ++p)
	{
		const FFCPartDef& D = FCProg::Part(p);
		if (PartCount[p] > D.MaxCount) { Reason = FString::Printf(TEXT("Max %d %s part."), D.MaxCount, D.Name); return false; }
		if (PartCount[p] > 0 && PG && !PG->IsPartUnlocked(p)) { Reason = FString::Printf(TEXT("%s part is locked."), D.Name); return false; }
	}
	return true;
}

void UFCWeaponEditorWidget::EnsureRefs(const UFCSwingComponent* Sw)
{
	if (bRefsReady) return;
	bRefsReady = true;
	float MaxPow = 1.f, MaxReach = 0.5f;
	for (int32 i = 0; i < AFCDotWeapon::PresetCount; ++i)
	{
		FString Name; FFCWeaponProps P;
		if (!AFCDotWeapon::ComputeProps(AFCDotWeapon::PresetArt(i, Name), P)) continue;
		const FFCSwingPlan Pl = Sw->PlanFrontSwing(P.Inertia, P.Reach);
		for (const FFCColumn& C : P.Columns) MaxPow = FMath::Max(MaxPow, Sw->DamageAt(C.Mass, Pl.PeakOmega, C.DistM));
		MaxReach = FMath::Max(MaxReach, P.Reach);
	}
	RefPower = MaxPow * 1.15f; RefReach = MaxReach * 1.15f;
}

bool UFCWeaponEditorWidget::CalcMetrics(const TArray<FString>& Rows, const UFCSwingComponent* Sw, float Out[4]) const
{
	FFCWeaponProps P;
	if (!AFCDotWeapon::ComputeProps(Rows, P)) return false;
	const FFCSwingPlan Pl = Sw->PlanFrontSwing(P.Inertia, P.Reach);
	float Peak = 0.f;
	for (const FFCColumn& C : P.Columns) Peak = FMath::Max(Peak, Sw->DamageAt(C.Mass, Pl.PeakOmega, C.DistM));
	Out[0] = FMath::Clamp(1.f - (Pl.Strike - 0.05f) / 0.08f, 0.f, 1.f);   // SPEED: shorter strike = faster
	Out[1] = FMath::Clamp(Peak / FMath::Max(RefPower, 0.01f), 0.f, 1.f);   // POWER: peak damage at the tip
	Out[2] = FMath::Clamp(P.Reach / FMath::Max(RefReach, 0.01f), 0.f, 1.f); // REACH
	Out[3] = FMath::Clamp(P.Mass / FMath::Max(MaxWeight, 1.f), 0.f, 1.f);   // WEIGHT vs limit
	return true;
}

void UFCWeaponEditorWidget::Recompute()
{
	// Counts + connectivity (4-neighbourhood flood fill from the handle).
	Dots = 0; Disconnected = 0;
	Reach.Init(0, N * N);
	int32 CoreN = 0;
	for (uint8 V : Cells) { if (V == 5) ++CoreN; else if (V) ++Dots; }
	bHasCore = CoreN > 0; if (bHasCore) Dots += CoreCost;
	// [H3] progression limits + part counts
	{
		const UFCProgression* PG = UFCProgression::Get(Pawn.IsValid() ? static_cast<const UObject*>(Pawn.Get()) : static_cast<const UObject*>(this));
		if (PG) { MaxWeight = PG->WeightLimit(); MaxDots = PG->MaxDots(); }
		for (int32& C : PartCount) C = 0;
		for (uint8 V : Cells) if (V >= 6 && V < 6 + FCProg::NumParts) ++PartCount[V - 6];
	}
	// Connectivity: 4-neighbourhood flood fill from the handle; [H3] thread cells also link cells up to 3 away.
	AFCDotWeapon::FloodConnect(N, N, [this](int32 r, int32 c) { return WeaponValOf(Cells[r * N + c]); }, Handle, Reach, true);
	for (int32 i = 0; i < N * N; ++i) if (Cells[i] && !Reach[i]) ++Disconnected;

	// Physics via the same code as the in-game weapon.
	FFCWeaponProps P;
	const TArray<FString> Rows = GridToRows();
	bHasStats = Handle.X >= 0 && Dots > 0 && AFCDotWeapon::ComputeProps(Rows, P);
	TotalMass = 0.f;
	for (uint8 V : Cells) TotalMass += AFCDotWeapon::CellMassTable[FMath::Clamp(WeaponValOf(V), 0, 10)];  // [H3] parts
	HeatT.Init(0.f, N * N);
	PrevCells.Reset(); PrevReachCm = 0.f; bHasDelta = false;
	FString RawShort;
	if (bHasStats)
	{
		FVector2D Sum = FVector2D::ZeroVector;
		for (int32 y = 0; y < N; ++y) for (int32 x = 0; x < N; ++x) { const float m = AFCDotWeapon::CellMassTable[FMath::Clamp(WeaponValOf(Cells[y * N + x]), 0, 10)]; /* [H3] */ Sum += FVector2D(x + 0.5f, y + 0.5f) * m; }
		COMCell = TotalMass > 0.f ? Sum / TotalMass : FVector2D::ZeroVector;

		const AFCPencilCharacter* PC = Pawn.Get();
		const UFCSwingComponent* Sw = PC && PC->Swing ? PC->Swing.Get() : GetDefault<UFCSwingComponent>();
		EnsureRefs(Sw);
		Plan = Sw->PlanFrontSwing(P.Inertia, P.Reach);
		StatsStr = FString::Printf(TEXT("Dots %d / %d\nMass %.1f / %.1f kg\nCentre of mass (%.2f, %.2f) m from handle\nInertia I %.2f kg m2\nReach R %.2f m\nLight->heavy t %.2f\nSwing: anticipation %.3f  strike %.3f  hold %.3f  recover %.3f s\nPeak omega %.1f rad/s   peak tip speed %.1f m/s"),
			Dots, MaxDots, P.Mass, MaxWeight, P.COM.X, P.COM.Y, P.Inertia, P.Reach, Plan.T, Plan.Antic, Plan.Strike, Plan.Hold, Plan.Recover, Plan.PeakOmega, Plan.PeakTip);
		RawShort = FString::Printf(TEXT("%d dots   %.1f / %.0f kg   reach %.2f m   strike %.2f s   (hover bars for details)"), Dots, P.Mass, MaxWeight, P.Reach, Plan.Strike);

		// Bars + delta vs the equipped weapon.
		float Cur[4], Base[4];
		if (CalcMetrics(Rows, Sw, Cur))
		{
			for (int32 i = 0; i < 4; ++i) { StatV[i] = Cur[i]; StatD[i] = 0.f; }
			if (PC && PC->Weapon && PC->Weapon->Art.Num() && CalcMetrics(PC->Weapon->Art, Sw, Base))
			{
				bHasDelta = true;
				for (int32 i = 0; i < 4; ++i) StatD[i] = Cur[i] - Base[i];
			}
		}

		// Preview silhouette: cell offsets from the handle, rotated so the tip lies on +X (same maths as ComputeProps).
		PrevReachCm = P.Reach * 100.f;
		const float Cm = AFCDotWeapon::CellCm;
		for (int32 py = 0; py < N; ++py)
			for (int32 px = 0; px < N; ++px)
			{
				const uint8 V = Cells[py * N + px];
				if (!V) continue;
				const FVector2f d((px - Handle.Y) * Cm, (Handle.X - py) * Cm);
				PrevCells.Add({ FVector2f(d.X * P.Cp + d.Y * P.Sp, -d.X * P.Sp + d.Y * P.Cp), V });
			}

		if (bHeat)
		{
			TArray<float> Raw; Raw.Init(-1.f, N * N);
			float Mn = TNumericLimits<float>::Max(), Mx = 0.f;
			for (int32 i = 0; i < N * N; ++i)
			{
				if (!Cells[i]) continue;
				const int32 Idx = P.ColKeys.IndexOfByKey(P.CellCol.IsValidIndex(i) ? P.CellCol[i] : INT32_MIN);
				if (Idx == INDEX_NONE) continue;
				const float D = Sw->DamageAt(P.Columns[Idx].Mass, Plan.PeakOmega, P.Columns[Idx].DistM);
				Raw[i] = D; Mn = FMath::Min(Mn, D); Mx = FMath::Max(Mx, D);
			}
			for (int32 i = 0; i < N * N; ++i) if (Raw[i] >= 0.f) HeatT[i] = Mx > Mn ? (Raw[i] - Mn) / (Mx - Mn) : 0.5f;
		}
	}
	else
	{
		StatsStr = FString::Printf(TEXT("Dots %d / %d\nMass %.1f / %.1f kg\n(place a handle for full stats)"), Dots, MaxDots, TotalMass, MaxWeight);
		StatV[3] = FMath::Clamp(TotalMass / FMath::Max(MaxWeight, 1.f), 0.f, 1.f);
		RawShort = FString::Printf(TEXT("%d dots   %.1f / %.0f kg   (place a handle for full stats)"), Dots, TotalMass, MaxWeight);
	}

	FString Reason;
	const bool bOk = Validate(Reason);
	ConstraintStr = bOk ? TEXT("OK - ready to apply.") : TEXT("Cannot apply: ") + Reason;
	if (bHasCore) { StatsStr += TEXT("\nCore: Nekormancer - cats join your hits"); ConstraintStr += TEXT("\nCore: Nekormancer - cats join your hits"); }
	// [H3] weapon core + special parts summary
	if (PendingCore > 0)
	{
		const FFCCoreDef& CD = FCProg::Core(PendingCore);
		StatsStr += FString::Printf(TEXT("\n%s: %s"), CD.Name, CD.Desc);
		ConstraintStr += FString::Printf(TEXT("\n%s: %s"), CD.Name, CD.Desc);
	}
	for (int32 p = 0; p < FCProg::NumParts; ++p)
		if (PartCount[p] > 0)
		{
			const FFCPartDef& PD = FCProg::Part(p);
			StatsStr += FString::Printf(TEXT("\n%s x%d: %s %s"), PD.Name, PartCount[p], PD.Desc, PD.Downside);
			ConstraintStr += FString::Printf(TEXT("\n%s x%d: %s"), PD.Name, PartCount[p], PD.Downside);
		}
	if (NoticeStr.Len()) ConstraintStr += TEXT("\n") + NoticeStr;
	if (BrushBtns.IsValidIndex(5) && BrushBtns[5])
	{
		const AFCPencilCharacter* OwnPC = Pawn.Get();
		BrushBtns[5]->SetVisibility((OwnPC && OwnPC->HasNekoCore()) ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}

	if (StatsText) StatsText->SetText(FText::FromString(RawShort));
	if (ConstraintText)
	{
		ConstraintText->SetText(FText::FromString(ConstraintStr));
		ConstraintText->SetColorAndOpacity(FSlateColor(bOk ? ColGrayLt : ColAccent));
	}
	if (ApplyBtn)
	{
		ApplyBtn->SetIsEnabled(bOk);
		ApplyBtn->SetToolTipText(bOk ? FText::GetEmpty() : FText::FromString(Reason));
	}
	for (int32 i = 0; i < BrushBtns.Num(); ++i) StyleBtn(BrushBtns[i], i == Brush);
	for (int32 i = 0; i < SlotBtns.Num(); ++i) StyleBtn(SlotBtns[i], i == ActiveSlot);
	StyleBtn(HeatBtn, bHeat);
	RefreshProgPanel();  // [H3]
}

bool UFCWeaponEditorWidget::EditorApply()
{
	Recompute();
	FString Reason;
	if (!Validate(Reason)) { UE_LOG(LogTemp, Log, TEXT("FC editor: apply refused: %s"), *Reason); return false; }
	AFCPencilCharacter* P = Pawn.Get();
	if (!P) return false;
	if (UFCProgression* PG = UFCProgression::Get(P)) PG->SetCore(PendingCore);  // [H3] equip the selected core
	P->ApplyWeaponArt(GridToRows(), TEXT("Custom"));
	P->CloseWeaponEditor();
	return true;
}

FReply UFCWeaponEditorWidget::NativeOnKeyDown(const FGeometry& G, const FKeyEvent& E)
{
	const FKey K = E.GetKey();
	if (K == EKeys::Tab || K == EKeys::Escape) { OnClose(); return FReply::Handled(); }
	if (K == EKeys::Z && E.IsControlDown()) { Undo(); return FReply::Handled(); }
	return FReply::Handled();  // swallow everything else while editing
}
