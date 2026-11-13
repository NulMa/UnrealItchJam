#include "FCTalchumBoss.h"
#include "FCSpriteComponent.h"
#include "FCCat.h"
#include "FCPencilCharacter.h"
#include "FCSwingComponent.h"
#include "FCSound.h"
#include "FCHUDWidget.h"
#include "FCStageShow.h"
#include "FCTelegraph.h"
#include "Components/CapsuleComponent.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"

// Unique names: this file may be merged into a unity translation unit with FCNekormancerProp.cpp.
namespace FCTalchum
{
const FLinearColor Accent(1.f, 0.3f, 0.02f, 1.f);   // same telegraph accent as the Nekormancer
const FLinearColor StunCol(0.6f, 1.f, 1.f, 1.f);    // same cyan as a parried cat
const FLinearColor Gold(1.f, 0.82f, 0.35f, 1.f);    // parryable
inline float Smooth01(float A) { A = FMath::Clamp(A, 0.f, 1.f); return A * A * (3.f - 2.f * A); }
inline AFCPencilCharacter* GetPencil(const UObject* WCO) { return Cast<AFCPencilCharacter>(UGameplayStatics::GetPlayerPawn(WCO, 0)); }
}

AFCTalchumBoss::AFCTalchumBoss()
{
	bAltRects = true;
	HandSpread = 380.f;  // fan-hand art sits at the outer edge of its 256 px frame: pull the anchors in so both fans stay on screen
	// [H6] Hahoe kit (same layout / frame counts as Malttugi_*; BeginPlay falls back to Malttugi if it is not imported).
	Kit.Body = TEXT("Hahoe_Body");
	Kit.BodyFill = FLinearColor(0.22f, 0.14f, 0.07f, 1.f);  // warm wood brown (hahoe mask)
	Kit.BodyPhase2 = TEXT("Hahoe_BodyCrack");
	Kit.HandA = TEXT("Hahoe_HandA");
	Kit.HandB = TEXT("Hahoe_HandB");
	// Baits stay the Nekormancer sheets (hidden, kit has no baits) so the sprite components keep a valid size.
	Kit.Dead = TEXT("Hahoe_Dead");
	Kit.ProjectileA = TEXT("Hahoe_Mask");
	Kit.ProjectileB = FString();  // reflected shard keeps the same sheet (tinted cyan by the cat code)
	Kit.bCatProjectile = false;
	Kit.bHasBaits = false;
	Kit.DisplayName = TEXT("HAHOE");
	Kit.Subtitle = TEXT("the Laughing Yangban");
	Kit.FightMusic = TEXT("bgm_madang");
	Kit.PhaseBanner = TEXT("MASK CRACK!");
	// [H6] HP budget: ~25% longer than the Nekormancer (research 4.2), desperation at 15%, 4 s crack transition.
	Tuning.TargetTTKSeconds = 225.f;
	Tuning.DesperationPct = 0.15f;
	Tuning.PhaseTransitionTime = 4.0f;
	MaxHP = Tuning.DerivedMaxHP();
	CatReflectDamage = FMath::RoundToFloat(MaxHP * Tuning.ReflectDamagePct);
}

void AFCTalchumBoss::BeginPlay()
{
	// [H6] Hahoe sheets are being imported: until they exist keep the complete Malttugi set (never a mixed kit).
	if (!FPackageName::DoesPackageExist(TEXT("/Game/AniDoodle/Sprites/Hahoe_Body")))
	{
		UE_LOG(LogTemp, Warning, TEXT("FC: Hahoe_* sprites missing, using the Malttugi kit"));
		Kit.Body = TEXT("Malttugi_Body"); Kit.BodyPhase2 = TEXT("Malttugi_BodyCrack");
		Kit.HandA = TEXT("Malttugi_HandA"); Kit.HandB = TEXT("Malttugi_HandB");
		Kit.Dead = TEXT("Malttugi_Dead"); Kit.ProjectileA = TEXT("Malttugi_Mask");
		Kit.BodyFill = FLinearColor(0.21f, 0.035f, 0.025f, 1.f);
	}
	Super::BeginPlay();
}

const TCHAR* AFCTalchumBoss::ModName(EMod M)
{
	switch (M)
	{
	case EMod::FanSweep: return TEXT("FanSweep");
	case EMod::DrumStomp: return TEXT("DrumStomp");
	case EMod::RibbonLunge: return TEXT("RibbonLunge");
	case EMod::FanToss: return TEXT("FanToss");
	case EMod::CallResponse: return TEXT("CallResponse");
	case EMod::ShardThrow: return TEXT("ShardThrow");
	case EMod::DoubleTime: return TEXT("DoubleTime");
	case EMod::FinalDance: return TEXT("FinalDance");
	default: return TEXT("None");
	}
}

FString AFCTalchumBoss::GetModuleName() const { return ModName(Mod); }

// ------------------------------------------------------------------ hooks
void AFCTalchumBoss::OnResetBoss()
{
	BeatIndex = -1; BeatClock = 0.f; bBeatRunning = false;
	PendingSweepHand = -1; NextSweepHand = 0; NextMaskHand = 0; LastMaskTime = -100.f;
	for (int32 i = 0; i < 2; ++i)
	{
		HandSt[i] = EHand::Rest; HandT[i] = 0.f; ThrowFlash[i] = 0.f; bSweepResolved[i] = false; bTossResolved[i] = false;
		FFCTelegraph::Remove(SweepZoneId[i]); SweepZoneId[i] = 0;
		SetHandTilt(i, 0.f);
	}
	FFCTelegraph::Remove(LungeZoneId); LungeZoneId = 0;
	Mod = EMod::None; LastMod = EMod::None; ModBeat = 0; ModLen = 0; ModulesDone = 0; TBag.Reset();
	bShardDemo = false; bLowHands = false; LungeT = -1.f; bLungeHit = false; LightPulse = 0.f;
}

