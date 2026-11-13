#include "FCHUDWidget.h"
#include "FCUIStyle.h"
#include "FCUIPaint.h"
#include "FCPencilCharacter.h"
#include "FCNekormancerProp.h"
#include "FCSound.h"
#include "FCTelegraph.h"  // [H6]
#include "Engine/Texture2D.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/SlateBrush.h"

bool GFCDebugText = false;
static TWeakObjectPtr<UFCHUDWidget> GHudInstance;
static bool GTransInPending = false;
static float GTransInIris = 0.6f;

using namespace FCUI;

using FCUI::FPainter;
using FCUI::EaseOut;
using FCUI::EaseIn;

// ------------------------------------------------------------------ rehearsal / cut / scene-select cards
namespace
{
// Ink-black full-screen cover with a circular hole of radius R at C (R <= 0: fully closed). Bands are spaced by angle so the rim stays smooth at the poles.
void PaintIris(FPainter& P, const FVector2f& Sz, const FVector2f& C, float R)
{
	const FLinearColor Ink(ColLine.R, ColLine.G, ColLine.B, 1.f);
	if (R <= 0.5f) { P.Box(0, 0, Sz.X, Sz.Y, Ink); return; }
	const float Top = C.Y - R, Bot = C.Y + R;
	if (Top > 0.f) P.Box(0, 0, Sz.X, Top, Ink);
	if (Bot < Sz.Y) P.Box(0, Bot, Sz.X, Sz.Y - Bot, Ink);
	const int32 N = 120;
	for (int32 i = 0; i < N; ++i)
	{
		const float Y0 = C.Y - R * FMath::Cos(PI * i / N), Y1 = C.Y - R * FMath::Cos(PI * (i + 1) / N);
		if (Y1 < 0.f || Y0 > Sz.Y) continue;
		const float Dy = (Y0 + Y1) * 0.5f - C.Y;
		const float Hw = FMath::Sqrt(FMath::Max(0.f, R * R - Dy * Dy));
		const float Yt = FMath::Max(0.f, Y0), H = FMath::Min(Sz.Y, Y1 + 0.75f) - Yt;
		if (H <= 0.f) continue;
		if (C.X - Hw > 0.f) P.Box(0, Yt, FMath::Min(Sz.X, C.X - Hw), H, Ink);
		if (C.X + Hw < Sz.X) P.Box(FMath::Max(0.f, C.X + Hw), Yt, Sz.X - FMath::Max(0.f, C.X + Hw), H, Ink);
	}
}

// Clapperboard slate centred on screen. Sa = seconds since the slate started: the arm starts open and snaps shut at 0.16 s, then the board jolts.
void PaintSlate(FPainter& P, const FGeometry& G, FSlateWindowElementList& Out, const FVector2f& Sz, float Sa, const FString& L1, const FString& L2, const FString& L3)
{
	const float BW = 520.f, BH = 300.f, ArmH = 54.f;
	const float Pop = EaseOut(Sa / 0.12f);
	const float Jolt = (Sa > 0.16f && Sa < 0.26f) ? (1.f - (Sa - 0.16f) / 0.10f) * 5.f * ((int32)(Sa * 120.f) % 2 ? 1.f : -1.f) : 0.f;
	const float BX = (Sz.X - BW) * 0.5f + Jolt * 0.4f, BY = (Sz.Y - BH) * 0.5f + 30.f + Jolt + (1.f - Pop) * 40.f;
	const float Open = 26.f * (1.f - EaseIn(Sa / 0.16f));
	P.Box(BX + 8, BY + 10, BW, BH, WithA(FLinearColor::Black, 0.35f));
	P.Box(BX, BY, BW, BH, ColBg);
	P.Frame(BX, BY, BW, BH, 4.f, ColGrayDk);
	P.Line(FVector2f(BX + 16, BY + 100), FVector2f(BX + BW - 16, BY + 100), ColGrayLt, 2.f);
	P.Line(FVector2f(BX + 16, BY + 196), FVector2f(BX + BW - 16, BY + 196), ColGrayLt, 2.f);
	P.Text(L1, Font(EFont::Title, 68, 0), FVector2f(BX + 28, BY + 12), ColLine, FVector2f(0.f, 0.f));
	P.Text(L2, Font(EFont::Title, 68, 0), FVector2f(BX + 28, BY + 108), ColLine, FVector2f(0.f, 0.f));
	P.Text(L3, Font(EFont::Body, 36, 0), FVector2f(BX + 28, BY + 218), ColGrayLt, FVector2f(0.f, 0.f));
	const FSlateRenderTransform RT = FSlateRenderTransform(FQuat2D(FMath::DegreesToRadians(-Open)));
	const FGeometry Arm = G.MakeChild(FVector2f(BW, ArmH), FSlateLayoutTransform(FVector2f(BX, BY - ArmH - 3.f)), RT, FVector2f(0.f, 1.f));
	FPainter AP{ Arm, Out, P.Layer };
	AP.Box(0, 0, BW, ArmH, ColLine);
	const int32 Stripes = 8;
	for (int32 s = 0; s < Stripes; s += 2) AP.Box(s * BW / Stripes, 0, BW / Stripes, ArmH, ColBg);
	AP.Frame(0, 0, BW, ArmH, 3.f, ColGrayLt);
	P.Layer = AP.Layer;
}

void DrawCheck(FPainter& P, float x, float y, float s, const FLinearColor& C)
{
	TArray<FVector2f> Pts; Pts.Add(FVector2f(x, y + s * 0.55f)); Pts.Add(FVector2f(x + s * 0.38f, y + s * 0.95f)); Pts.Add(FVector2f(x + s, y));
	P.Polyline(Pts, C, 3.f);
}

void PaperCard(FPainter& P, float x, float y, float w, float h, float A)
{
	P.Box(x + 5, y + 6, w, h, WithA(ColLine, 0.25f * A));
	P.Box(x, y, w, h, WithA(ColBg, 0.95f * A));
	P.Frame(x, y, w, h, 3.f, WithA(ColLine, A));
	P.Frame(x + 6, y + 6, w - 12, h - 12, 1.f, WithA(ColGrayLt, A));
}

void KeyLine(FPainter& P, float CX, float Y, const FString& Key, const FString& Label, int32 Size)
{
	const FSlateFontInfo F = Font(EFont::Body, Size, 0);
	const FVector2f KS = FPainter::Measure(Key, F), LS = FPainter::Measure(Label, F);
	const float Gap = 14.f, X0 = CX - (KS.X + Gap + LS.X) * 0.5f;
	P.Text(Key, F, FVector2f(X0, Y), ColAccent, FVector2f(0.f, 0.f));
	P.Text(Label, F, FVector2f(X0 + KS.X + Gap, Y), ColLine, FVector2f(0.f, 0.f));
}

void PaintFlowCards(FPainter& P, const FVector2f& Sz, AFCPencilCharacter* Pl, double Now)
{
	const FString Dot = FString::Chr(0x00B7), Dash = FString::Chr(0x2014);
	const EFCFlow Flow = Pl->GetFlow();

	if (Flow == EFCFlow::Rehearsal)
	{
		const int32 Step = FMath::Clamp(Pl->GetRehearsalStep(), 0, 5);
		const FString Prompts[6] = {
			FString(TEXT("A/D move ")) + Dot + TEXT(" Space jump"),
			FString(TEXT("LMB swing ")) + Dash + TEXT(" hit a dummy"),
			TEXT("Hold LMB to charge, release to slam"),
			FString(TEXT("RMB parry ")) + Dash + TEXT(" parry dummy B when the ring closes"),
			FString(TEXT("TAB ")) + Dash + TEXT(" Editing Room: change your weapon, Apply"),
			FString(TEXT("Walk right ")) + Dash + TEXT(" Scene 1 begins") };
		static const TCHAR* Labels[6] = { TEXT("Move / jump"), TEXT("Swing"), TEXT("Charged slam"), TEXT("Parry"), TEXT("Editing Room"), TEXT("Enter Scene 1") };
		const float W = FMath::Min(Sz.X * 0.6f, 720.f), H = 188.f, X = (Sz.X - W) * 0.5f, Y = 18.f;
		PaperCard(P, X, Y, W, H, 1.f);
		P.Text(FString::Printf(TEXT("SCENE 0 %s REHEARSAL   STEP %d/6"), *Dot, Step + 1), Font(EFont::Pixel, 14, 0), FVector2f(X + 20.f, Y + 14.f), ColGrayLt, FVector2f(0.f, 0.f));
		const FSlateFontInfo PF = Font(EFont::Body, 28, 0);
		const float PW = FPainter::Measure(Prompts[Step], PF).X;
		P.Text(Prompts[Step], PF, FVector2f(X + W * 0.5f, Y + 36.f), ColLine, FVector2f(0.5f, 0.f), 0.f, FMath::Min(1.f, (W - 40.f) / FMath::Max(1.f, PW)));
		P.Line(FVector2f(X + 20.f, Y + 82.f), FVector2f(X + W - 20.f, Y + 82.f), ColGrayLt, 1.f);
		for (int32 i = 0; i < 6; ++i)
		{
			const int32 Col = i / 3, Row = i % 3;
			const float cx = X + 28.f + Col * (W * 0.5f), cy = Y + 92.f + Row * 26.f;
			const bool bDone = Pl->IsRehearsalStepDone(i) || i < Step;
			P.Frame(cx, cy + 2.f, 18.f, 18.f, 2.f, i == Step ? ColAccent : ColLine);
			if (bDone) DrawCheck(P, cx + 3.f, cy + 5.f, 14.f, ColLine);
			P.Text(Labels[i], Font(EFont::Body, 20, 0), FVector2f(cx + 28.f, cy), bDone ? ColGrayLt : ColLine, FVector2f(0.f, 0.f));
		}
		const FString Foot = Step == 4 ? FString(TEXT("Enter: skip this step    Backspace: skip tutorial")) : FString(TEXT("Backspace: skip tutorial"));
		P.Text(Foot, Font(EFont::Pixel, 12, 0), FVector2f(X + W - 20.f, Y + H - 24.f), ColGrayLt, FVector2f(1.f, 0.f));
	}

	if (Flow == EFCFlow::Cut && Pl->IsCutChoiceReady())
	{
		const float W = 560.f, H = 230.f, X = (Sz.X - W) * 0.5f, Y = (Sz.Y - H) * 0.5f;
		P.Box(0, 0, Sz.X, Sz.Y, WithA(ColLine, 0.35f));
		PaperCard(P, X, Y, W, H, 1.f);
		P.Text(FString::Printf(TEXT("CUT! %s TAKE %d"), *Dash, Pl->GetTakeNumber()), Font(EFont::Title, 54, 0), FVector2f(Sz.X * 0.5f, Y + 22.f), ColAccent, FVector2f(0.5f, 0.f));
		P.Line(FVector2f(X + 30.f, Y + 96.f), FVector2f(X + W - 30.f, Y + 96.f), ColGrayLt, 1.f);
		KeyLine(P, Sz.X * 0.5f, Y + 112.f, TEXT("[R]"), FString::Printf(TEXT("Take %d (retry)"), Pl->GetTakeNumber() + 1), 32);
		KeyLine(P, Sz.X * 0.5f, Y + 160.f, TEXT("[E]"), TEXT("Editing Room, then retry"), 32);
	}

	if (Flow == EFCFlow::SceneSelect)
	{
		const float W = FMath::Min(Sz.X * 0.72f, 860.f), RowH = 74.f, Top = 84.f, H = Top + 4 * RowH + 62.f;
		const float X = (Sz.X - W) * 0.5f, Y = (Sz.Y - H) * 0.5f;
		P.Box(0, 0, Sz.X, Sz.Y, WithA(ColBg, 0.82f));
		P.Box(X, Y, W, H, ColLine);                                   // film strip body
		for (int32 s = 0; s < (int32)(H / 26.f); ++s)                 // sprocket holes, both edges
		{
			P.Box(X + 8.f, Y + 10.f + s * 26.f, 14.f, 14.f, ColBg);
			P.Box(X + W - 22.f, Y + 10.f + s * 26.f, 14.f, 14.f, ColBg);
		}
		P.Text(TEXT("SCENE SELECT"), Font(EFont::Title, 48, 0), FVector2f(Sz.X * 0.5f, Y + 12.f), ColBg, FVector2f(0.5f, 0.f));
		const int32 Best = Pl->GetBestTake(), Best2 = Pl->GetBestTake2();
		const bool bS2 = Pl->IsScene2Unlocked();
		struct FRow { FString Label, Suffix; bool bCheck, bLocked; const TCHAR* Key; };
		const FRow Rows[4] = {
			{ FString(TEXT("Scene 0 ")) + Dot + TEXT(" Rehearsal"), FString(), true, false, TEXT("[0]") },
			{ FString(TEXT("Scene 1 ")) + Dot + TEXT(" Nekormancer"), Best > 0 ? FString::Printf(TEXT("(best take: %d)"), Best) : FString(), Best > 0, false, TEXT("[1]") },
			bS2 ? FRow{ FString(TEXT("Scene 2 ")) + Dot + TEXT(" Malttugi"), Best2 > 0 ? FString::Printf(TEXT("(best take: %d)"), Best2) : FString(), Pl->IsScene2Cleared(), false, TEXT("[2]") }
				: FRow{ FString(TEXT("Scene 2 ")) + Dot + TEXT(" ??? (clear Scene 1)"), FString(), false, true, TEXT("") },
			{ FString(TEXT("Director's Cut ")) + Dot + TEXT(" locked"), FString(), false, true, TEXT("") } };
		for (int32 i = 0; i < 4; ++i)
		{
			const float fx = X + 40.f, fy = Y + Top + i * RowH + 5.f, fw = W - 80.f, fh = RowH - 10.f;
			const FRow& R = Rows[i];
			P.Box(fx, fy, fw, fh, R.bLocked ? WithA(ColGrayDk, 0.75f) : ColBg);
			const FLinearColor TC = R.bLocked ? ColGrayLt : ColLine;
			const FSlateFontInfo F = Font(EFont::Body, 30, 0);
			float tx = fx + 20.f;
			if (!R.bLocked) P.Text(R.Key, F, FVector2f(tx, fy + 12.f), ColAccent, FVector2f(0.f, 0.f));
			tx += 58.f;

			P.Text(R.Label, F, FVector2f(tx, fy + 12.f), TC, FVector2f(0.f, 0.f));
			tx += FPainter::Measure(R.Label, F).X + 12.f;
			if (R.bCheck) { DrawCheck(P, tx, fy + 16.f, 24.f, ColLine); tx += 36.f; }
			if (!R.Suffix.IsEmpty()) P.Text(R.Suffix, F, FVector2f(tx, fy + 12.f), ColGrayLt, FVector2f(0.f, 0.f));
		}
		P.Text(bS2 ? TEXT("PRESS 0, 1 OR 2") : TEXT("PRESS 0 OR 1"), Font(EFont::Pixel, 16, 0), FVector2f(Sz.X * 0.5f, Y + H - 38.f), ColBg, FVector2f(0.5f, 0.f));
	}
}
}

