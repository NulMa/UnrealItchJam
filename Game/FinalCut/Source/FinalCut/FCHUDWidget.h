#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "FCHUDWidget.generated.h"

class AFCPencilCharacter;
class UTexture2D;

/** Developer debug text toggle (F2). Off by default. */
extern bool GFCDebugText;

/**
 * Gameplay HUD + film-direction overlays, painted directly with Slate draw elements (no widget blueprints):
 * pencil HP, boss film-strip bar, scene/take + REC, take slate, CUT!, THAT'S A WRAP, PARRY!, pooled damage numbers.
 */
UCLASS()
class UFCHUDWidget : public UUserWidget
{
	GENERATED_BODY()
public:
	virtual bool Initialize() override;
	virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

	void SetPawn(AFCPencilCharacter* P) { Pawn = P; }

	// --- Static notifications (no-ops if no HUD exists) ---
	static UFCHUDWidget* Get();
	static void NotifyTake(int32 Take);
	static void NotifyCut();
	static void NotifyWrap();
	static void NotifyClearOverlays();
	static void NotifyBanner(const FString& Text);
	/** [StageShow] Stamped title card (scale-in 1.3->1, slight rotation, hold, fade). Empty Title clears it. */
	static void NotifyTitleCard(const FString& Title, const FString& Sub, float ScaleIn = 0.15f, float Hold = 1.2f);
	/** "PARRY!" pop at WorldPos; if ContactPos is set, also a spark burst there (flash + ring + sparks, Kenney Particle Pack CC0). */
	static void NotifyParry(const FVector& WorldPos, const FVector& ContactPos = FVector::ZeroVector);
	/** 2-frame ink / paper inversion flash (large hits, parries). Caller rate-limits. */
	static void NotifyImpactFrame(const FVector& WorldPos);
	/** Pooled world-to-screen number: Stage 0 small / 1 medium / 2 large. */
	static void NotifyDamage(const FVector& WorldPos, float Amount, int32 Stage);
	static void NotifyText(const FVector& WorldPos, const FString& Text, const FLinearColor& Col, float Life = 0.9f);
	/** Scene 2 ending: full-screen paper card "THAT'S A WRAP ON DIRECTOR'S CUT", credits, thanks, return-to-title prompt. false hides it. */
	static void NotifyEndingCard(bool bShow = true);
	static bool IsEndingCardShown();
	/** [H3] Small top-right toast (challenge complete / unlock), 2.4 s, queued. */
	static void NotifyToast(const FString& Title, const FString& Sub);

	// --- Map transition (real time, unaffected by pause / time dilation) ---
	/** Iris closes onto the player (IrisTime, ease-in), then a clapperboard slate snaps shut (SlateTime). IsTransitionOutDone() turns true afterwards; the screen then stays black + slate. */
	static void NotifyTransitionOut(const FString& SceneLine, const FString& TakeLine, const FString& SubLine = FString(), float IrisTime = 0.6f, float SlateTime = 0.5f);
	/** Starts fully black, iris opens from the player (IrisTime). If no HUD exists yet it is picked up when the HUD is created. */
	static void NotifyTransitionIn(float IrisTime = 0.6f);
	/** "None" / "Out" / "Slate" / "In". */
	static FString TransitionStateName();
	static bool IsTransitionOutDone();

private:
	struct FPop
	{
		bool bActive = false, bPixel = true;
		FVector World = FVector::ZeroVector;
		FString Text;
		FLinearColor Col = FLinearColor(0.10f, 0.086f, 0.07f, 1.f);
		int32 Size = 20;
		double Start = 0.0;
		float Life = 1.f, Rise = 50.f, Tilt = 0.f;
	};
	static constexpr int32 PopCount = 24;
	static constexpr int32 BossFrames = 30;

	void AddPop(const FPop& P);
	void PaintAll(const FGeometry& G, FSlateWindowElementList& Out, int32 Layer) const;

	TWeakObjectPtr<AFCPencilCharacter> Pawn;
	mutable FPop Pops[PopCount];
	mutable int32 PopNext = 0;
	// [parry FX] spark bursts (real-time, ~0.4 s each)
	struct FBurst { bool bActive = false; FVector World = FVector::ZeroVector; double Start = 0.0; int32 Seed = 0; };
	static constexpr int32 BurstCount = 6;
	mutable FBurst Bursts[BurstCount];
	mutable int32 BurstNext = 0;
	UPROPERTY() TObjectPtr<UTexture2D> FxTex[3];   // flash, ring, spark
	mutable FSlateBrush FxBrush[3];

	// Overlay timers (real seconds, FPlatformTime::Seconds). Negative = inactive.
	double TakeStart = -1000.0, CutStart = -1000.0, WrapStart = -1000.0, BannerStart = -1000.0;
	mutable bool bClapPlayed = false;
	mutable int32 ImpactFramesLeft = 0;
	FVector ImpactWorld = FVector::ZeroVector;
	int32 TakeShown = 1;
	FString BannerText;
	double TitleStart = -1000.0; FString TitleText, TitleSub; float TitleScaleIn = 0.15f, TitleHold = 1.2f;  // [StageShow]
	double EndingStart = -1000.0;  // < 0 = no ending card
	// [H3] toast queue (front = showing since ToastStart)
	mutable TArray<TPair<FString, FString>> ToastQ;
	mutable double ToastStart = -1000.0;

	// Map transition. TransStart < 0 with state In = "begin at the next paint" (so level-load hitches do not eat the iris).
	enum class ETrans : uint8 { None, Out, Slate, In };
	mutable ETrans TransState = ETrans::None;
	mutable double TransStart = 0.0;
	float TransIris = 0.6f, TransSlate = 0.5f;
	mutable bool bTransSlateSfx = false, bTransOutDone = false;
	FString TransL1, TransL2, TransL3;
	mutable FVector2f TransCenter = FVector2f(-1.f, -1.f);
	void AdvanceTransition(double Now) const;

	// Paint-time tracking
	mutable int32 LastHP = -1;
	mutable double HPLostTime[8];
	mutable int32 LastFill = -1;
	mutable double FrameLostTime[BossFrames];
	mutable float BossAlpha = 0.f;
	mutable int32 TrackedTake = -1;
	mutable double LastPaintTime = 0.0;
};
