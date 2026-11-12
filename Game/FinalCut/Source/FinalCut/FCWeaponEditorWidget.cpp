#include "FCWeaponEditorWidget.h"
#include "FCPencilCharacter.h"
#include "FCSwingComponent.h"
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

namespace
{
	const FLinearColor ColText(0.92f, 0.92f, 0.92f), ColDim(0.6f, 0.6f, 0.6f), ColAccent(1.f, 0.55f, 0.1f);
	const TCHAR* SlotName = TEXT("WeaponPresets");

	FLinearColor HeatColor(float t)
	{
		const FLinearColor Blue(0.05f, 0.25f, 1.f), Yellow(1.f, 0.85f, 0.05f), Red(1.f, 0.05f, 0.03f);
		return t < 0.5f ? FMath::Lerp(Blue, Yellow, t * 2.f) : FMath::Lerp(Yellow, Red, (t - 0.5f) * 2.f);
	}
}

// ---------------------------------------------------------------- Slate grid
class SFCWeaponGrid : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SFCWeaponGrid) {}
		SLATE_ARGUMENT(TWeakObjectPtr<UFCWeaponEditorWidget>, Editor)
	SLATE_END_ARGS()

	void Construct(const FArguments& A) { Editor = A._Editor; }

	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(UFCWeaponEditorWidget::N * UFCWeaponEditorWidget::CellPx); }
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
		static const FSlateColorBrush White(FLinearColor::White);
		const int32 N = UFCWeaponEditorWidget::N;
		const float C = UFCWeaponEditorWidget::CellPx;
		auto Box = [&](float x, float y, float w, float h, const FLinearColor& Col, int32 L)
		{
			FSlateDrawElement::MakeBox(Out, L, G.ToPaintGeometry(FVector2f(w, h), FSlateLayoutTransform(FVector2f(x, y))), &White, ESlateDrawEffect::None, Col);
		};
		auto Lines = [&](const TArray<FVector2f>& P, const FLinearColor& Col, float Th, int32 L)
		{
			FSlateDrawElement::MakeLines(Out, L, G.ToPaintGeometry(), P, ESlateDrawEffect::None, Col, true, Th);
		};
		static const FLinearColor Base[4] = { FLinearColor::Black, FLinearColor(0.95f, 0.95f, 0.95f), FLinearColor(0.55f, 0.55f, 0.55f), FLinearColor(0.10f, 0.10f, 0.16f) };

		for (int32 y = 0; y < N; ++y)
			for (int32 x = 0; x < N; ++x)
			{
				const bool Odd = ((x + y) & 1) != 0;
				Box(x * C, y * C, C, C, Odd ? FLinearColor(0.085f, 0.085f, 0.09f) : FLinearColor(0.12f, 0.12f, 0.125f), LayerId);
			}
		for (int32 y = 0; y < N; ++y)
			for (int32 x = 0; x < N; ++x)
			{
				const uint8 V = E->GetCell(x, y);
				if (!V) continue;
				FLinearColor Col = Base[V];
				if (V == 3) Box(x * C + 1, y * C + 1, C - 2, C - 2, FLinearColor(0.35f, 0.35f, 0.45f), LayerId + 1);
				if (E->ShowHeat()) Col = FMath::Lerp(Col, HeatColor(E->GetHeatT(x, y)), 0.85f);
				Box(x * C + 2, y * C + 2, C - 4, C - 4, Col, LayerId + 2);
			}
		// Handle marker
		const FIntPoint H = E->GetHandle();
		if (H.X >= 0) Box(H.Y * C + 6, H.X * C + 6, C - 12, C - 12, ColAccent, LayerId + 3);
		// Disconnected: red X
		for (int32 y = 0; y < N; ++y)
			for (int32 x = 0; x < N; ++x)
				if (E->IsDisconnected(x, y))
				{
					const FLinearColor Red(1.f, 0.1f, 0.1f);
					Lines({ FVector2f(x * C + 3, y * C + 3), FVector2f((x + 1) * C - 3, (y + 1) * C - 3) }, Red, 2.f, LayerId + 4);
					Lines({ FVector2f((x + 1) * C - 3, y * C + 3), FVector2f(x * C + 3, (y + 1) * C - 3) }, Red, 2.f, LayerId + 4);
				}
		// Centre of mass: circle
		FVector2D COM;
		if (E->GetCOMCell(COM))
		{
			TArray<FVector2f> Ring;
			const FVector2f Ctr(COM.X * C, COM.Y * C);
			for (int32 i = 0; i <= 24; ++i)
			{
				const float A = i * (UE_TWO_PI / 24.f);
				Ring.Add(Ctr + FVector2f(FMath::Cos(A), FMath::Sin(A)) * 7.f);
			}
			Lines(Ring, FLinearColor(0.3f, 1.f, 0.4f), 2.f, LayerId + 5);
			Lines({ Ctr + FVector2f(-3, 0), Ctr + FVector2f(3, 0) }, FLinearColor(0.3f, 1.f, 0.4f), 1.5f, LayerId + 5);
			Lines({ Ctr + FVector2f(0, -3), Ctr + FVector2f(0, 3) }, FLinearColor(0.3f, 1.f, 0.4f), 1.5f, LayerId + 5);
		}
		return LayerId + 6;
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