void AFCTalchumBoss::OnPhase2()
{
	Super::OnPhase2();  // log; the crack itself plays inside the transition timeline
}

void AFCTalchumBoss::OnInterrupt()
{
	Super::OnInterrupt();  // strikes, unlaunched shards, tints
	for (int32 i = 0; i < 2; ++i)
	{
		FFCTelegraph::Remove(SweepZoneId[i]); SweepZoneId[i] = 0;
		if (HandSt[i] != EHand::Rest && HandSt[i] != EHand::Return) BeginReturn(i);
	}
	FFCTelegraph::Remove(LungeZoneId); LungeZoneId = 0;
	PendingSweepHand = -1;
	Mod = EMod::None; ModBeat = 0; ModLen = 0;
	LungeT = -1.f; bLowHands = false;
}

void AFCTalchumBoss::TickInterrupted(float Dt)
{
	bLowHands = IsStaggered();
	TickHands(Dt);
}

bool AFCTalchumBoss::IsAttacking() const
{
	if (bOpen) return false;
	if (Strikes.Num() > 0 || LungeT >= 0.f) return true;
	for (int32 i = 0; i < 2; ++i) if (HandSt[i] == EHand::Raise || HandSt[i] == EHand::Sweep || HandSt[i] == EHand::Toss || HandSt[i] == EHand::Slam) return true;
	return false;
}

// Talchum transition (research 8): hit-stop, ONE silent beat, crack (sprite swap + impact frame + gong), count-in at 100 BPM, resume on a downbeat.
void AFCTalchumBoss::TickPhaseTransition(float T, float PrevT)
{
	auto At = [T, PrevT](float E) { return PrevT < E && T >= E; };
	AFCPencilCharacter* P = FCTalchum::GetPencil(this);
	const FVector BC = GetBodyCenter();
	if (At(0.f))
	{
		bBeatRunning = false;  // the drums stop dead: the silence is the cue
		if (P && P->Swing) P->Swing->PlayTimeFx(0.2f, false);
		AFCStageShow::SetFightLight(0.3f, 0.6f);
		FFCSound::PlayAt(this, TEXT("hit_l_thud"), 5, BC, 0.7f, 0.6f);
		PunchVel -= 3.f;
	}
	if (At(0.75f))
	{
		// Mask crack: cracked body sheet (falls back to keeping the current body if the crack art is missing).
		if (UTexture2D* Tx = LoadKitTex(Kit.BodyPhase2, *Kit.Body)) Body->SetSprite(Tx, 4, IdleFPS);
		FFCSound::PlayAt(this, TEXT("hit_l_thud"), 5, BC, 1.f, 0.7f);
		FFCSound::PlayOne2D(this, TEXT("kor_buk"), 1.f, 0.8f);
		if (P)
		{
			if (P->Swing) P->Swing->PlayTimeFx(P->Swing->HitStopLarge * 1.5f, true);
			if (!P->bReducedEffects) UFCHUDWidget::NotifyImpactFrame(BC);  // direct notify: the crack must flash even right after another impact frame
			P->AddCameraShake(P->Swing ? P->Swing->ShakeLarge : 28.f, 0.5f);
		}
		UFCHUDWidget::NotifyBanner(Kit.PhaseBanner);
		PunchVel -= 6.f; FlashV = 1.f; FlashRate = 3.f;
		UE_LOG(LogTemp, Log, TEXT("FC: %s mask crack -> tempo %.2f s/beat"), *Kit.DisplayName, FMath::Max(0.2f, BeatPeriodPhase2));
	}
	if (At(1.6f)) FFCSound::PlayOne2D(this, TEXT("kor_jing"), DrumVolume, 1.f);
	// Count-in at the new tempo (lights pulse with it), resume exactly on the downbeat at the end.
	const float NP = FMath::Max(0.2f, BeatPeriodPhase2), End = FMath::Max(1.f, Tuning.PhaseTransitionTime);
	for (int32 k = 1; k <= 3; ++k)
		if (At(End - k * NP)) { FFCSound::PlayOne2D(this, TEXT("kor_janggu_kung"), DrumVolume * 0.6f, 1.f); LightPulse = 1.f; }
	if (T >= 1.6f) { LightPulse = FMath::Max(0.f, LightPulse - (T - FMath::Max(PrevT, 0.f)) * 3.f); AFCStageShow::SetFightLight(0.6f + 0.6f * LightPulse, 1.f); }
}

void AFCTalchumBoss::OnPhaseTransitionEnd()
{
	bShardDemo = true;  // the first phase-2 module demos the shard throw slowly
	TBag.Reset();
	Mod = EMod::None; ModBeat = 0; ModLen = 0;
	bBeatRunning = false;
	BeatIndex = (FMath::Max(0, BeatIndex) / 4 + 1) * 4 - 1;  // next beat = a downbeat
	AFCStageShow::SetMusicPitch(1.05f);
}

FString AFCTalchumBoss::PatternNameImpl() const
{
	if (IsDead()) return TEXT("Dead");
	if (bPhaseTrans) return TEXT("PhaseTransition");
	if (IsStaggered()) return TEXT("Staggered");
	if (bDormant) return TEXT("Idle");
	if (Mod == EMod::FinalDance || Mod == EMod::DrumStomp || Mod == EMod::RibbonLunge || Mod == EMod::CallResponse) return ModName(Mod);
	for (int32 i = 0; i < 2; ++i) if (HandSt[i] == EHand::Sweep) return TEXT("FanSweep");
	for (int32 i = 0; i < 2; ++i) if (HandSt[i] == EHand::Raise) return TEXT("FanTelegraph");
	for (int32 i = 0; i < 2; ++i) if (HandSt[i] == EHand::Toss) return TEXT("FanToss");
	for (int32 i = 0; i < 2; ++i) if (HandSt[i] == EHand::Stun) return TEXT("FanStunned");
	if (Time - LastMaskTime < 1.2f) return TEXT("MaskThrow");
	if (Mod != EMod::None) return ModName(Mod);
	return TEXT("Idle");
}