// ------------------------------------------------------------------ lifecycle / statics
bool UFCHUDWidget::Initialize()
{
	const bool bRes = Super::Initialize();
	if (!WidgetTree) WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"), RF_Transient);
	if (!WidgetTree->RootWidget) WidgetTree->RootWidget = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
	SetVisibility(ESlateVisibility::HitTestInvisible);
	for (double& T : HPLostTime) T = -1000.0;
	for (double& T : FrameLostTime) T = -1000.0;
	GHudInstance = this;
	if (GTransInPending) { GTransInPending = false; TransState = ETrans::In; TransStart = -1.0; TransIris = GTransInIris; }  // iris-open requested before the HUD existed
	return bRes;
}

UFCHUDWidget* UFCHUDWidget::Get() { return GHudInstance.Get(); }

void UFCHUDWidget::NotifyTransitionOut(const FString& SceneLine, const FString& TakeLine, const FString& SubLine, float IrisTime, float SlateTime)
{
	UFCHUDWidget* H = Get();
	if (!H || H->TransState == ETrans::Out || H->TransState == ETrans::Slate) return;
	H->TransL1 = SceneLine; H->TransL2 = TakeLine; H->TransL3 = SubLine;
	H->TransIris = FMath::Max(0.05f, IrisTime); H->TransSlate = FMath::Max(0.05f, SlateTime);
	H->TransState = ETrans::Out; H->TransStart = FPlatformTime::Seconds();
	H->bTransOutDone = false; H->bTransSlateSfx = false; H->TransCenter = FVector2f(-1.f, -1.f);
	FFCSound::PlayOne2D(H, TEXT("sfx_curtain"), 0.7f, 1.2f);
}

