#include "FCHUDWidget.h"
#include "FCUIStyle.h"
#include "FCPencilCharacter.h"
#include "FCNekormancerProp.h"
#include "FCSound.h"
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

using namespace FCUI;

namespace
{
	float EaseOut(float t) { t = FMath::Clamp(t, 0.f, 1.f); return 1.f - FMath::Cube(1.f - t); }
	float EaseIn(float t) { t = FMath::Clamp(t, 0.f, 1.f); return t * t; }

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
		static FVector2f Measure(const FString& S, const FSlateFontInfo& F)
		{
			if (!FSlateApplication::IsInitialized()) return FVector2f(S.Len() * F.Size * 0.5f, F.Size);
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
			const FSlateRenderTransform RT = Concatenate(FScale2D(Scale), FQuat2D(FMath::DegreesToRadians(AngleDeg)));
			const FGeometry Child = G.MakeChild(Sz, FSlateLayoutTransform(TL), RT, FVector2f(0.5f, 0.5f));
			FSlateDrawElement::MakeText(Out, ++Layer, Child.ToPaintGeometry(), S, F, ESlateDrawEffect::None, C);
		}
	};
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
	return bRes;
}

UFCHUDWidget* UFCHUDWidget::Get() { return GHudInstance.Get(); }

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
void UFCHUDWidget::NotifyBanner(const FString& Text) { if (UFCHUDWidget* H = Get()) { H->BannerText = Text; H->BannerStart = FPlatformTime::Seconds(); } }

void UFCHUDWidget::AddPop(const FPop& P)
{
	Pops[PopNext] = P; Pops[PopNext].bActive = true; Pops[PopNext].Start = FPlatformTime::Seconds();
	PopNext = (PopNext + 1) % PopCount;
}

