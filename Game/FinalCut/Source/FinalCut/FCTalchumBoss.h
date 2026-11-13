#pragma once
#include "CoreMinimal.h"
#include "FCNekormancerProp.h"
#include "FCTalchumBoss.generated.h"

/**
 * Scene 2 boss "HAHOE / the Laughing Yangban" (talchum mask dance-drama, Lvl_Madang). Falls back to the Malttugi sheets
 * if the Hahoe_* kit is not imported.
 * Reuses the base body / hands / hitboxes / damage model / death / bow; replaces the pattern AI with a jangdan beat clock
 * (80 BPM dotted-quarter = 0.75 s/beat; 100 BPM = 0.6 s after the mask crack). Every hit lands ON a beat.
 * [H6] Attacks are beat "modules" drawn from a shuffled bag; the last beat of every module is an opening (research 8):
 *   P1: FanSweep, DrumStomp, RibbonLunge, FanToss, CallResponse     P2: FanSweep, DrumStomp, RibbonLunge, ShardThrow, DoubleTime
 *   Desperation (<= 15% HP, once): FinalDance (8 lane beats, then a 3 s bare-face opening at x1.5 damage).
 * At 50% HP: invulnerable ~4 s transition: drums stop for one beat, the mask cracks (body -> *_BodyCrack), tempo 80 -> 100 BPM.
 */
UCLASS()
class AFCTalchumBoss : public AFCNekormancerProp
{
	GENERATED_BODY()
public:
	AFCTalchumBoss();
	virtual void BeginPlay() override;

	/** Seconds per beat before the crack (~80 BPM dotted-quarter = 0.75 s; one 4-beat cycle = 3 s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Talchum") float BeatPeriod = 0.75f;
	/** Seconds per beat after the mask crack (~100 BPM). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Talchum") float BeatPeriodPhase2 = 0.6f;
	/** Sweep travel time (constant speed) and length; the hand starts SweepLead cm on the boss side of the player. */
	UPROPERTY(EditAnywhere, Category = "Talchum") float SweepDur = 0.32f;
	UPROPERTY(EditAnywhere, Category = "Talchum") float SweepReach = 2600.f;
	UPROPERTY(EditAnywhere, Category = "Talchum") float SweepLead = 800.f;
	/** Hit band: player body below Floor + SweepHitHeight and within SweepHitHalfW of the hand art (swept). Jump clears it. Same band = drawn lane. */
	UPROPERTY(EditAnywhere, Category = "Talchum") float SweepHitHeight = 140.f;
	UPROPERTY(EditAnywhere, Category = "Talchum") float SweepHitHalfW = 110.f;
	/** Hand art bottom during the sweep, relative to the floor (negative = sunk below the stage floor so only the fan shows). */
	UPROPERTY(EditAnywhere, Category = "Talchum") float SweepArtBottomZ = -100.f;
	UPROPERTY(EditAnywhere, Category = "Talchum") float TelegraphRaise = 260.f;
	UPROPERTY(EditAnywhere, Category = "Talchum") float StunTime = 1.2f;
	UPROPERTY(EditAnywhere, Category = "Talchum") float ReturnTime = 0.5f;
	UPROPERTY(EditAnywhere, Category = "Talchum") float DrumVolume = 0.8f;
	// [H6] new attacks
	/** Drum stomp shockwave: the whole floor band [Floor, Floor + SweepHitHeight] within StompHalfW of the body. Jump on the 4th beat. */
	UPROPERTY(EditAnywhere, Category = "Talchum") float StompHalfW = 2600.f;
	/** Ribbon lunge: the body slides to the far side of the player; the leading edge (LungeFront ahead of the body, LungeHalfW wide) hurts. */
	UPROPERTY(EditAnywhere, Category = "Talchum") float LungeRange = 1400.f;
	UPROPERTY(EditAnywhere, Category = "Talchum") float LungeFront = 400.f;
	UPROPERTY(EditAnywhere, Category = "Talchum") float LungeHalfW = 150.f;
	UPROPERTY(EditAnywhere, Category = "Talchum") float LungePast = 700.f;
	/** Fan toss: the fan hand flies out to just past the player and back (one beat each way); parry it to send it home (stagger). */
	UPROPERTY(EditAnywhere, Category = "Talchum") float TossRadius = 110.f;
	UPROPERTY(EditAnywhere, Category = "Talchum") float TossPast = 500.f;
	/** Final dance lanes: 4 columns LaneW wide centred on the player, LaneH tall. */
	UPROPERTY(EditAnywhere, Category = "Talchum") float LaneW = 600.f;
	UPROPERTY(EditAnywhere, Category = "Talchum") float LaneH = 700.f;