void UFCHUDWidget::NotifyTransitionIn(float IrisTime)
{
	if (UFCHUDWidget* H = Get())
	{
		H->TransIris = FMath::Max(0.05f, IrisTime);
		H->TransState = ETrans::In; H->TransStart = -1.0; H->bTransOutDone = false; H->TransCenter = FVector2f(-1.f, -1.f);
	}
	else { GTransInPending = true; GTransInIris = IrisTime; }
}

FString UFCHUDWidget::TransitionStateName()
{
	UFCHUDWidget* H = Get();
	if (!H) return TEXT("None");
	H->AdvanceTransition(FPlatformTime::Seconds());
	switch (H->TransState) { case ETrans::Out: return TEXT("Out"); case ETrans::Slate: return TEXT("Slate"); case ETrans::In: return TEXT("In"); default: return TEXT("None"); }
}

bool UFCHUDWidget::IsTransitionOutDone()
{
	UFCHUDWidget* H = Get();
	if (!H) return true;
	H->AdvanceTransition(FPlatformTime::Seconds());
	return H->bTransOutDone;
}

void UFCHUDWidget::AdvanceTransition(double Now) const
{
	if (TransState == ETrans::In && TransStart < 0.0) TransStart = Now;  // begins at the first paint/poll after the level loaded
	const double Age = Now - TransStart;
	if (TransState == ETrans::In) { if (Age >= TransIris) TransState = ETrans::None; }
	else if (TransState == ETrans::Out)
	{
		if (Age >= TransIris)
		{
			TransState = ETrans::Slate;
			if (!bTransSlateSfx) { bTransSlateSfx = true; FFCSound::PlayOne2D(const_cast<UFCHUDWidget*>(this), TEXT("sfx_cards"), 1.f, 1.f); }
		}
	}
	if (TransState == ETrans::Slate && Now - TransStart >= TransIris + TransSlate) bTransOutDone = true;
}

void UFCHUDWidget::NotifyTake(int32 Take)
{
	if (UFCHUDWidget* H = Get())
	{
		H->TakeStart = FPlatformTime::Seconds(); H->bClapPlayed = false; H->TakeShown = Take;
		H->CutStart = H->WrapStart = -1000.0;
	}
}
void UFCHUDWidget::NotifyCut() { if (UFCHUDWidget* H = Get()) H->CutStart = FPlatformTime::Seconds(); }
void UFCHUDWidget::NotifyWrap() { if (UFCHUDWidget* H = Get()) H->WrapStart = FPlatformTime::Seconds(); }
void UFCHUDWidget::NotifyClearOverlays() { if (UFCHUDWidget* H = Get()) H->CutStart = H->WrapStart = H->TakeStart = -1000.0; }
void UFCHUDWidget::NotifyTitleCard(const FString& Title, const FString& Sub, float ScaleIn, float Hold)  // [StageShow]
{
	if (UFCHUDWidget* H = Get())
	{
		H->TitleText = Title; H->TitleSub = Sub; H->TitleScaleIn = FMath::Max(0.01f, ScaleIn); H->TitleHold = Hold;
		H->TitleStart = Title.IsEmpty() ? -1000.0 : FPlatformTime::Seconds();
	}
}
void UFCHUDWidget::NotifyEndingCard(bool bShow)
{
	if (UFCHUDWidget* H = Get())
	{
		H->EndingStart = bShow ? FPlatformTime::Seconds() : -1000.0;
		if (bShow) FFCSound::PlayOne2D(H, TEXT("sfx_curtain"), 0.6f, 0.9f);
	}
}
bool UFCHUDWidget::IsEndingCardShown() { const UFCHUDWidget* H = Get(); return H && H->EndingStart > 0.0; }
void UFCHUDWidget::NotifyBanner(const FString& Text) { if (UFCHUDWidget* H = Get()) { H->BannerText = Text; H->BannerStart = FPlatformTime::Seconds(); } }
// [H3]
void UFCHUDWidget::NotifyToast(const FString& Title, const FString& Sub)
{
	UFCHUDWidget* H = Get();
	if (!H) return;
	if (H->ToastQ.Num() == 0) H->ToastStart = FPlatformTime::Seconds();
	if (H->ToastQ.Num() < 8) H->ToastQ.Add(TPair<FString, FString>(Title, Sub));
}