bool AFCTalchumBoss::ForcePatternImpl(const FString& Name)
{
	if (Name.Equals(TEXT("MaskThrow"), ESearchCase::IgnoreCase)) { ThrowMask(NextMaskHand); NextMaskHand = 1 - NextMaskHand; return true; }
	static const EMod Mods[] = { EMod::FanSweep, EMod::DrumStomp, EMod::RibbonLunge, EMod::FanToss, EMod::CallResponse, EMod::ShardThrow, EMod::DoubleTime, EMod::FinalDance };
	for (EMod M : Mods)
		if (Name.Equals(ModName(M), ESearchCase::IgnoreCase)) { ForceModule(M); return true; }
	UE_LOG(LogTemp, Warning, TEXT("FC: ForcePattern '%s' not supported by %s (FanSweep, MaskThrow, DrumStomp, RibbonLunge, FanToss, CallResponse, ShardThrow, DoubleTime, FinalDance)"), *Name, *Kit.DisplayName);
	return true;  // never fall through to the Nekormancer step machine (it is not ticked for this boss)
}

void AFCTalchumBoss::ForceModule(EMod M)
{
	if (IsStaggered()) EndStagger();
	ClearStrikes();
	for (int32 i = 0; i < 2; ++i)
	{
		FFCTelegraph::Remove(SweepZoneId[i]); SweepZoneId[i] = 0;
		if (HandSt[i] != EHand::Rest) { HandSt[i] = EHand::Rest; HandT[i] = 0.f; SetHandTilt(i, 0.f); SetPartTint(FLinearColor::White, i == 0, i == 1); }
	}
	FFCTelegraph::Remove(LungeZoneId); LungeZoneId = 0;
	PendingSweepHand = -1; LungeT = -1.f;
	if (M == EMod::FinalDance && bPhase2 && !bDesperationDone) { bDesperationPending = false; bDesperationActive = true; }
	// Re-sync the jangdan so that now is the module's first beat.
	bBeatRunning = true; BeatClock = 0.f; ++BeatIndex;
	StartModule(M);
	RunModuleBeat(0);
	ModBeat = 1;
}

// ------------------------------------------------------------------ beat clock
void AFCTalchumBoss::UpdateAI(float Dt)
{
	if (IsDead())
	{
		// Glide the hands home so the curtain-call bow starts from the rest pose.
		for (int32 i = 0; i < 2; ++i)
		{
			HX[i] = FMath::FInterpTo(HX[i], RestX(i), Dt, 6.f);
			HZ[i] = FMath::FInterpTo(HZ[i], HandHeight, Dt, 6.f);
			HandBobMul[i] = FMath::FInterpTo(HandBobMul[i], 1.f, Dt, 6.f);
			SetHandTilt(i, 0.f);
		}
		return;
	}
	if (bDormant) { bBeatRunning = false; BeatClock = 0.f; return; }
	AtkT += Dt;
	TickStrikes();
	TickHands(Dt);
	if (IsDead() || bPhaseTrans || IsStaggered()) return;  // a parried sweep / toss can finish, gate or stagger the boss inside TickHands
	TickLunge(Dt);
	bHoldHandOff = false;
	for (int32 i = 0; i < 2; ++i) if (HandSt[i] == EHand::Raise || HandSt[i] == EHand::Sweep || HandSt[i] == EHand::Toss || HandSt[i] == EHand::Slam || HandSt[i] == EHand::Stun) bHoldHandOff = true;
	if (bPhase2)  // audience lights pulse on every beat after the crack (research 6.2)
	{
		LightPulse = FMath::Max(0.f, LightPulse - Dt * 3.f);
		AFCStageShow::SetFightLight(1.f + 0.35f * LightPulse, 1.f);
	}
	if (!bBeatRunning) { bBeatRunning = true; BeatClock = 0.f; ++BeatIndex; OnBeat(); return; }
	BeatClock += Dt;
	for (int32 Guard = 0; Guard < 4 && BeatClock >= GetCurrentBeatPeriod() && !IsDead() && !bPhaseTrans && !IsStaggered(); ++Guard)
	{
		BeatClock -= GetCurrentBeatPeriod();
		++BeatIndex;
		OnBeat();
	}
}

int32 AFCTalchumBoss::PickRestHand(int32 Preferred) const
{
	Preferred = FMath::Clamp(Preferred, 0, 1);
	if (HandSt[Preferred] == EHand::Rest) return Preferred;
	if (HandSt[1 - Preferred] == EHand::Rest) return 1 - Preferred;
	return -1;
}

AFCTalchumBoss::EMod AFCTalchumBoss::NextModule()
{
	if (bDesperationPending) { bDesperationPending = false; bDesperationActive = true; return EMod::FinalDance; }
	if (bShardDemo) return EMod::ShardThrow;
	if (ModulesDone == 0) return EMod::FanSweep;  // open with the known read
	if (TBag.Num() == 0)
	{
		if (!bPhase2) TBag = { EMod::FanSweep, EMod::DrumStomp, EMod::RibbonLunge, EMod::FanToss, EMod::CallResponse };
		else TBag = { EMod::FanSweep, EMod::DrumStomp, EMod::RibbonLunge, EMod::ShardThrow, EMod::DoubleTime };
		for (int32 i = TBag.Num() - 1; i > 0; --i) TBag.Swap(i, FMath::RandRange(0, i));
		if (TBag.Num() > 1 && TBag.Last() == LastMod) TBag.Swap(TBag.Num() - 1, 0);  // never the same module twice in a row
	}
	return TBag.Pop();
}