	UFUNCTION(BlueprintCallable, Category = "Test") float GetCurrentBeatPeriod() const { return FMath::Max(0.2f, bPhase2 ? BeatPeriodPhase2 : BeatPeriod); }
	/** 0..3 within the current jangdan cycle (-1 before the first beat). */
	UFUNCTION(BlueprintCallable, Category = "Test") int32 GetBeatInCycle() const { return BeatIndex < 0 ? -1 : BeatIndex % 4; }
	/** [H6] Current beat module ("FanSweep", "DrumStomp", ... ; "None" between). */
	UFUNCTION(BlueprintCallable, Category = "Test") FString GetModuleName() const;
	virtual int32 GetBeatIndex() const override { return BeatIndex; }

protected:
	virtual void UpdateAI(float Dt) override;
	virtual void OnPhase2() override;
	virtual void OnResetBoss() override;
	virtual FString PatternNameImpl() const override;
	virtual bool ForcePatternImpl(const FString& Name) override;
	virtual void OnInterrupt() override;
	virtual void TickInterrupted(float Dt) override;
	virtual void TickPhaseTransition(float T, float PrevT) override;
	virtual void OnPhaseTransitionEnd() override;
	virtual bool IsAttacking() const override;

private:
	enum class EHand : uint8 { Rest, Raise, Sweep, Stun, Return, Toss, Slam };
	enum class EMod : uint8 { None, FanSweep, DrumStomp, RibbonLunge, FanToss, CallResponse, ShardThrow, DoubleTime, FinalDance };
	EHand HandSt[2] = { EHand::Rest, EHand::Rest };
	float HandT[2] = { 0.f, 0.f };
	float SwFromX[2] = { 0.f, 0.f }, SwToX[2] = { 0.f, 0.f }, SwFromZ[2] = { 0.f, 0.f };
	float RetFromX[2] = { 0.f, 0.f }, RetFromZ[2] = { 0.f, 0.f };
	float PrevArtX[2] = { 0.f, 0.f };
	float SweepDirX[2] = { -1.f, -1.f };
	float ThrowFlash[2] = { 0.f, 0.f };
	float HandTilt[2] = { 0.f, 0.f };
	bool bSweepResolved[2] = { false, false };
	// [H6] lane zones (drawn == hit), toss / slam paths
	FFCZone SweepZone[2];
	int32 SweepZoneId[2] = { 0, 0 };
	float LockArtX[2] = { 0.f, 0.f };
	FVector TossFrom[2] = { FVector::ZeroVector, FVector::ZeroVector }, TossTo[2] = { FVector::ZeroVector, FVector::ZeroVector }, PrevTossPt[2] = { FVector::ZeroVector, FVector::ZeroVector };
	bool bTossResolved[2] = { false, false };
	float SlamX[2] = { 0.f, 0.f };

	int32 BeatIndex = -1;
	float BeatClock = 0.f;
	bool bBeatRunning = false;
	int32 PendingSweepHand = -1, NextSweepHand = 0, NextMaskHand = 0;
	float LastMaskTime = -100.f;

	// [H6] module sequencer
	EMod Mod = EMod::None, LastMod = EMod::None;
	int32 ModBeat = 0, ModLen = 0, ModulesDone = 0;
	TArray<EMod> TBag;
	bool bShardDemo = false, bLowHands = false;
	int32 ModHand = 0;
	TArray<int32> DanceOrder;
	float DanceCenterX = 0.f;
	// lunge
	float LungeT = -1.f, LungeDur = 0.6f, LungeDir = 1.f, LungePrevFront = 0.f;
	bool bLungeHit = false;
	FFCZone LungeZone;
	int32 LungeZoneId = 0;
	float LightPulse = 0.f;

	void OnBeat();
	void StartModule(EMod M);
	void RunModuleBeat(int32 B);
	EMod NextModule();
	void ForceModule(EMod M);
	float BeatAt(int32 N) const { return AtkT - BeatClock + N * GetCurrentBeatPeriod(); }
	int32 PickRestHand(int32 Preferred) const;
	void BeginRaise(int32 I);
	void BeginSweep(int32 I);
	void BeginStun(int32 I);
	void BeginReturn(int32 I);
	void BeginToss(int32 I);
	void BeginSlam(int32 I, float WorldX);
	void ThrowMask(int32 I, bool bGold = true, float BeatsTelegraph = 1.f);
	void TickHands(float Dt);
	void TickLunge(float Dt);
	void CheckSweepContact(int32 I);
	void CheckTossContact(int32 I, const FVector& Pt);
	void SetHandTilt(int32 I, float Deg);
	float HandArtWorldX(int32 I) const;
	FVector HandArtCenterWorld(int32 I) const;
	void PlaceHandArtCenter(int32 I, const FVector& World);
	FFCZone MakeSweepZone(int32 I) const;
	float RestX(int32 I) const { return I == 0 ? -HandSpread : HandSpread; }
	static const TCHAR* ModName(EMod M);
};
