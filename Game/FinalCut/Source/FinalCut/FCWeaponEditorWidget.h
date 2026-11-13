#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/Widget.h"
#include "GameFramework/SaveGame.h"
#include "FCDotWeapon.h"
#include "FCSwingComponent.h"
#include "FCWeaponEditorWidget.generated.h"

class AFCPencilCharacter;
class UFCWeaponEditorWidget;
class UTextBlock;
class UButton;
class UPanelWidget;  // [H3]

USTRUCT()
struct FFCPresetSlot
{
	GENERATED_BODY()
	UPROPERTY() FString Name;
	UPROPERTY() TArray<FString> Rows;
};

/** Save slot "WeaponPresets": 5 weapon grids. */
UCLASS()
class UFCWeaponPresets : public USaveGame
{
	GENERATED_BODY()
public:
	UPROPERTY() TArray<FFCPresetSlot> Slots;
};

/** Slate-painted graph-paper dot grid (UMG wrapper). */
UCLASS()
class UFCWeaponGridWidget : public UWidget
{
	GENERATED_BODY()
public:
	TWeakObjectPtr<UFCWeaponEditorWidget> Editor;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
};

/** SPEED / POWER / REACH / WEIGHT bars with deltas vs the equipped weapon (UMG wrapper). */
UCLASS()
class UFCStatBarsWidget : public UWidget
{
	GENERATED_BODY()
public:
	TWeakObjectPtr<UFCWeaponEditorWidget> Editor;
protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
};

/** Animated 2D silhouette of the weapon sweeping its front-swing arc (UMG wrapper). */
UCLASS()
class UFCWeaponPreviewWidget : public UWidget
{
	GENERATED_BODY()
public:
	TWeakObjectPtr<UFCWeaponEditorWidget> Editor;
protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
};

/** One cell of the preview silhouette: position relative to the handle along the weapon axis (cm), editor value. */
struct FFCPreviewCell { FVector2f P; uint8 V; };

/** [H3] Routes a generated button's OnClicked to UFCWeaponEditorWidget::OnRelay(Id) (dynamic delegates need a UFUNCTION per button). */
UCLASS()
class UFCEditorBtnRelay : public UObject
{
	GENERATED_BODY()
public:
	TWeakObjectPtr<UFCWeaponEditorWidget> Editor;
	int32 Id = 0;
	UFUNCTION() void Click();
};

/** Weapon editing room ("편집실"). Layout built entirely in C++. */
UCLASS()
class UFCWeaponEditorWidget : public UUserWidget
{
	GENERATED_BODY()
public:
	static constexpr int32 N = AFCDotWeapon::MaxGrid;   // 24
	static constexpr float CellPx = 22.f;
	static constexpr float LegendPx = 26.f;             // strip under the grid for the heat legend

	UPROPERTY(EditAnywhere, Category = "Limits") int32 MaxDots = 140;
	/** Hammer preset = 114.5 kg. */
	UPROPERTY(EditAnywhere, Category = "Limits") float MaxWeight = 115.f;

	virtual bool Initialize() override;
	virtual FReply NativeOnKeyDown(const FGeometry& G, const FKeyEvent& E) override;
	virtual void NativeTick(const FGeometry& G, float Dt) override;  // [layout] pins the panel once its base size is known
	virtual FReply NativeOnMouseButtonDown(const FGeometry& G, const FPointerEvent& E) override { return FReply::Handled(); }
	virtual FReply NativeOnMouseButtonUp(const FGeometry& G, const FPointerEvent& E) override { return FReply::Handled(); }

	/** Load the player's current weapon into the grid. */
	void OpenFor(AFCPencilCharacter* P);

	// --- Test hooks. V: 0 erase, 1 white, 2 gray, 3 black, 4 handle, 5 core (2x5 block, X,Y = centre),
	//     [H3] 6 thread, 7 launcher, 8 lead, 9 feather, 10 echo, 11 booster (= EFCPart + 6). X = column, Y = row. ---
	UFUNCTION(BlueprintCallable, Category = "Test") void EditorSetCell(int32 X, int32 Y, int32 V);
	UFUNCTION(BlueprintCallable, Category = "Test") bool EditorApply();
	UFUNCTION(BlueprintCallable, Category = "Test") FString EditorGetStatsText() const { return StatsStr + TEXT("\n") + ConstraintStr; }