void AFCTalchumBoss::StartModule(EMod M)
{
	Mod = M; LastMod = M; ModBeat = 0; ++ModulesDone;
	bOpen = false; OpeningMul = 1.f; SinkTarget = 0.f; bLowHands = false;
	switch (M)
	{
	case EMod::FanSweep: ModLen = 4; break;
	case EMod::DrumStomp: ModLen = 5; break;
	case EMod::RibbonLunge: ModLen = 4; break;
	case EMod::FanToss: ModLen = 4; break;
	case EMod::CallResponse: ModLen = 5; break;
	case EMod::ShardThrow: ModLen = 4; break;
	case EMod::DoubleTime: ModLen = 7; break;
	case EMod::FinalDance: ModLen = 13; break;  // 8 lane beats, then a 5-beat (3 s) bare-face opening
	default: ModLen = 4; break;
	}
}

void AFCTalchumBoss::OnBeat()
{
	if (Mod == EMod::None || ModBeat >= ModLen) StartModule(NextModule());
	RunModuleBeat(ModBeat);
	++ModBeat;
	if (bPhase2) LightPulse = 1.f;
	PunchVel -= ModBeat == 1 ? 0.9f : 0.35f;  // the dancer keeps time: small body squash on every beat
}

/** One beat of the current module. Every telegraph is a whole number of beats; every hit lands on a beat. */
void AFCTalchumBoss::RunModuleBeat(int32 B)
{
	const float V = DrumVolume, Per = GetCurrentBeatPeriod();
	const float F = FloorZ(), Y = PlaneY();
	AFCPencilCharacter* P = FCTalchum::GetPencil(this);
	const float PX = P ? P->GetActorLocation().X : GetBodyCenter().X - 1000.f;
	bool bSound = false;
	auto Drum = [&](const TCHAR* N, float Vol) { FFCSound::PlayOne2D(this, N, V * Vol, 1.f); bSound = true; };
	auto Raise = [&]()
	{
		const int32 I = PickRestHand(NextSweepHand);
		if (I < 0) return;
		NextSweepHand = 1 - I; ModHand = I;
		BeginRaise(I);
		Drum(TEXT("kor_kkwaenggwari"), 1.f);
	};
	auto Sweep = [&]()
	{
		if (HandSt[ModHand] == EHand::Raise) { BeginSweep(ModHand); Drum(TEXT("kor_buk"), 1.f); Drum(TEXT("kor_janggu_deong"), 0.6f); }
	};
	auto Stomp = [&](int32 HitInBeats)
	{
		const float BX = GetBodyCenter().X;
		AddStrike(FFCZone::MakeRect(BX - StompHalfW, BX + StompHalfW, F, F + SweepHitHeight, 1.f, 0.2f, Y, 2), BeatAt(HitInBeats), 0.2f, FVector(PX >= BX ? 1.f : -1.f, 0.f, 0.5f));
	};
	auto Shock = [&]()
	{
		Drum(TEXT("kor_jing"), 1.f);
		FFCSound::PlayAt(this, TEXT("hit_l_thud"), 5, GetBodyCenter(), 0.9f, 0.7f);
		if (P) P->AddCameraShake(18.f, 0.3f);
		PunchVel -= 5.f;
	};

	switch (Mod)
	{
	case EMod::FanSweep:
		if (B == 0) Raise();
		else if (B == 2) Sweep();
		else if (B == 3) bOpen = true;
		break;
	case EMod::DrumStomp:
		if (B == 0) Stomp(3);
		if (B <= 2) { Drum(TEXT("kor_buk"), 1.f); PunchVel -= 2.5f; FlashV = FMath::Max(FlashV, 0.4f); FlashRate = 3.f; }  // the drum skin "glows" on 1-2-3
		else if (B == 3) Shock();
		else if (B == 4) bOpen = true;  // breather after the shockwave
		break;
	case EMod::RibbonLunge:
		if (B == 0)
		{
			const float A = GetActorLocation().X;
			LungeDir = PX >= GetBodyCenter().X ? 1.f : -1.f;
			const float FrontFrom = A + DriftX + LungeDir * LungeFront;
			const float Dest = FMath::Clamp(PX + LungeDir * LungePast - LungeDir * LungeFront - A, -LungeRange, LungeRange);
			const float FrontTo = A + Dest + LungeDir * LungeFront;
			AtkX[0] = Dest;
			LungeZone = FFCZone::MakeRect(FMath::Min(FrontFrom, FrontTo) - LungeHalfW, FMath::Max(FrontFrom, FrontTo) + LungeHalfW, F, F + SweepHitHeight, Per, Per * 0.8f + 0.05f, Y, LungeDir > 0.f ? 1 : -1);
			FFCTelegraph::Remove(LungeZoneId);
			LungeZoneId = FFCTelegraph::Add(this, LungeZone);
			AnticTarget = -LungeDir * 60.f;  // leans back (sleeve ribbons stretch)
			bLowHands = true;
			Drum(TEXT("kor_kkwaenggwari"), 1.f);
		}
		else if (B == 1)
		{
			LungeT = 0.f; LungeDur = Per * 0.8f; bLungeHit = false;
			LungePrevFront = GetActorLocation().X + DriftX + LungeDir * LungeFront;
			StartDrift(AtkX[0], LungeDur);
			AnticTarget = 0.f; PunchVel -= 4.f;
			Drum(TEXT("kor_buk"), 1.f);
		}
		else if (B == 3) { bOpen = true; bLowHands = false; }  // stops at the far end, open
		break;
	case EMod::FanToss:
		if (B == 0)
		{
			const int32 I = PickRestHand(NextSweepHand);
			if (I >= 0) { NextSweepHand = 1 - I; ModHand = I; BeginToss(I); Drum(TEXT("kor_kkwaenggwari"), 1.f); }
		}
		else if (B == 1) Drum(TEXT("kor_buk"), 0.8f);
		else if (B == 3) bOpen = true;
		break;
	case EMod::CallResponse:
		if (B <= 2) { Drum(TEXT("kor_janggu_ta"), 1.2f); PunchVel -= 1.5f; FlashV = FMath::Max(FlashV, 0.3f); FlashRate = 4.f; }  // the call
		else if (B == 3)
		{
			bSound = true;  // the response is SILENCE: the mask pulses, the boss is wide open (x OpeningBonusMul)
			bOpen = true; OpeningMul = Tuning.OpeningBonusMul;
			FlashV = 0.8f; FlashRate = 1.5f; PunchVel -= 4.f;
		}
		else if (B == 4) Drum(TEXT("kor_janggu_kung"), 0.3f);
		break;
	case EMod::ShardThrow:
		if (bShardDemo)
		{
			if (B == 0) { ThrowMask(NextMaskHand, true, 2.f); NextMaskHand = 1 - NextMaskHand; }  // slow demo: one gold shard, 2-beat telegraph
			else if (B == 3) { bOpen = true; bShardDemo = false; }
		}
		else
		{
			if (B <= 2) { ThrowMask(NextMaskHand, B == 1, 1.f); NextMaskHand = 1 - NextMaskHand; }  // middle shard gold
			else if (B == 3) bOpen = true;
		}
		break;
	case EMod::DoubleTime:
		if (B == 0) Raise();
		else if (B == 2) Sweep();
		else if (B == 3) { Stomp(2); Drum(TEXT("kor_buk"), 1.f); }  // stomp lane appears only after the sweep lane is gone
		else if (B == 4) Drum(TEXT("kor_buk"), 1.f);
		else if (B == 5) Shock();
		else if (B == 6) bOpen = true;
		break;
	case EMod::FinalDance:
		if (B == 0)
		{
			UFCHUDWidget::NotifyBanner(TEXT("FINAL DANCE!"));
			DanceCenterX = PX;
			DanceOrder = { 0, 1, 2, 3, 3, 2, 1, 0 };
			if (FMath::RandBool()) for (int32& L : DanceOrder) L = 3 - L;
			FlashV = 1.f; FlashRate = 2.f;
		}
		if (B < 8 && DanceOrder.IsValidIndex(B))
		{
			const float Cx = DanceCenterX + (DanceOrder[B] - 1.5f) * LaneW;
			AddStrike(FFCZone::MakeRect(Cx - LaneW * 0.5f, Cx + LaneW * 0.5f, F, F + LaneH, 1.f, 0.2f, Y, 3), BeatAt(1), 0.2f, FVector(PX >= Cx ? 1.f : -1.f, 0.f, 0.4f));
			const int32 H = B % 2;
			if (HandSt[H] == EHand::Rest || HandSt[H] == EHand::Return) BeginSlam(H, Cx);
			Drum(TEXT("kor_buk"), 1.f);
		}
		else if (B == 8)
		{
			FinishDesperation();  // gate released: the bare-face opening counts
			bOpen = true; OpeningMul = Tuning.OpeningBonusMul; SinkTarget = -60.f;
			Drum(TEXT("kor_jing"), 1.f);
			FlashV = 1.f; FlashRate = 1.f;
		}
		else if (B > 8) { bOpen = true; OpeningMul = Tuning.OpeningBonusMul; SinkTarget = -60.f; bSound = true; }
		break;
	default: break;
	}
	// Default percussion: deong on the module's first beat, kung after.
	if (!bSound)
	{
		if (B == 0) FFCSound::PlayOne2D(this, TEXT("kor_janggu_deong"), V, 1.f);
		else FFCSound::PlayOne2D(this, TEXT("kor_janggu_kung"), V * (bOpen ? 0.4f : 0.8f), 1.f);
	}
}