void UFCHUDWidget::AddPop(const FPop& P)
{
	Pops[PopNext] = P; Pops[PopNext].bActive = true; Pops[PopNext].Start = FPlatformTime::Seconds();
	PopNext = (PopNext + 1) % PopCount;
}

void UFCHUDWidget::NotifyImpactFrame(const FVector& WorldPos)
{
	if (UFCHUDWidget* H = Get()) { H->ImpactFramesLeft = 2; H->ImpactWorld = WorldPos; }
}

// [parry FX] test aid: fc.FxTimeScale 0.1 stretches the spark burst 10x so it can be captured
static float GFCFxTimeScale = 1.f;
static FAutoConsoleVariableRef CVarFCFxTimeScale(TEXT("fc.FxTimeScale"), GFCFxTimeScale, TEXT("Time scale for HUD spark bursts (debug captures)."));

void UFCHUDWidget::NotifyParry(const FVector& WorldPos, const FVector& ContactPos)
{
	if (UFCHUDWidget* H = Get())
	{
		if (!ContactPos.IsZero())
		{
			static const TCHAR* Paths[3] = { TEXT("/Game/FinalCut/UI/FX/T_ParryFlash.T_ParryFlash"), TEXT("/Game/FinalCut/UI/FX/T_ParryRing.T_ParryRing"), TEXT("/Game/FinalCut/UI/FX/T_ParrySpark.T_ParrySpark") };
			for (int32 i = 0; i < 3; ++i)
				if (!H->FxTex[i]) { H->FxTex[i] = LoadObject<UTexture2D>(nullptr, Paths[i]); if (H->FxTex[i]) H->FxBrush[i].SetResourceObject(H->FxTex[i]); }
			FBurst& B = H->Bursts[H->BurstNext]; H->BurstNext = (H->BurstNext + 1) % BurstCount;
			B.bActive = true; B.World = ContactPos; B.Start = FPlatformTime::Seconds(); B.Seed = FMath::Rand();
		}
		FPop P; P.bPixel = false; P.World = WorldPos; P.Text = TEXT("PARRY!"); P.Col = ColCyan; P.Size = 54; P.Life = 0.9f; P.Rise = 70.f; P.Tilt = -6.f;
		H->AddPop(P);
	}
}

void UFCHUDWidget::NotifyDamage(const FVector& WorldPos, float Amount, int32 Stage)
{
	if (UFCHUDWidget* H = Get())
	{
		Stage = FMath::Clamp(Stage, 0, 2);
		FPop P; P.bPixel = true; P.World = WorldPos; P.Text = FString::Printf(TEXT("%.0f"), Amount);
		static const int32 Sizes[3] = { 18, 28, 42 };
		P.Size = Sizes[Stage];
		P.Col = Stage == 2 ? ColAccent : ColLine;
		P.Life = 0.9f + 0.25f * Stage; P.Rise = 55.f + 20.f * Stage;
		P.World += FVector(FMath::FRandRange(-15.f, 15.f), 0.f, 0.f);
		H->AddPop(P);
	}
}

void UFCHUDWidget::NotifyText(const FVector& WorldPos, const FString& Text, const FLinearColor& Col, float Life)
{
	if (UFCHUDWidget* H = Get())
	{
		FPop P; P.bPixel = true; P.World = WorldPos; P.Text = Text; P.Col = Col; P.Size = 22; P.Life = Life; P.Rise = 40.f;
		H->AddPop(P);
	}
}

int32 UFCHUDWidget::NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const int32 Max = Super::NativePaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);
	PaintAll(AllottedGeometry, OutDrawElements, FMath::Max(Max, LayerId) + 1);
	return FMath::Max(Max, LayerId) + 100000;
}