	// --- Used by the Slate painters ---
	uint8 GetCell(int32 X, int32 Y) const { return Cells[Y * N + X]; }
	FIntPoint GetHandle() const { return Handle; }  // (row, col)
	bool IsDisconnected(int32 X, int32 Y) const { return Cells[Y * N + X] && !Reach[Y * N + X]; }
	bool ShowHeat() const { return bHeat; }
	float GetHeatT(int32 X, int32 Y) const { return HeatT[Y * N + X]; }
	bool GetCOMCell(FVector2D& Out) const { Out = COMCell; return bHasStats; }
	void BeginStroke();
	void EndStroke();
	void StrokeAt(int32 X, int32 Y, bool bErase);

	bool HasStats() const { return bHasStats; }
	/** Bar values 0..1 for SPEED, POWER, REACH, WEIGHT (+ delta vs the equipped weapon, in the same units). */
	float GetStatV(int32 I) const { return StatV[I]; }
	float GetStatD(int32 I) const { return StatD[I]; }
	bool HasDelta() const { return bHasDelta; }
	bool IsOverWeight() const { return TotalMass > MaxWeight + 0.001f; }
	const FString& GetRawStats() const { return StatsStr; }
	const FFCSwingPlan& GetPlan() const { return Plan; }
	const TArray<FFCPreviewCell>& GetPreviewCells() const { return PrevCells; }
	float GetPreviewReachCm() const { return PrevReachCm; }
	float GetPreviewCellCm() const { return AFCDotWeapon::CellCm; }

	// --- Button handlers ---
	UFUNCTION() void OnWhite() { Brush = 1; Recompute(); }
	UFUNCTION() void OnGray() { Brush = 2; Recompute(); }
	UFUNCTION() void OnBlack() { Brush = 3; Recompute(); }
	UFUNCTION() void OnEraser() { Brush = 0; Recompute(); }
	UFUNCTION() void OnHandle() { Brush = 4; Recompute(); }
	UFUNCTION() void OnCore() { Brush = 5; Recompute(); }
	UFUNCTION() void OnUndo() { Undo(); }
	UFUNCTION() void OnClear();
	UFUNCTION() void OnHeat() { bHeat = !bHeat; Recompute(); }
	UFUNCTION() void OnSlot1() { SelectSlot(0); }
	UFUNCTION() void OnSlot2() { SelectSlot(1); }
	UFUNCTION() void OnSlot3() { SelectSlot(2); }
	UFUNCTION() void OnSlot4() { SelectSlot(3); }
	UFUNCTION() void OnSlot5() { SelectSlot(4); }
	UFUNCTION() void OnSave();
	UFUNCTION() void OnLoad();
	UFUNCTION() void OnApply() { EditorApply(); }
	UFUNCTION() void OnClose();