UTextBlock* UFCWeaponEditorWidget::MakeText(const FString& S, int32 Size, const FLinearColor& C)
{
	UTextBlock* T = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	T->SetText(FText::FromString(S));
	T->SetFont(FCoreStyle::GetDefaultFontStyle("Regular", Size));
	T->SetColorAndOpacity(FSlateColor(C));
	return T;
}

UButton* UFCWeaponEditorWidget::MakeBtn(const TCHAR* Label, UTextBlock** OutText)
{
	UButton* B = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	B->SetBackgroundColor(FLinearColor(0.35f, 0.35f, 0.38f, 1.f));
	UTextBlock* T = MakeText(Label, 13, ColText);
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
	Dim->SetBrush(Solid); Dim->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.5f));
	if (UCanvasPanelSlot* S = Root->AddChildToCanvas(Dim)) { S->SetAnchors(FAnchors(0, 0, 1, 1)); S->SetOffsets(FMargin(0)); }

	UBorder* Panel = WT->ConstructWidget<UBorder>(UBorder::StaticClass());
	Panel->SetBrush(Solid); Panel->SetBrushColor(FLinearColor(0.06f, 0.06f, 0.06f, 0.95f));
	Panel->SetPadding(FMargin(14.f));
	if (UCanvasPanelSlot* S = Root->AddChildToCanvas(Panel)) { S->SetAnchors(FAnchors(0.5f, 0.5f)); S->SetAlignment(FVector2D(0.5f, 0.5f)); S->SetAutoSize(true); S->SetPosition(FVector2D::ZeroVector); }

	UVerticalBox* Main = WT->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Panel->SetContent(Main);
	Main->AddChildToVerticalBox(MakeText(TEXT("EDITING ROOM   (Tab/Esc: close without applying)   LMB paint  RMB erase  Ctrl+Z undo"), 15, ColText));

	UHorizontalBox* Cols = WT->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* S = Main->AddChildToVerticalBox(Cols)) S->SetPadding(FMargin(0, 8, 0, 0));

	// Left column: brushes, grid, tools
	UVerticalBox* Left = WT->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Cols->AddChildToHorizontalBox(Left);
	UHorizontalBox* BrushRow = WT->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Left->AddChildToVerticalBox(BrushRow);