// ------------------------------------------------------------------ hands
float AFCTalchumBoss::HandArtWorldX(int32 I) const
{
	return GetActorLocation().X + HX[I] + HandOffX[I] + HandArtBottomOffset(I).X;  // hands never mirror (Side = 1 in the base Tick)
}

FVector AFCTalchumBoss::HandArtCenterWorld(int32 I) const
{
	const FVector A = GetActorLocation(), Off = HandArtBottomOffset(I);
	const FVector2D HS = HandArtHalfSize(I);
	return FVector(A.X + HX[I] + HandOffX[I] + Off.X, PlaneY(), A.Z + HZ[I] + HandOffZ[I] + Off.Z + HS.Y);
}

void AFCTalchumBoss::PlaceHandArtCenter(int32 I, const FVector& W)
{
	const FVector A = GetActorLocation(), Off = HandArtBottomOffset(I);
	const FVector2D HS = HandArtHalfSize(I);
	HX[I] = W.X - A.X - HandOffX[I] - Off.X;
	HZ[I] = W.Z - A.Z - HandOffZ[I] - (Off.Z + HS.Y);
	HandBobMul[I] = 0.f;
}

void AFCTalchumBoss::SetHandTilt(int32 I, float Deg)
{
	if (FMath::IsNearlyEqual(HandTilt[I], Deg, 0.01f)) return;
	HandTilt[I] = Deg;
	if (UFCSpriteComponent* H = I == 0 ? HandA.Get() : HandB.Get()) H->SetTiltDeg(Deg);
}