// ------------------------------------------------------------------ painting
void UFCHUDWidget::PaintAll(const FGeometry& G, FSlateWindowElementList& Out, int32 Layer) const
{
	FPainter P{ G, Out, Layer };
	const FVector2f Sz = G.GetLocalSize();
	const double Now = FPlatformTime::Seconds();
	const float Dt = (float)FMath::Clamp(Now - LastPaintTime, 0.0, 0.1);
	LastPaintTime = Now;
	AFCPencilCharacter* Pl = Pawn.Get();
	if (Sz.X < 10.f || Sz.Y < 10.f) return;

	// ---- CUT vignette (under the HUD) ----
	const float CutAge = (float)(Now - CutStart);
	const bool bCut = CutAge >= 0.f && CutAge < 0.7f;
	if (bCut)
	{
		const float V = FMath::Min(1.f, CutAge / 0.1f) * (1.f - EaseIn((CutAge - 0.58f) / 0.12f));
		const int32 Bands = 10;
		const float BT = Sz.Y * 0.035f;
		for (int32 i = 0; i < Bands; ++i)
		{
			const FLinearColor C(0.10f, 0.086f, 0.07f, 0.5f * V * (1.f - (float)i / Bands));
			P.Box(0, i * BT, Sz.X, BT, C);
			P.Box(0, Sz.Y - (i + 1) * BT, Sz.X, BT, C);
			P.Box(0, i * BT, BT, Sz.Y, C);
			P.Box(Sz.X - (i + 1) * BT, 0, BT, Sz.Y, C);
		}
	}

	// [H6] Boss danger zones (same numbers as the hit tests) + stagger meter, under the rest of the HUD. See FCTelegraph.cpp.
	if (GEngine && GEngine->GameViewport)
	{
		FVector2D VP6; GEngine->GameViewport->GetViewportSize(VP6);
		if (APlayerController* PC6 = GetOwningPlayer()) FFCTelegraph::Paint(P, Sz, VP6, PC6);
	}
	// [/H6]

	if (Pl)
	{
		// ---- Pencil HP, top-left ----
		const int32 MaxHP = FMath::Clamp(Pl->MaxPlayerHP, 1, 8), HP = FMath::Clamp(Pl->GetPlayerHP(), 0, MaxHP);
		if (LastHP < 0) LastHP = HP;
		if (HP < LastHP) { for (int32 i = HP; i < LastHP && i < 8; ++i) HPLostTime[i] = Now; }
		else if (HP > LastHP) { for (double& T : HPLostTime) T = -1000.0; }
		LastHP = HP;
		const float K = 1.35f;  // HUD scale
		const float X0 = 34.f * K, Y0 = 26.f * K, W = 14.f * K, Step = 26.f * K, FullBody = 46.f * K, ShortBody = 14.f * K, TipH = 12.f * K;
		const float BaseY = Y0 + (12.f + 6.f) * K + FullBody + TipH;
		for (int32 i = 0; i < MaxHP; ++i)
		{
			const float x = X0 + i * Step;
			const bool bLost = i >= HP;
			float Body = bLost ? ShortBody : FullBody;
			FLinearColor BodyCol = bLost ? ColGrayLt : ColLine;
			const FLinearColor TipCol = bLost ? ColGrayDk : ColGrayLt;
			const float Age = (float)(Now - HPLostTime[i]);
			if (bLost && Age < 0.35f)
			{
				const float t = EaseOut(Age / 0.35f);
				Body = FMath::Lerp(FullBody, ShortBody, t);
				BodyCol = FMath::Lerp(ColAccent, BodyCol, t);
			}
			const float Top = BaseY - TipH - Body;
			P.Box(x - 5, Top - 12 * K - 5, W + 10, Body + TipH + 21 * K + 8, WithA(ColBg, 0.92f));  // paper backing for legibility
			P.Frame(x - 5, Top - 12 * K - 5, W + 10, Body + TipH + 21 * K + 8, 2.f, WithA(ColLine, 0.8f));
			P.Box(x, Top - 12 * K, W, 6 * K, bLost ? ColGrayDk : ColAccent);          // eraser
			P.Box(x, Top - 6 * K, W, 6 * K, ColGrayLt);                               // ferrule
			P.Box(x, Top, W, Body, BodyCol);                                          // body
			P.Box(x + W * 0.5f - 1.f, Top, 2.f, Body, WithA(ColGrayDk, 0.9f));        // facet line
			for (int32 r = 0; r < 6; ++r)                                             // sharpened tip, points down
			{
				const float w = W * (1.f - r / 6.f);
				P.Box(x + (W - w) * 0.5f, BaseY - TipH + r * 2.f * K, w, 2.f * K, r >= 4 ? ColBg : TipCol);
			}
		}

		// ---- Boss film-strip HP, top-center ----
		AFCNekormancerProp* Boss = Pl->GetBoss();
		bool bBossShow = false;
		if (Boss)
		{
			const FVector D = Boss->GetBodyCenter() - Pl->GetActorLocation();
			bBossShow = FMath::Sqrt(D.X * D.X + D.Z * D.Z) <= 3500.f;
		}
		const bool bDead = Boss && Boss->IsDead();
		const float TargetA = (Boss && bBossShow && !bDead && !Boss->IsDormant()) ? 1.f : 0.f;
		BossAlpha = TargetA > BossAlpha ? FMath::Min(TargetA, BossAlpha + Dt * 4.f) : FMath::Max(TargetA, BossAlpha - Dt * (bDead ? 0.8f : 3.f));
		if (Boss)
		{
			const int32 Fill = FMath::Clamp(FMath::CeilToInt(BossFrames * Boss->GetBossHP() / FMath::Max(1.f, Boss->MaxHP)), 0, BossFrames);
			if (LastFill < 0) LastFill = Fill;
			if (Fill < LastFill) { for (int32 i = Fill; i < LastFill && i < BossFrames; ++i) FrameLostTime[i] = Now; }
			else if (Fill > LastFill) { for (double& T : FrameLostTime) T = -1000.0; }
			LastFill = Fill;
			if (BossAlpha > 0.01f)
			{
				const float A = BossAlpha;
				const float SW = FMath::Min(Sz.X * 0.55f, 864.f), FW = SW / BossFrames, SX = (Sz.X - SW) * 0.5f, SY = 112.f, SH = 51.f;
				{
					const FSlateFontInfo NF = Font(EFont::Title, 46, 0);
					const FString& BossName = Boss->Kit.DisplayName;
					const float NW = FPainter::Measure(BossName, NF).X + 70.f, NX = (Sz.X - NW) * 0.5f;
					P.Box(NX + 4, 18.f + 5, NW, 66.f, WithA(ColLine, 0.3f * A));
					P.Box(NX, 18.f, NW, 66.f, WithA(ColBg, 0.97f * A));
					P.Frame(NX, 18.f, NW, 66.f, 3.f, WithA(ColLine, A));
					P.Text(BossName, NF, FVector2f(Sz.X * 0.5f, 22.f), WithA(ColLine, A));
				}
				P.Box(SX - 5, SY - 5, SW + 10, SH + 10, WithA(ColBg, 0.92f * A));
				P.Frame(SX - 5, SY - 5, SW + 10, SH + 10, 2.f, WithA(ColLine, A));
				P.Box(SX, SY, SW, SH, WithA(ColGrayDk, A));
				for (int32 h = 0; h < BossFrames * 2; ++h)  // sprocket holes
				{
					const float hx = SX + h * (FW * 0.5f) + FW * 0.25f - 2.f;
					P.Box(hx, SY + 4, 5, 7, WithA(ColBg, A));
					P.Box(hx, SY + SH - 11, 5, 7, WithA(ColBg, A));
				}
				for (int32 i = 0; i < BossFrames; ++i)
				{
					const float fx = SX + i * FW + 1.5f, fy = SY + 15.f, fw = FW - 3.f, fh = SH - 30.f;
					if (i < Fill) P.Box(fx, fy, fw, fh, WithA(ColLine, A));
					else
					{
						P.Box(fx, fy, fw, fh, WithA(ColBg, 0.9f * A));
						const float la = (float)(Now - FrameLostTime[i]);
						if (la >= 0.f && la < 0.45f)
						{
							const float t = la / 0.45f;
							P.Box(fx, fy + t * 30.f, fw, fh, WithA(ColAccent, (1.f - t) * A));  // torn-out frame falls and fades
						}
					}
				}
				const float CutX = SX + (BossFrames / 2) * FW;
				P.Box(CutX - 1.5f, SY - 9, 3.f, SH + 18, WithA(ColAccent, A));
				P.Text(TEXT("PHASE 2"), Font(EFont::Pixel, 13, 1), FVector2f(CutX, SY + SH + 12), WithA(ColLine, A));  // marks the half-HP phase change
			}
		}

		// ---- Scene / take slate mini + REC, top-right ----
		{
			const FString S = Pl->GetFlow() == EFCFlow::Rehearsal ? FString(TEXT("SCENE 0 - REHEARSAL")) : FString::Printf(TEXT("SCENE %d - TAKE %d"), Pl->GetSceneNumber(), Pl->GetTakeNumber());
			const FSlateFontInfo F = Font(EFont::Pixel, 18, 1);
			const FVector2f TS = FPainter::Measure(S, F);
			const float BW = TS.X + 28.f, BH = 66.f, BX = Sz.X - BW - 24.f, BY = 20.f;
			P.Box(BX, BY, BW, BH, WithA(ColBg, 0.7f));
			P.Frame(BX, BY, BW, BH, 1.f, ColGrayLt);
			for (int32 s = 0; s < 8; ++s) P.Box(BX + s * (BW / 8.f), BY, BW / 16.f, 5.f, ColLine);  // clapper stripes
			P.Text(S, F, FVector2f(BX + BW - 14.f, BY + 14.f), ColLine, FVector2f(1.f, 0.f));
			if (FMath::Fmod(Now, 1.0) < 0.6)
				P.Dot(BX + BW - 14.f - 38.f, BY + 49.f, 13.f, ColAccent);
			P.Text(TEXT("REC"), Font(EFont::Pixel, 16, 1), FVector2f(BX + BW - 14.f, BY + 40.f), ColAccent, FVector2f(1.f, 0.f));
		}
	}

	// ---- Banner (PHASE 2 etc.) ----
	{
		const float Age = (float)(Now - BannerStart);
		if (Age >= 0.f && Age < 2.f && !BannerText.IsEmpty())
		{
			const float A = 1.f - EaseIn((Age - 1.5f) / 0.5f);
			P.Text(BannerText, Font(EFont::Title, 64, 2), FVector2f(Sz.X * 0.5f, 150.f), WithA(ColAccent, A), FVector2f(0.5f, 0.f), -3.f, Age < 0.1f ? FMath::Lerp(1.5f, 1.f, Age / 0.1f) : 1.f);
		}
	}

	// ---- [H3] Toast (challenge / unlock): paper card top-right, slide in, 2.4 s, then the next queued one ----
	if (ToastQ.Num())
	{
		float Age = (float)(Now - ToastStart);
		if (Age >= 2.4f) { ToastQ.RemoveAt(0); ToastStart = Now; Age = 0.f; }
		if (ToastQ.Num())
		{
			const float A = FMath::Min(1.f, Age / 0.12f) * (1.f - EaseIn((Age - 2.0f) / 0.4f));
			const float W = 430.f, Hh = 62.f, X = Sz.X - W - 24.f + (1.f - EaseOut(Age / 0.18f)) * 60.f, Y = 96.f;
			P.Box(X, Y, W, Hh, WithA(ColBg, 0.94f * A));
			P.Frame(X, Y, W, Hh, 2.f, WithA(ColLine, A));
			P.Box(X, Y, 6.f, Hh, WithA(ColAccent, A));
			P.Text(ToastQ[0].Key, Font(EFont::Title, 26, 0), FVector2f(X + 18.f, Y + 6.f), WithA(ColLine, A), FVector2f(0.f, 0.f));
			P.Text(ToastQ[0].Value, Font(EFont::Body, 17), FVector2f(X + 18.f, Y + 36.f), WithA(ColGrayLt, A), FVector2f(0.f, 0.f));
		}
	}

	// ---- [StageShow] Boss title card: stamp scale-in 1.3 -> 1.0 with a slight rotation, hold, fade ----
	{
		const float Age = (float)(Now - TitleStart);
		const float Total = TitleScaleIn + TitleHold + 0.4f;
		if (Age >= 0.f && Age < Total && !TitleText.IsEmpty())
		{
			const float In = FMath::Clamp(Age / TitleScaleIn, 0.f, 1.f);
			const float A = 1.f - EaseIn((Age - TitleScaleIn - TitleHold) / 0.4f);
			const float Sc = FMath::Lerp(1.3f, 1.f, EaseOut(In));
			const float Ang = FMath::Lerp(-7.f, -3.f, EaseOut(In));
			P.Box(0, Sz.Y * 0.34f, Sz.X, Sz.Y * 0.24f, WithA(ColBg, 0.85f * A * FMath::Min(1.f, Age / 0.05f)));
			P.Text(TitleText, Font(EFont::Title, 150, 3), FVector2f(Sz.X * 0.5f, Sz.Y * 0.43f), WithA(ColAccent, A), FVector2f(0.5f, 0.5f), Ang, Sc);
			P.Text(TitleSub, Font(EFont::Body, 40, 2), FVector2f(Sz.X * 0.5f, Sz.Y * 0.43f + 105.f * Sc), WithA(ColLine, A), FVector2f(0.5f, 0.5f), Ang * 0.5f, Sc);
		}
	}

	// ---- Pops: damage numbers, PARRY! ----
	if (GEngine && GEngine->GameViewport)
	{
		FVector2D VP; GEngine->GameViewport->GetViewportSize(VP);
		APlayerController* PC = GetOwningPlayer();
		if (PC && VP.X > 1.0 && VP.Y > 1.0)
			for (FPop& Pop : Pops)
			{
				if (!Pop.bActive) continue;
				const float Age = (float)(Now - Pop.Start);
				if (Age >= Pop.Life) { Pop.bActive = false; continue; }
				FVector2D Scr;
				if (!PC->ProjectWorldLocationToScreen(Pop.World, Scr, false)) continue;
				const FVector2f L((float)(Scr.X / VP.X) * Sz.X, (float)(Scr.Y / VP.Y) * Sz.Y);
				const float t = Age / Pop.Life;
				const float A = t < 0.6f ? 1.f : 1.f - (t - 0.6f) / 0.4f;
				const float Sc = Age < 0.12f ? FMath::Lerp(1.6f, 1.f, Age / 0.12f) : 1.f;
				P.Text(Pop.Text, Font(Pop.bPixel ? EFont::Pixel : EFont::Title, Pop.Size, 2), L - FVector2f(0.f, Pop.Rise * EaseOut(t)), WithA(Pop.Col, A), FVector2f(0.5f, 0.5f), Pop.Tilt, Sc);
			}
	}

	// ---- [parry FX] spark bursts: 4-point flash, expanding ring, 8 flying sparks (cyan-white, ~0.4 s) ----
	if (GEngine && GEngine->GameViewport)
	{
		FVector2D VP; GEngine->GameViewport->GetViewportSize(VP);
		APlayerController* PC = GetOwningPlayer();
		auto Img = [&](int32 Idx, FVector2f C, float Size, float Rad, const FLinearColor& Col)
		{
			if (!FxTex[Idx] || Col.A <= 0.f || Size <= 0.f) return;
			FSlateDrawElement::MakeRotatedBox(Out, ++P.Layer, G.ToPaintGeometry(FVector2f(Size, Size), FSlateLayoutTransform(C - FVector2f(Size, Size) * 0.5f)),
				&FxBrush[Idx], ESlateDrawEffect::None, Rad, FVector2f(Size, Size) * 0.5f, FSlateDrawElement::RelativeToElement, Col);
		};
		if (PC && VP.X > 1.0 && VP.Y > 1.0)
			for (FBurst& B : Bursts)
			{
				if (!B.bActive) continue;
				const float Age = (float)(Now - B.Start) * FMath::Max(0.01f, GFCFxTimeScale);
				if (Age >= 0.45f) { B.bActive = false; continue; }
				FVector2D Scr;
				if (!PC->ProjectWorldLocationToScreen(B.World, Scr, false)) continue;
				const FVector2f C((float)(Scr.X / VP.X) * Sz.X, (float)(Scr.Y / VP.Y) * Sz.Y);
				const float K = Sz.Y / 1080.f;
				const FLinearColor Cy(0.55f, 0.95f, 1.f, 1.f), Wh(1.f, 1.f, 1.f, 1.f);
				FRandomStream R(B.Seed);
				// ring: 50 -> 380 px, fades over 0.35 s
				const float tr = FMath::Clamp(Age / 0.35f, 0.f, 1.f);
				Img(1, C, FMath::Lerp(50.f, 380.f, EaseOut(tr)) * K, 0.f, WithA(Cy, 0.9f * (1.f - tr)));
				// sparks: fly out 0 -> ~170 px, shrink, fade over 0.4 s
				const float ts = FMath::Clamp(Age / 0.4f, 0.f, 1.f);
				for (int32 i = 0; i < 8; ++i)
				{
					const float Ang = (i + R.FRandRange(-0.35f, 0.35f)) * (2.f * PI / 8.f);
					const float Dist = R.FRandRange(130.f, 240.f) * EaseOut(ts) * K;
					Img(2, C + FVector2f(FMath::Cos(Ang), FMath::Sin(Ang)) * Dist, FMath::Lerp(96.f, 24.f, ts) * K, Ang, WithA(i % 2 ? Wh : Cy, 1.f - EaseIn(ts)));
				}
				// flash: big 4-point star, pops 1.4 -> 1.0 and fades in 0.22 s (45-degree twin for the first 0.1 s)
				const float tf = FMath::Clamp(Age / 0.22f, 0.f, 1.f);
				const float FS = 360.f * K * FMath::Lerp(1.4f, 1.f, EaseOut(tf));
				Img(0, C, FS, R.FRandRange(-0.15f, 0.15f), WithA(Wh, 1.f - tf));
				if (Age < 0.1f) Img(0, C, FS * 0.6f, PI * 0.25f, WithA(Cy, 1.f - Age / 0.1f));
			}
	}

	// ---- Take slate (clapperboard) ----
	{
		const float Age = (float)(Now - TakeStart);
		if (Age >= 0.f && Age < 0.8f)
		{
			if (!bClapPlayed && Age >= 0.3f) { bClapPlayed = true; FFCSound::PlayOne2D(const_cast<UFCHUDWidget*>(this), TEXT("hit_s_0"), 1.f, 1.6f); }
			const float Up = Age < 0.3f ? EaseOut(Age / 0.3f) : (Age > 0.6f ? 1.f - EaseIn((Age - 0.6f) / 0.2f) : 1.f);
			const float BW = 400.f, BH = 230.f, ArmH = 42.f;
			const float BX = (Sz.X - BW) * 0.5f;
			const float BYFinal = Sz.Y - BH - 90.f;
			const float BY = FMath::Lerp(Sz.Y + ArmH + 30.f, BYFinal, Up);
			const float Open = Age < 0.3f ? 24.f : Age < 0.36f ? 24.f * (1.f - (Age - 0.3f) / 0.06f) : 0.f;
			P.Box(BX - 4, BY - 4, BW + 8, BH + 8, WithA(ColBg, 0.8f));
			P.Box(BX, BY, BW, BH, ColGrayDk);
			P.Frame(BX, BY, BW, BH, 3.f, ColLine);
			P.Line(FVector2f(BX + 12, BY + 78), FVector2f(BX + BW - 12, BY + 78), ColGrayLt, 2.f);
			P.Line(FVector2f(BX + 12, BY + 150), FVector2f(BX + BW - 12, BY + 150), ColGrayLt, 2.f);
			const int32 SceneNo = Pl ? Pl->GetSceneNumber() : 1;
			const FString SlateBoss = (Pl && Pl->GetBoss()) ? Pl->GetBoss()->Kit.DisplayName : FString(TEXT("NEKORMANCER"));
			P.Text(FString::Printf(TEXT("SCENE %d"), SceneNo), Font(EFont::Title, 52, 1), FVector2f(BX + 22, BY + 8), ColLine, FVector2f(0.f, 0.f));
			P.Text(FString::Printf(TEXT("TAKE %d"), TakeShown), Font(EFont::Title, 52, 1), FVector2f(BX + 22, BY + 84), ColLine, FVector2f(0.f, 0.f));
			P.Text(SlateBoss, Font(EFont::Body, 30, 1), FVector2f(BX + 22, BY + 168), ColGrayLt, FVector2f(0.f, 0.f));
			// hinged clapper arm
			const FSlateRenderTransform RT = FSlateRenderTransform(FQuat2D(FMath::DegreesToRadians(-Open)));
			const FGeometry Arm = G.MakeChild(FVector2f(BW, ArmH), FSlateLayoutTransform(FVector2f(BX, BY - ArmH - 3.f)), RT, FVector2f(0.f, 1.f));
			FPainter AP{ Arm, Out, P.Layer };
			AP.Box(0, 0, BW, ArmH, ColLine);
			const int32 Stripes = 8;
			for (int32 s = 0; s < Stripes; s += 2) AP.Box(s * BW / Stripes, 0, BW / Stripes, ArmH, ColBg);
			AP.Frame(0, 0, BW, ArmH, 3.f, ColLine);
			P.Layer = AP.Layer;
		}
	}

	// ---- CUT! stamp ----
	if (bCut)
	{
		const float A = 1.f - EaseIn((CutAge - 0.58f) / 0.12f);
		const float Sc = CutAge < 0.12f ? FMath::Lerp(1.8f, 1.f, EaseOut(CutAge / 0.12f)) : 1.f;
		P.Text(TEXT("CUT!"), Font(EFont::Title, 200, 3), FVector2f(Sz.X * 0.5f, Sz.Y * 0.42f), WithA(ColAccent, A), FVector2f(0.5f, 0.5f), -9.f, Sc);
	}

	// ---- THAT'S A WRAP ----
	{
		const float Age = (float)(Now - WrapStart);
		const bool bSel = Pl && Pl->GetFlow() == EFCFlow::SceneSelect;
		if (Age >= 0.f && Age < 9.f && !bSel)
		{
			const float A = FMath::Min(1.f, Age / 0.3f) * (1.f - EaseIn((Age - 8.f) / 1.f));
			const float Sc = Age < 0.2f ? FMath::Lerp(1.5f, 1.f, EaseOut(Age / 0.2f)) : 1.f;
			P.Box(0, Sz.Y * 0.2f, Sz.X, Sz.Y * 0.24f, WithA(ColBg, 0.8f * A));
			P.Text(TEXT("THAT'S A WRAP!"), Font(EFont::Title, 140, 3), FVector2f(Sz.X * 0.5f, Sz.Y * 0.28f), WithA(ColLine, A), FVector2f(0.5f, 0.5f), -2.f, Sc);
			P.Text(FString::Printf(TEXT("Scene %d "), Pl ? Pl->GetSceneNumber() : 1) + FString::Chr(0x2014) + TEXT(" final cut"), Font(EFont::Body, 36, 2), FVector2f(Sz.X * 0.5f, Sz.Y * 0.28f + 100.f), WithA(ColGrayLt, A), FVector2f(0.5f, 0.5f));
		}
	}

	if (Pl) PaintFlowCards(P, Sz, Pl, Now);

	// ---- Scene 2 ending: full-screen paper card (fades in over the wrap) ----
	if (EndingStart > 0.0)
	{
		const float Age = (float)(Now - EndingStart);
		const float A = EaseOut(Age / 0.8f);
		const FString Dot = FString::Chr(0x00B7);
		P.Box(0, 0, Sz.X, Sz.Y, WithA(ColBg, A));
		// faint ruled lines + a margin rule: a sheet from the director's notebook
		for (float y = 90.f; y < Sz.Y; y += 46.f) P.Box(0, y, Sz.X, 1.f, WithA(ColGrayDk, 0.6f * A));
		P.Box(Sz.X * 0.08f, 0, 2.f, Sz.Y, WithA(ColAccent, 0.35f * A));
		const float W = FMath::Min(Sz.X * 0.78f, 1100.f), H = FMath::Min(Sz.Y * 0.7f, 560.f), X = (Sz.X - W) * 0.5f, Y = (Sz.Y - H) * 0.5f;
		const float Pop = Age < 0.25f ? FMath::Lerp(1.12f, 1.f, EaseOut(Age / 0.25f)) : 1.f;
		PaperCard(P, X, Y, W, H, A);
		const float CX = Sz.X * 0.5f;
		const FSlateFontInfo F1 = Font(EFont::Title, 64, 0), F2 = Font(EFont::Title, 120, 2);
		const FString L2 = TEXT("DIRECTOR'S CUT");
		const float Fit2 = 0.8f * FMath::Min(1.f, (W - 80.f) / FMath::Max(1.f, FPainter::Measure(L2, F2).X));  // Measure under-reports the rotated/outlined title
		P.Text(TEXT("THAT'S A WRAP ON"), F1, FVector2f(CX, Y + H * 0.13f), WithA(ColLine, A), FVector2f(0.5f, 0.f), -2.f, Pop);
		P.Text(L2, F2, FVector2f(CX, Y + H * 0.40f), WithA(ColAccent, A), FVector2f(0.5f, 0.5f), -3.f, Pop * Fit2);
		P.Line(FVector2f(X + 60.f, Y + H * 0.58f), FVector2f(X + W - 60.f, Y + H * 0.58f), WithA(ColGrayLt, A), 2.f);
		const float A2 = A * EaseOut((Age - 0.6f) / 0.6f);
		P.Text(FString(TEXT("a Pencilius picture  ")) + Dot + TEXT("  Scene 0 ") + Dot + TEXT(" Scene 1 ") + Dot + TEXT(" Scene 2"), Font(EFont::Body, 34, 0), FVector2f(CX, Y + H * 0.64f), WithA(ColLine, A2), FVector2f(0.5f, 0.f));
		P.Text(TEXT("thanks for watching"), Font(EFont::Body, 30, 0), FVector2f(CX, Y + H * 0.76f), WithA(ColGrayLt, A2), FVector2f(0.5f, 0.f));
		if (Age > 1.4f && FMath::Fmod(Now, 1.0) < 0.7)
			P.Text(TEXT("PRESS ENTER TO RETURN TO TITLE"), Font(EFont::Pixel, 16, 0), FVector2f(CX, Y + H - 40.f), WithA(ColAccent, A), FVector2f(0.5f, 0.f));
	}

	// ---- Impact frame: ink at 85% for one paint, then paper at 60% for the next ----
	if (ImpactFramesLeft > 0)
	{
		const bool bInk = ImpactFramesLeft >= 2;
		P.Box(0, 0, Sz.X, Sz.Y, bInk ? WithA(ColLine, 0.85f) : WithA(ColBg, 0.6f));
		--ImpactFramesLeft;
	}

	// ---- Map transition: ink iris onto the player, then a clapperboard slate (painted last: above everything) ----
	AdvanceTransition(Now);
	if (TransState != ETrans::None)
	{
		if (TransCenter.X < 0.f || TransState != ETrans::Slate)  // slate/closed: keep the last centre
		{
			FVector2f C(Sz.X * 0.5f, Sz.Y * 0.55f);
			APlayerController* PC = GetOwningPlayer();
			FVector2D VP(0.0, 0.0);
			if (GEngine && GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(VP);
			FVector2D Scr;
			if (Pl && PC && VP.X > 1.0 && VP.Y > 1.0 && PC->ProjectWorldLocationToScreen(Pl->GetActorLocation() + FVector(0, 0, 40.f), Scr, false)
				&& FMath::IsFinite(Scr.X) && FMath::IsFinite(Scr.Y))
				C = FVector2f((float)(Scr.X / VP.X) * Sz.X, (float)(Scr.Y / VP.Y) * Sz.Y);
			TransCenter = C;
		}
		const FVector2f C = TransCenter;
		const float Rmax = FMath::Sqrt(FMath::Max(FMath::Max(FMath::Square(C.X) + FMath::Square(C.Y), FMath::Square(Sz.X - C.X) + FMath::Square(C.Y)),
			FMath::Max(FMath::Square(C.X) + FMath::Square(Sz.Y - C.Y), FMath::Square(Sz.X - C.X) + FMath::Square(Sz.Y - C.Y)))) + 4.f;
		const float Age = (float)(Now - TransStart);
		float R = 0.f;
		if (TransState == ETrans::Out) R = Rmax * (1.f - EaseIn(Age / TransIris));       // closing: ease-in (slow start, snaps shut)
		else if (TransState == ETrans::In) R = Rmax * EaseOut(Age / TransIris);          // opening: ease-out
		PaintIris(P, Sz, C, R);
		if (TransState == ETrans::Slate)
			PaintSlate(P, G, Out, Sz, FMath::Max(0.f, Age - TransIris), TransL1, TransL2, TransL3);
	}
}