#define FC_ADD_BTN(Box, Label, Func, Var) { UButton* B_ = MakeBtn(TEXT(Label)); B_->OnClicked.AddDynamic(this, &UFCWeaponEditorWidget::Func); if (UHorizontalBoxSlot* S_ = Box->AddChildToHorizontalBox(B_)) S_->SetPadding(FMargin(2)); Var; }
	BrushBtns.SetNum(5);
	FC_ADD_BTN(BrushRow, "White", OnWhite, BrushBtns[1] = B_);
	FC_ADD_BTN(BrushRow, "Gray", OnGray, BrushBtns[2] = B_);
	FC_ADD_BTN(BrushRow, "Black", OnBlack, BrushBtns[3] = B_);
	FC_ADD_BTN(BrushRow, "Eraser", OnEraser, BrushBtns[0] = B_);
	FC_ADD_BTN(BrushRow, "Handle", OnHandle, BrushBtns[4] = B_);

	USizeBox* GridBox = WT->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	GridBox->SetWidthOverride(N * CellPx); GridBox->SetHeightOverride(N * CellPx);
	UFCWeaponGridWidget* Grid = WT->ConstructWidget<UFCWeaponGridWidget>(UFCWeaponGridWidget::StaticClass());
	Grid->Editor = this;
	GridBox->SetContent(Grid);
	if (UVerticalBoxSlot* S = Left->AddChildToVerticalBox(GridBox)) S->SetPadding(FMargin(2, 6, 2, 6));

	UHorizontalBox* ToolRow = WT->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Left->AddChildToVerticalBox(ToolRow);
	FC_ADD_BTN(ToolRow, "Undo", OnUndo, (void)0);
	FC_ADD_BTN(ToolRow, "Clear", OnClear, (void)0);
	FC_ADD_BTN(ToolRow, "Heatmap", OnHeat, HeatBtn = B_);

	// Right column: stats, constraints, presets
	UVerticalBox* Right = WT->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	USizeBox* RBox = WT->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	RBox->SetWidthOverride(330.f);
	RBox->SetContent(Right);
	if (UHorizontalBoxSlot* S = Cols->AddChildToHorizontalBox(RBox)) S->SetPadding(FMargin(16, 0, 0, 0));

	StatsText = MakeText(TEXT(""), 13, ColText);
	Right->AddChildToVerticalBox(StatsText);
	LegendText = MakeText(TEXT(""), 12, ColDim);
	if (UVerticalBoxSlot* S = Right->AddChildToVerticalBox(LegendText)) S->SetPadding(FMargin(0, 6, 0, 0));
	ConstraintText = MakeText(TEXT(""), 13, ColDim);
	ConstraintText->SetAutoWrapText(true);
	if (UVerticalBoxSlot* S = Right->AddChildToVerticalBox(ConstraintText)) S->SetPadding(FMargin(0, 8, 0, 8));

	Right->AddChildToVerticalBox(MakeText(TEXT("Presets"), 13, ColDim));
	UHorizontalBox* SlotRow = WT->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Right->AddChildToVerticalBox(SlotRow);
	SlotBtns.SetNum(5);
	FC_ADD_BTN(SlotRow, "Slot 1", OnSlot1, SlotBtns[0] = B_);
	FC_ADD_BTN(SlotRow, "Slot 2", OnSlot2, SlotBtns[1] = B_);
	FC_ADD_BTN(SlotRow, "Slot 3", OnSlot3, SlotBtns[2] = B_);
	FC_ADD_BTN(SlotRow, "Slot 4", OnSlot4, SlotBtns[3] = B_);
	FC_ADD_BTN(SlotRow, "Slot 5", OnSlot5, SlotBtns[4] = B_);
	UHorizontalBox* ActRow = WT->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Right->AddChildToVerticalBox(ActRow);
	FC_ADD_BTN(ActRow, "Save", OnSave, (void)0);
	FC_ADD_BTN(ActRow, "Load", OnLoad, (void)0);
	FC_ADD_BTN(ActRow, "Apply", OnApply, ApplyBtn = B_);
	FC_ADD_BTN(ActRow, "Close", OnClose, (void)0);
#undef FC_ADD_BTN
}

void UFCWeaponEditorWidget::OpenFor(AFCPencilCharacter* P)
{
	Pawn = P;
	NoticeStr.Reset();
	UndoStack.Reset();
	Brush = 1; bHeat = false;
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
			switch (Rows[r][c]) { case 'w': V = 1; break; case 'g': V = 2; break; case 'b': V = 3; break; case 'H': V = 2; Handle = FIntPoint(R0 + r, C0 + c); break; default: break; }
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
			else if (V == 1) Ch = 'w'; else if (V == 2) Ch = 'g'; else if (V == 3) Ch = 'b';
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
	if (V <= 0) { Cells[Y * N + X] = 0; if (bIsHandle) Handle = FIntPoint(-1, -1); }
	else if (V >= 4) { Cells[Y * N + X] = 2; Handle = FIntPoint(Y, X); }  // previous handle cell stays as a gray dot
	else if (!bIsHandle) Cells[Y * N + X] = (uint8)V;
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
	if (Disconnected > 0) { Reason = FString::Printf(TEXT("%d dot(s) not connected to the handle (red X)."), Disconnected); return false; }
	if (Dots > MaxDots) { Reason = FString::Printf(TEXT("Too many dots: %d / %d."), Dots, MaxDots); return false; }
	if (TotalMass > MaxWeight + 0.001f) { Reason = FString::Printf(TEXT("Too heavy: %.1f / %.1f kg."), TotalMass, MaxWeight); return false; }
	return true;
}