FFCZone AFCTalchumBoss::MakeSweepZone(int32 I) const
{
	const float X0 = LockArtX[I], X1 = X0 + SweepDirX[I] * SweepReach, F = FloorZ();
	return FFCZone::MakeRect(FMath::Min(X0, X1) - SweepHitHalfW, FMath::Max(X0, X1) + SweepHitHalfW, F, F + SweepHitHeight, 2.f * GetCurrentBeatPeriod(), SweepDur + 0.05f, PlaneY(), SweepDirX[I] > 0.f ? 1 : -1);
}

void AFCTalchumBoss::BeginRaise(int32 I)
{
	HandSt[I] = EHand::Raise; HandT[I] = 0.f;
	PendingSweepHand = I;
	const AFCPencilCharacter* P = FCTalchum::GetPencil(this);
	const float PX = P ? P->GetActorLocation().X : GetActorLocation().X - 1000.f;
	SweepDirX[I] = PX >= GetBodyCenter().X ? 1.f : -1.f;  // sweep travels from the boss side through the player
	LockArtX[I] = PX - SweepDirX[I] * SweepLead;
	SweepZone[I] = MakeSweepZone(I);
	FFCTelegraph::Remove(SweepZoneId[I]);
	SweepZoneId[I] = FFCTelegraph::Add(this, SweepZone[I]);  // 2-beat wind-up: full exactly when the sweep starts
}

void AFCTalchumBoss::BeginSweep(int32 I)
{
	HandSt[I] = EHand::Sweep; HandT[I] = 0.f;
	PendingSweepHand = -1;
	SwFromX[I] = HX[I]; SwFromZ[I] = HZ[I];
	SwToX[I] = HX[I] + SweepDirX[I] * SweepReach;
	PrevArtX[I] = HandArtWorldX(I);
	bSweepResolved[I] = false;
	SetPartTint(FLinearColor::White, I == 0, I == 1);
	if (AFCPencilCharacter* P = FCTalchum::GetPencil(this)) P->AddCameraShake(8.f, 0.15f);
}

void AFCTalchumBoss::BeginStun(int32 I)
{
	HandSt[I] = EHand::Stun; HandT[I] = 0.f;
	FFCTelegraph::Remove(SweepZoneId[I]); SweepZoneId[I] = 0;
	SetPartTint(FCTalchum::StunCol, I == 0, I == 1);
}

void AFCTalchumBoss::BeginReturn(int32 I)
{
	HandSt[I] = EHand::Return; HandT[I] = 0.f;
	RetFromX[I] = HX[I]; RetFromZ[I] = HZ[I];
	SetPartTint(FLinearColor::White, I == 0, I == 1);
	SetHandTilt(I, 0.f);
}

void AFCTalchumBoss::BeginToss(int32 I)
{
	const float Per = GetCurrentBeatPeriod();
	HandSt[I] = EHand::Toss; HandT[I] = -Per;  // one beat of wind-up (fan raised to the chest, gold)
	bTossResolved[I] = false;
	const AFCPencilCharacter* P = FCTalchum::GetPencil(this);
	const FVector A = GetActorLocation();
	TossFrom[I] = FVector(A.X + RestX(I) * 0.5f + HandOffX[I], PlaneY(), A.Z + HandHeight + 120.f);
	const FVector PL = P ? P->GetActorLocation() : TossFrom[I] + FVector(-1500.f, 0.f, -600.f);
	FVector D = FVector(PL.X - TossFrom[I].X, 0.f, PL.Z - TossFrom[I].Z).GetSafeNormal();
	if (D.IsNearlyZero()) D = FVector(-1.f, 0.f, 0.f);
	TossTo[I] = FVector(PL.X, PlaneY(), PL.Z) + D * TossPast;
	PrevTossPt[I] = TossFrom[I];
	FFCTelegraph::Remove(SweepZoneId[I]);
	SweepZoneId[I] = FFCTelegraph::Add(this, FFCZone::MakeBeam(TossFrom[I], TossTo[I], TossRadius, Per, 2.f * Per, PlaneY(), true));  // gold: parry it
}

void AFCTalchumBoss::BeginSlam(int32 I, float WorldX)
{
	HandSt[I] = EHand::Slam; HandT[I] = 0.f;
	SlamX[I] = WorldX;
	RetFromZ[I] = HZ[I];
	SetPartTint(FCTalchum::Accent, I == 0, I == 1);
}

void AFCTalchumBoss::ThrowMask(int32 I, bool bGold, float BeatsTelegraph)
{
	AFCPencilCharacter* P = FCTalchum::GetPencil(this);
	if (!P || !GetWorld()) return;
	const FVector A = GetActorLocation(), Off = HandArtBottomOffset(I), PL = P->GetActorLocation();
	const FVector Spawn(A.X + HX[I] + HandOffX[I] + Off.X, PL.Y + 40.f, A.Z + HZ[I] + HandOffZ[I] + Off.Z + 120.f);
	FVector Dir = FVector(PL.X - Spawn.X, 0.f, PL.Z - Spawn.Z).GetSafeNormal();
	if (Dir.IsNearlyZero()) Dir = FVector(-1.f, 0.f, 0.f);
	const FVector Target = FVector(PL.X, Spawn.Y, PL.Z) + Dir * 400.f;  // line ends a bit past the player; the shard flies on from there
	FFCCatOpts O; O.bParryable = bGold;
	SpawnCat(Spawn, Target, FMath::Max(0.2f, BeatsTelegraph) * GetCurrentBeatPeriod(), O);
	ThrowFlash[I] = 1.f;
	LastMaskTime = Time;
}