	// --- [H3] cores / parts / upgrades panel ---
	/** 100+p part brush, 200+c core, 300+u buy upgrade, 400 respec, 500+c unlock core, 600+p unlock part, 700 toggle panel. */
	void OnRelay(int32 Id);
	/** Editor cell value -> AFCDotWeapon cell value (5 neko core -> 4, 6..11 parts -> 5..10). */
	static int32 WeaponValOf(int32 V) { return V >= 6 ? V - 1 : (V == 5 ? 4 : V); }
	static FLinearColor EditorColor(int32 V);
	int32 GetPendingCore() const { return PendingCore; }

private:
	// [H3]
	UButton* MakeRelayBtn(const FString& Label, int32 Id, UPanelWidget* Parent, UTextBlock** OutText = nullptr);
	void RefreshProgPanel();
	int32 PendingCore = 0;
	int32 PartCount[6] = { 0, 0, 0, 0, 0, 0 };
	bool bShowProg = false;
	UPROPERTY() TArray<TObjectPtr<UFCEditorBtnRelay>> Relays;
	UPROPERTY() TArray<TObjectPtr<UButton>> PartBtns;
	UPROPERTY() TArray<TObjectPtr<UButton>> CoreBtns;
	UPROPERTY() TArray<TObjectPtr<UTextBlock>> CoreBtnTexts;
	UPROPERTY() TArray<TObjectPtr<UButton>> UpgradeBtns;
	UPROPERTY() TArray<TObjectPtr<UTextBlock>> UpgradeTexts;
	UPROPERTY() TArray<TObjectPtr<UTextBlock>> UpgradeBtnTexts;
	UPROPERTY() TArray<TObjectPtr<UButton>> UnlockCoreBtns;
	UPROPERTY() TArray<TObjectPtr<UButton>> UnlockPartBtns;
	UPROPERTY() TObjectPtr<UTextBlock> PointsText;
	UPROPERTY() TObjectPtr<UTextBlock> ChallengeText;
	UPROPERTY() TObjectPtr<UTextBlock> UnlockHint;
	UPROPERTY() TObjectPtr<UWidget> ProgBox;
	// [layout] fixed panel placement: measured once (base = editing columns only), then never re-centred
	UPROPERTY() TObjectPtr<UWidget> PanelOutline;
	UPROPERTY() TObjectPtr<UWidget> TitleRowW;
	UPROPERTY() TObjectPtr<UWidget> LeftColW;
	UPROPERTY() TObjectPtr<UWidget> RightColW;
	bool bPanelPlaced = false;
	UPROPERTY() TObjectPtr<UButton> ProgToggleBtn;

	struct FSnap { TArray<uint8> Cells; FIntPoint Handle; };

	void BuildLayout();
	UButton* MakeBtn(const TCHAR* Label, UTextBlock** OutText = nullptr);
	UTextBlock* MakeText(const FString& S, int32 Size, const FLinearColor& C, bool bTitle = false);
	void StyleBtn(UButton* B, bool bSelected) const;
	void SetCell(int32 X, int32 Y, int32 V);
	void PlaceCore(int32 X, int32 Y);
	void RemoveCore();
	void PushUndo();
	void Undo();
	void SelectSlot(int32 I);
	void LoadRows(const TArray<FString>& Rows);
	TArray<FString> GridToRows() const;
	void LoadPresetsFromDisk();
	void Recompute();
	bool Validate(FString& Reason) const;
	void EnsureRefs(const UFCSwingComponent* Sw);
	bool CalcMetrics(const TArray<FString>& Rows, const UFCSwingComponent* Sw, float Out[4]) const;

	bool bHasCore = false;
	static constexpr int32 CoreCost = 7;
	bool bBuilt = false, bHeat = true, bHasStats = false, bStroke = false, bHasDelta = false, bRefsReady = false;
	TWeakObjectPtr<AFCPencilCharacter> Pawn;
	TArray<uint8> Cells;
	TArray<uint8> Reach;     // 1 = connected to the handle
	TArray<float> HeatT;
	FIntPoint Handle = FIntPoint(-1, -1);
	FVector2D COMCell = FVector2D::ZeroVector;  // grid-cell units (col,row)
	int32 Brush = 1, ActiveSlot = 0, Dots = 0, Disconnected = 0;
	float TotalMass = 0.f;
	float StatV[4] = { 0.f, 0.f, 0.f, 0.f }, StatD[4] = { 0.f, 0.f, 0.f, 0.f };
	float RefPower = 1.f, RefReach = 1.f;
	FFCSwingPlan Plan;
	TArray<FFCPreviewCell> PrevCells;
	float PrevReachCm = 0.f;
	FString StatsStr, ConstraintStr, NoticeStr;
	TArray<FSnap> UndoStack;
	FSnap StrokeStart;

	UPROPERTY() TObjectPtr<UFCWeaponPresets> Presets;
	UPROPERTY() TObjectPtr<UTextBlock> StatsText;
	UPROPERTY() TObjectPtr<UTextBlock> ConstraintText;
	UPROPERTY() TArray<TObjectPtr<UButton>> BrushBtns;
	UPROPERTY() TArray<TObjectPtr<UButton>> SlotBtns;
	UPROPERTY() TObjectPtr<UButton> HeatBtn;
	UPROPERTY() TObjectPtr<UButton> ApplyBtn;
};