void UFCWeaponEditorWidget::Recompute()
{
	// Counts + connectivity (4-neighbourhood flood fill from the handle).
	Dots = 0; Disconnected = 0;
	Reach.Init(0, N * N);
	for (uint8 V : Cells) if (V) ++Dots;
	if (Handle.X >= 0 && Cells[Handle.X * N + Handle.Y])
	{
		TArray<FIntPoint> Stack; Stack.Add(Handle); Reach[Handle.X * N + Handle.Y] = 1;
		while (Stack.Num())
		{
			const FIntPoint P = Stack.Pop();
			static const FIntPoint D[4] = { {1, 0}, {-1, 0}, {0, 1}, {0, -1} };
			for (const FIntPoint& d : D)
			{
				const int32 r = P.X + d.X, c = P.Y + d.Y;
				if (r < 0 || c < 0 || r >= N || c >= N || !Cells[r * N + c] || Reach[r * N + c]) continue;
				Reach[r * N + c] = 1; Stack.Add(FIntPoint(r, c));
			}
		}
	}
	for (int32 i = 0; i < N * N; ++i) if (Cells[i] && !Reach[i]) ++Disconnected;

	// Physics via the same code as the in-game weapon.
	FFCWeaponProps P;
	bHasStats = Handle.X >= 0 && Dots > 0 && AFCDotWeapon::ComputeProps(GridToRows(), P);
	TotalMass = 0.f;
	for (uint8 V : Cells) TotalMass += AFCDotWeapon::CellMassTable[V];
	HeatT.Init(0.f, N * N);
	FString Legend;
	if (bHasStats)
	{
		FVector2D Sum = FVector2D::ZeroVector;
		for (int32 y = 0; y < N; ++y) for (int32 x = 0; x < N; ++x) { const float m = AFCDotWeapon::CellMassTable[Cells[y * N + x]]; Sum += FVector2D(x + 0.5f, y + 0.5f) * m; }
		COMCell = TotalMass > 0.f ? Sum / TotalMass : FVector2D::ZeroVector;

		const AFCPencilCharacter* PC = Pawn.Get();
		const UFCSwingComponent* Sw = PC && PC->Swing ? PC->Swing.Get() : GetDefault<UFCSwingComponent>();
		const FFCSwingPlan Plan = Sw->PlanFrontSwing(P.Inertia, P.Reach);
		StatsStr = FString::Printf(TEXT("Dots %d / %d\nMass %.1f / %.1f kg\nCentre of mass (%.2f, %.2f) m from handle\nInertia I %.2f kg m2\nReach R %.2f m\nLight->heavy t %.2f\nSwing: anticipation %.3f  strike %.3f  hold %.3f  recover %.3f s\nPeak omega %.1f rad/s   peak tip speed %.1f m/s"),
			Dots, MaxDots, P.Mass, MaxWeight, P.COM.X, P.COM.Y, P.Inertia, P.Reach, Plan.T, Plan.Antic, Plan.Strike, Plan.Hold, Plan.Recover, Plan.PeakOmega, Plan.PeakTip);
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
			Legend = FString::Printf(TEXT("Heatmap (nominal front swing): blue %.1f  ->  yellow  ->  red %.1f damage"), Mn, Mx);
		}
	}
	else
	{
		StatsStr = FString::Printf(TEXT("Dots %d / %d\nMass %.1f / %.1f kg\n(place a handle for full stats)"), Dots, MaxDots, TotalMass, MaxWeight);
	}

	FString Reason;
	const bool bOk = Validate(Reason);
	ConstraintStr = bOk ? TEXT("OK - ready to apply.") : TEXT("Cannot apply: ") + Reason;
	if (NoticeStr.Len()) ConstraintStr += TEXT("\n") + NoticeStr;

	if (StatsText) StatsText->SetText(FText::FromString(StatsStr));
	if (LegendText) LegendText->SetText(FText::FromString(Legend));
	if (ConstraintText)
	{
		ConstraintText->SetText(FText::FromString(ConstraintStr));
		ConstraintText->SetColorAndOpacity(FSlateColor(bOk ? ColDim : ColAccent));
	}
	if (ApplyBtn) { ApplyBtn->SetIsEnabled(bOk); }
	for (int32 i = 0; i < BrushBtns.Num(); ++i) if (BrushBtns[i]) BrushBtns[i]->SetBackgroundColor(i == Brush ? FLinearColor(0.9f, 0.5f, 0.1f) : FLinearColor(0.35f, 0.35f, 0.38f));
	for (int32 i = 0; i < SlotBtns.Num(); ++i) if (SlotBtns[i]) SlotBtns[i]->SetBackgroundColor(i == ActiveSlot ? FLinearColor(0.9f, 0.5f, 0.1f) : FLinearColor(0.35f, 0.35f, 0.38f));
	if (HeatBtn) HeatBtn->SetBackgroundColor(bHeat ? FLinearColor(0.9f, 0.5f, 0.1f) : FLinearColor(0.35f, 0.35f, 0.38f));
}

bool UFCWeaponEditorWidget::EditorApply()
{
	Recompute();
	FString Reason;
	if (!Validate(Reason)) { UE_LOG(LogTemp, Log, TEXT("FC editor: apply refused: %s"), *Reason); return false; }
	AFCPencilCharacter* P = Pawn.Get();
	if (!P) return false;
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