void AFCTalchumBoss::CheckSweepContact(int32 I)
{
	AFCPencilCharacter* P = FCTalchum::GetPencil(this);
	const float Cur = HandArtWorldX(I);
	const float Prev = PrevArtX[I];
	PrevArtX[I] = Cur;
	if (!P || bSweepResolved[I]) return;
	// [H6] the swept fan band, clipped to the drawn lane: the hit can never land outside the shown zone.
	FFCZone Z = SweepZone[I];
	Z.Min.X = FMath::Max(Z.Min.X, FMath::Min(Prev, Cur) - SweepHitHalfW);
	Z.Max.X = FMath::Min(Z.Max.X, FMath::Max(Prev, Cur) + SweepHitHalfW);
	if (Z.Min.X > Z.Max.X || !FFCTelegraph::Overlaps(Z, P)) return;  // missed, or jumped over the fan

	const FVector PL = P->GetActorLocation();
	const float Floor = FloorZ();
	float ParryStagger = 0.f;
	if (P->Swing && P->Swing->IsParryWindowActive() && P->Swing->TryParry(this, ParryStagger))
	{
		bSweepResolved[I] = true;
		const FVector HitPt(PL.X, PL.Y, Floor + 80.f);
		P->TriggerImpactFrame(HitPt);
		UE_LOG(LogTemp, Log, TEXT("FC: FAN SWEEP PARRIED (hand %d)"), I);
		CatImpact(HitPt, FVector(-SweepDirX[I], 0.f, 0.f));  // reflected damage + large juice, like a parried cat
		if (!IsDead()) BeginStun(I);
		return;
	}
	if (P->TakeHit(1, FVector(SweepDirX[I], 0.f, 0.f)))
	{
		bSweepResolved[I] = true;
		P->AddCameraKick(FVector(SweepDirX[I], 0.f, 0.f), 30.f);
		UE_LOG(LogTemp, Log, TEXT("FC: fan sweep hit player"));
	}
}

void AFCTalchumBoss::CheckTossContact(int32 I, const FVector& Pt)
{
	AFCPencilCharacter* P = FCTalchum::GetPencil(this);
	const FVector Prev = PrevTossPt[I];
	PrevTossPt[I] = Pt;
	if (!P || bTossResolved[I] || !FFCTelegraph::PlayerTouchesSegment(P, Prev, Pt, TossRadius)) return;
	const FVector D = (Pt - Prev).GetSafeNormal();
	float ParryStagger = 0.f;
	if (P->Swing && P->Swing->IsParryWindowActive() && P->Swing->TryParry(this, ParryStagger))
	{
		bTossResolved[I] = true;
		P->TriggerImpactFrame(Pt);
		UE_LOG(LogTemp, Log, TEXT("FC: FAN TOSS PARRIED (hand %d)"), I);
		CatImpact(GetBodyCenter(), -D, -1.f, Tuning.ReflectStagger * 1.5f);  // the fan goes home: fixed damage + a big stagger chunk
		if (!IsDead()) BeginStun(I);
		return;
	}
	if (P->TakeHit(1, FVector(D.X >= 0.f ? 1.f : -1.f, 0.f, 0.3f)))
	{
		bTossResolved[I] = true;
		P->AddCameraKick(FVector(D.X, 0.f, 0.f), 25.f);
		UE_LOG(LogTemp, Log, TEXT("FC: fan toss hit player"));
	}
}

void AFCTalchumBoss::TickLunge(float Dt)
{
	if (LungeT < 0.f) return;
	LungeT += Dt;
	AFCPencilCharacter* P = FCTalchum::GetPencil(this);
	const float Front = GetActorLocation().X + DriftX + LungeDir * LungeFront;
	if (P && !bLungeHit)
	{
		FFCZone Z = LungeZone;  // leading edge swept this frame, clipped to the drawn path
		Z.Min.X = FMath::Max(Z.Min.X, FMath::Min(LungePrevFront, Front) - LungeHalfW);
		Z.Max.X = FMath::Min(Z.Max.X, FMath::Max(LungePrevFront, Front) + LungeHalfW);
		if (Z.Min.X <= Z.Max.X && FFCTelegraph::Overlaps(Z, P) && P->TakeHit(1, FVector(LungeDir, 0.f, 0.3f)))
		{
			bLungeHit = true;
			P->AddCameraKick(FVector(LungeDir, 0.f, 0.f), 30.f);
			UE_LOG(LogTemp, Log, TEXT("FC: ribbon lunge hit player"));
		}
	}
	LungePrevFront = Front;
	if (LungeT >= LungeDur + 0.05f) LungeT = -1.f;
}