void UFCHUDWidget::NotifyParry(const FVector& WorldPos)
{
	if (UFCHUDWidget* H = Get())
	{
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
			const FLinearColor C(0.f, 0.f, 0.f, 0.5f * V * (1.f - (float)i / Bands));
			P.Box(0, i * BT, Sz.X, BT, C);
			P.Box(0, Sz.Y - (i + 1) * BT, Sz.X, BT, C);
			P.Box(0, i * BT, BT, Sz.Y, C);
			P.Box(Sz.X - (i + 1) * BT, 0, BT, Sz.Y, C);
		}
	}

	if (Pl)
	{
		// ---- Pencil HP, top-left ----
		const int32 MaxHP = FMath::Clamp(Pl->MaxPlayerHP, 1, 8), HP = FMath::Clamp(Pl->GetPlayerHP(), 0, MaxHP);
		if (LastHP < 0) LastHP = HP;
		if (HP < LastHP) { for (int32 i = HP; i < LastHP && i < 8; ++i) HPLostTime[i] = Now; }
		else if (HP > LastHP) { for (double& T : HPLostTime) T = -1000.0; }
		LastHP = HP;
		const float X0 = 34.f, Y0 = 26.f, W = 14.f, Step = 26.f, FullBody = 46.f, ShortBody = 14.f, TipH = 12.f;
		const float BaseY = Y0 + 12.f + 6.f + FullBody + TipH;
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
			P.Box(x - 3, Top - 15, W + 6, Body + TipH + 21, WithA(ColBg, 0.55f));    // backing for legibility
			P.Box(x, Top - 12, W, 6, bLost ? ColGrayDk : ColGrayLt);                  // eraser
			P.Box(x, Top - 6, W, 6, ColGrayLt);                                       // ferrule
			P.Box(x, Top, W, Body, BodyCol);                                          // body
			P.Box(x + W * 0.5f - 1.f, Top, 2.f, Body, WithA(ColGrayDk, 0.9f));        // facet line
			for (int32 r = 0; r < 6; ++r)                                             // sharpened tip, points down
			{
				const float w = W * (1.f - r / 6.f);
				P.Box(x + (W - w) * 0.5f, BaseY - TipH + r * 2.f, w, 2.f, r >= 4 ? ColBg : TipCol);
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
		const float TargetA = (Boss && bBossShow && !bDead) ? 1.f : 0.f;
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
				const float SW = FMath::Min(Sz.X * 0.46f, 640.f), FW = SW / BossFrames, SX = (Sz.X - SW) * 0.5f, SY = 78.f, SH = 38.f;
				P.Text(TEXT("NEKORMANCER"), Font(EFont::Title, 34, 2), FVector2f(Sz.X * 0.5f, 22.f), WithA(ColLine, A));
				P.Box(SX - 4, SY - 4, SW + 8, SH + 8, WithA(ColBg, 0.6f * A));
				P.Box(SX, SY, SW, SH, WithA(ColGrayDk, A));
				for (int32 h = 0; h < BossFrames * 2; ++h)  // sprocket holes
				{
					const float hx = SX + h * (FW * 0.5f) + FW * 0.25f - 2.f;
					P.Box(hx, SY + 3, 4, 5, WithA(ColBg, A));
					P.Box(hx, SY + SH - 8, 4, 5, WithA(ColBg, A));
				}
				for (int32 i = 0; i < BossFrames; ++i)
				{
					const float fx = SX + i * FW + 1.5f, fy = SY + 11.f, fw = FW - 3.f, fh = SH - 22.f;
					if (i < Fill) P.Box(fx, fy, fw, fh, WithA(ColLine, A));
					else
					{
						P.Box(fx, fy, fw, fh, WithA(ColBg, 0.9f * A));
						const float la = (float)(Now - FrameLostTime[i]);
						if (la >= 0.f && la < 0.45f)
						{
							const float t = la / 0.45f;
							P.Box(fx, fy + t * 22.f, fw, fh, WithA(ColAccent, (1.f - t) * A));  // torn-out frame falls and fades
						}
					}
				}
				const float CutX = SX + (BossFrames / 2) * FW;
				P.Box(CutX - 1.f, SY - 7, 2.f, SH + 14, WithA(ColLine, A));
				P.Text(TEXT("CUT"), Font(EFont::Pixel, 10, 1), FVector2f(CutX, SY + SH + 8), WithA(ColGrayLt, A));
			}
		}

		// ---- Scene / take slate mini + REC, top-right ----
		{
			const FString S = FString::Printf(TEXT("SCENE 1 - TAKE %d"), Pl->GetTakeNumber());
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
			P.Text(TEXT("SCENE 1"), Font(EFont::Title, 52, 1), FVector2f(BX + 22, BY + 8), ColLine, FVector2f(0.f, 0.f));
			P.Text(FString::Printf(TEXT("TAKE %d"), TakeShown), Font(EFont::Title, 52, 1), FVector2f(BX + 22, BY + 84), ColLine, FVector2f(0.f, 0.f));
			P.Text(TEXT("DIR. PENCILIUS"), Font(EFont::Body, 30, 1), FVector2f(BX + 22, BY + 168), ColGrayLt, FVector2f(0.f, 0.f));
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
		if (Age >= 0.f && Age < 9.f)
		{
			const float A = FMath::Min(1.f, Age / 0.3f) * (1.f - EaseIn((Age - 8.f) / 1.f));
			const float Sc = Age < 0.2f ? FMath::Lerp(1.5f, 1.f, EaseOut(Age / 0.2f)) : 1.f;
			P.Box(0, Sz.Y * 0.2f, Sz.X, Sz.Y * 0.24f, WithA(ColBg, 0.55f * A));
			P.Text(TEXT("THAT'S A WRAP!"), Font(EFont::Title, 140, 3), FVector2f(Sz.X * 0.5f, Sz.Y * 0.28f), WithA(ColLine, A), FVector2f(0.5f, 0.5f), -2.f, Sc);
			P.Text(FString(TEXT("Scene 1 ")) + FString::Chr(0x2014) + TEXT(" final cut"), Font(EFont::Body, 36, 2), FVector2f(Sz.X * 0.5f, Sz.Y * 0.28f + 100.f), WithA(ColGrayLt, A), FVector2f(0.5f, 0.5f));
		}
	}
}
