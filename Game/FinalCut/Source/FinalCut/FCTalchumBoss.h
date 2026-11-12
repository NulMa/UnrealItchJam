#pragma once
#include "CoreMinimal.h"
#include "FCNekormancerProp.h"
#include "FCTalchumBoss.generated.h"

/**
 * Scene 2 boss "MALTTUGI / the Masked Jester" (talchum mask dance-drama, Lvl_Madang).
 * Reuses the Nekormancer body / hands / hitboxes / damage / death / bow; replaces the pattern AI with a
 * jangdan beat clock (12/8 gutgeori, 4 dotted-quarter beats per cycle):
 *   beat 1 "kor_janggu_deong", beats 2-3 "kor_janggu_kung", beat 4 = FAN SWEEP telegraph ("kor_kkwaenggwari", hand raises + pulses)
 *   next downbeat = the hand sweeps along the floor lane ("kor_buk"). Parry on the beat (stuns the hand, reflects damage) or jump it.
 * At 50% HP the mask cracks (body -> Malttugi_BodyCrack, hit-stop + impact frame), tempo rises to BeatPeriodPhase2 and
 * cycles alternate fan sweeps with mask-shard throws (AFCCat with the Malttugi_Mask skin, same parry-reflect rules).
 */
UCLASS()
class AFCTalchumBoss : public AFCNekormancerProp
{
	GENERATED_BODY()
public:
	AFCTalchumBoss();

	/** Seconds per beat before the crack (~80 BPM dotted-quarter = 0.75 s; one 4-beat cycle = 3 s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Talchum") float BeatPeriod = 0.75f;
	/** Seconds per beat after the mask crack (~100 BPM). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Talchum") float BeatPeriodPhase2 = 0.6f;
	/** Sweep travel time (constant speed) and length; the hand starts SweepLead cm on the boss side of the player. */
	UPROPERTY(EditAnywhere, Category = "Talchum") float SweepDur = 0.32f;
	UPROPERTY(EditAnywhere, Category = "Talchum") float SweepReach = 2600.f;
	UPROPERTY(EditAnywhere, Category = "Talchum") float SweepLead = 800.f;
	/** Hit band: player feet below Floor + SweepHitHeight and within SweepHitHalfW of the hand art (swept). Jump clears it. */
	UPROPERTY(EditAnywhere, Category = "Talchum") float SweepHitHeight = 140.f;
	UPROPERTY(EditAnywhere, Category = "Talchum") float SweepHitHalfW = 110.f;
	/** Hand art bottom during the sweep, relative to the floor (negative = sunk below the stage floor so only the fan shows). */
	UPROPERTY(EditAnywhere, Category = "Talchum") float SweepArtBottomZ = -100.f;
	UPROPERTY(EditAnywhere, Category = "Talchum") float TelegraphRaise = 260.f;
	UPROPERTY(EditAnywhere, Category = "Talchum") float StunTime = 1.2f;
	UPROPERTY(EditAnywhere, Category = "Talchum") float ReturnTime = 0.5f;
	UPROPERTY(EditAnywhere, Category = "Talchum") float DrumVolume = 0.8f;

	UFUNCTION(BlueprintCallable, Category = "Test") float GetCurrentBeatPeriod() const { return FMath::Max(0.2f, bPhase2 ? BeatPeriodPhase2 : BeatPeriod); }
	/** 0..3 within the current jangdan cycle (-1 before the first beat). */
	UFUNCTION(BlueprintCallable, Category = "Test") int32 GetBeatInCycle() const { return BeatIndex < 0 ? -1 : BeatIndex % 4; }
	virtual int32 GetBeatIndex() const override { return BeatIndex; }

protected:
	virtual void UpdateAI(float Dt) override;
	virtual void OnPhase2() override;
	virtual void OnResetBoss() override;
	virtual FString PatternNameImpl() const override;
	virtual bool ForcePatternImpl(const FString& Name) override;

private:
	enum class EHand : uint8 { Rest, Raise, Sweep, Stun, Return };
	EHand HandSt[2] = { EHand::Rest, EHand::Rest };
	float HandT[2] = { 0.f, 0.f };
	float SwFromX[2] = { 0.f, 0.f }, SwToX[2] = { 0.f, 0.f }, SwFromZ[2] = { 0.f, 0.f };
	float RetFromX[2] = { 0.f, 0.f }, RetFromZ[2] = { 0.f, 0.f };
	float PrevArtX[2] = { 0.f, 0.f };
	float SweepDirX[2] = { -1.f, -1.f };
	float ThrowFlash[2] = { 0.f, 0.f };
	float HandTilt[2] = { 0.f, 0.f };
	bool bSweepResolved[2] = { false, false };

	int32 BeatIndex = -1;
	float BeatClock = 0.f;
	bool bBeatRunning = false;
	int32 PendingSweepHand = -1, NextSweepHand = 0, NextMaskHand = 0;
	float LastMaskTime = -100.f;

	void OnBeat();
	bool WantsSweepInCycle(int32 Cycle) const;
	int32 PickRestHand(int32 Preferred) const;
	void BeginRaise(int32 I);
	void BeginSweep(int32 I);
	void BeginStun(int32 I);
	void BeginReturn(int32 I);
	void ThrowMask(int32 I);
	void TickHands(float Dt);
	void CheckSweepContact(int32 I);
	void SetHandTilt(int32 I, float Deg);
	float HandArtWorldX(int32 I) const;
	float RestX(int32 I) const { return I == 0 ? -HandSpread : HandSpread; }
};