void AFCTalchumBoss::TickHands(float Dt)
{
	const AFCPencilCharacter* P = FCTalchum::GetPencil(this);
	const FVector A = GetActorLocation();
	const float Period = GetCurrentBeatPeriod();
	for (int32 i = 0; i < 2 && !IsDead(); ++i)
	{
		HandT[i] += Dt;
		const float PrevFlash = ThrowFlash[i];
		ThrowFlash[i] = FMath::Max(0.f, ThrowFlash[i] - Dt / FMath::Max(0.05f, Period));
		const FVector Off = HandArtBottomOffset(i);
		switch (HandSt[i])
		{
		case EHand::Rest:
		{
			HX[i] = FMath::FInterpTo(HX[i], RestX(i), Dt, 4.f);
			HZ[i] = FMath::FInterpTo(HZ[i], bLowHands ? HandZForBotZ(i, 20.f) : HandHeight, Dt, 4.f);
			HandBobMul[i] = FMath::FInterpTo(HandBobMul[i], bLowHands ? 0.2f : 1.f, Dt, 6.f);
			if (PrevFlash > 0.f)  // the throwing hand glows for one beat (the shard's telegraph), ends exactly on white
				SetPartTint(FMath::Lerp(FLinearColor::White, FCTalchum::Accent, ThrowFlash[i]), i == 0, i == 1);
			break;
		}
		case EHand::Raise:  // two beats: raise + track the player for the first beat (lane follows), then lock; pulse
		{
			if (HandT[i] < Period && P)
			{
				LockArtX[i] = P->GetActorLocation().X - SweepDirX[i] * SweepLead;
				SweepZone[i] = MakeSweepZone(i);
				FFCTelegraph::Update(SweepZoneId[i], SweepZone[i]);
			}
			HX[i] = FMath::FInterpTo(HX[i], LockArtX[i] - A.X - HandOffX[i] - Off.X, Dt, 9.f);
			HZ[i] = FMath::FInterpTo(HZ[i], HandHeight + TelegraphRaise, Dt, 10.f);
			HandBobMul[i] = FMath::FInterpTo(HandBobMul[i], 0.f, Dt, 12.f);
			const float Al = FMath::Clamp(HandT[i] / (2.f * Period), 0.f, 1.f);
			const float Pulse = 0.5f + 0.5f * FMath::Sin(HandT[i] * (14.f + 30.f * Al));
			SetPartTint(FMath::Lerp(FLinearColor::White, FCTalchum::Accent, 0.4f + 0.6f * Pulse), i == 0, i == 1);
			SetHandTilt(i, -SweepDirX[i] * 14.f * FCTalchum::Smooth01(Al));  // wind-up lean
			if (HandT[i] > 3.f * Period) BeginReturn(i);  // safety: the module never swept
			break;
		}
		case EHand::Sweep:
		{
			const float Al = FMath::Clamp(HandT[i] / FMath::Max(0.05f, SweepDur), 0.f, 1.f);
			HX[i] = FMath::Lerp(SwFromX[i], SwToX[i], Al);                                            // constant speed across the lane
			HZ[i] = FMath::Lerp(SwFromZ[i], HandZForBotZ(i, SweepArtBottomZ), FCTalchum::Smooth01(Al / 0.15f));   // slams down in the first 15%
			HandBobMul[i] = 0.f;
			SetHandTilt(i, SweepDirX[i] * 10.f * (1.f - Al));
			if (Al >= 0.1f) CheckSweepContact(i); else PrevArtX[i] = HandArtWorldX(i);
			if (IsDead()) return;
			if (HandSt[i] == EHand::Sweep && Al >= 1.f) BeginReturn(i);
			break;
		}
		case EHand::Stun:  // parried: the fan stays down, wobbling, open to free hits
		{
			const float Al = FMath::Clamp(HandT[i] / FMath::Max(0.05f, StunTime), 0.f, 1.f);
			HandBobMul[i] = 0.f;
			SetHandTilt(i, 12.f * FMath::Sin(HandT[i] * 25.f) * (1.f - Al));
			if (Al >= 1.f) BeginReturn(i);
			break;
		}
		case EHand::Return:
		{
			const float Al = FMath::Clamp(HandT[i] / FMath::Max(0.05f, ReturnTime), 0.f, 1.f), S = FCTalchum::Smooth01(Al);
			HX[i] = FMath::Lerp(RetFromX[i], RestX(i), S);
			HZ[i] = FMath::Lerp(RetFromZ[i], HandHeight, S);
			HandBobMul[i] = S;
			if (Al >= 1.f) { HandSt[i] = EHand::Rest; HandT[i] = 0.f; }
			break;
		}
		case EHand::Toss:
		{
			const float T = HandT[i];
			if (T < 0.f)  // wind-up: fan to the chest, gold pulse
			{
				const FVector Cur = HandArtCenterWorld(i);
				PlaceHandArtCenter(i, FMath::VInterpTo(Cur, TossFrom[i], Dt, 10.f));
				const float Pulse = 0.5f + 0.5f * FMath::Sin(T * 30.f);
				SetPartTint(FMath::Lerp(FLinearColor::White, FCTalchum::Gold, 0.5f + 0.5f * Pulse), i == 0, i == 1);
				SetHandTilt(i, 20.f * FMath::Sin(T * 12.f));
			}
			else if (T < 2.f * Period)  // out (1 beat) and back (1 beat) along the drawn beam, constant speed
			{
				const bool bOut = T < Period;
				const float Al = bOut ? T / Period : (T - Period) / Period;
				const FVector Pt = bOut ? FMath::Lerp(TossFrom[i], TossTo[i], Al) : FMath::Lerp(TossTo[i], TossFrom[i], Al);
				PlaceHandArtCenter(i, Pt);
				SetHandTilt(i, FMath::Fmod(T * 900.f, 360.f));  // the fan spins
				SetPartTint(FCTalchum::Gold, i == 0, i == 1);
				CheckTossContact(i, Pt);
				if (IsDead()) return;
			}
			else { FFCTelegraph::Remove(SweepZoneId[i]); SweepZoneId[i] = 0; BeginReturn(i); }
			break;
		}
		case EHand::Slam:  // final dance: over the lane for 70% of the beat, then down onto it exactly on the next beat
		{
			const float Al = HandT[i] / Period;
			HandBobMul[i] = 0.f;
			HX[i] = FMath::FInterpTo(HX[i], HXForArtWorldX(i, SlamX[i]), Dt, 14.f);
			if (Al < 0.7f) { HZ[i] = FMath::FInterpTo(HZ[i], HandZForBotZ(i, 450.f), Dt, 10.f); RetFromZ[i] = HZ[i]; }
			else if (Al < 1.f) HZ[i] = FMath::Lerp(RetFromZ[i], HandZForBotZ(i, 0.f), (Al - 0.7f) / 0.3f);
			else if (Al < 1.35f) HZ[i] = HandZForBotZ(i, 0.f);
			else BeginReturn(i);
			break;
		}
		}
	}
}
