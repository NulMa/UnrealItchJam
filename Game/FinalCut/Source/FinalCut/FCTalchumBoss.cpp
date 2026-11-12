#include "FCTalchumBoss.h"
#include "FCSpriteComponent.h"
#include "FCCat.h"
#include "FCPencilCharacter.h"
#include "FCSwingComponent.h"
#include "FCSound.h"
#include "FCHUDWidget.h"
#include "Components/CapsuleComponent.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "DrawDebugHelpers.h"

// Unique names: this file may be merged into a unity translation unit with FCNekormancerProp.cpp.
namespace FCTalchum
{
const FLinearColor Accent(1.f, 0.3f, 0.02f, 1.f);   // same telegraph accent as the Nekormancer
const FLinearColor StunCol(0.6f, 1.f, 1.f, 1.f);    // same cyan as a parried cat
inline float Smooth01(float A) { A = FMath::Clamp(A, 0.f, 1.f); return A * A * (3.f - 2.f * A); }
inline AFCPencilCharacter* GetPencil(const UObject* WCO) { return Cast<AFCPencilCharacter>(UGameplayStatics::GetPlayerPawn(WCO, 0)); }
}

AFCTalchumBoss::AFCTalchumBoss()
{
	bAltRects = true;
	HandSpread = 380.f;  // fan-hand art sits at the outer edge of its 256 px frame: pull the anchors in so both fans stay on screen
	Kit.Body = TEXT("Malttugi_Body");
	Kit.BodyFill = FLinearColor(0.21f, 0.035f, 0.025f, 1.f);  // deep red: the malttugi mask/costume reads red against the grey set
	Kit.BodyPhase2 = TEXT("Malttugi_BodyCrack");
	Kit.HandA = TEXT("Malttugi_HandA");
	Kit.HandB = TEXT("Malttugi_HandB");
	// Baits stay the Nekormancer sheets (hidden, kit has no baits) so the sprite components keep a valid size.
	Kit.Dead = TEXT("Malttugi_Dead");
	Kit.ProjectileA = TEXT("Malttugi_Mask");
	Kit.ProjectileB = FString();  // reflected shard keeps the same sheet (tinted cyan by the cat code)
	Kit.bCatProjectile = false;
	Kit.bHasBaits = false;
	Kit.DisplayName = TEXT("MALTTUGI");
	Kit.Subtitle = TEXT("the Masked Jester");
	Kit.FightMusic = TEXT("bgm_madang");
	Kit.PhaseBanner = TEXT("MASK CRACK!");
}

// ------------------------------------------------------------------ hooks
void AFCTalchumBoss::OnResetBoss()
{
	BeatIndex = -1; BeatClock = 0.f; bBeatRunning = false;
	PendingSweepHand = -1; NextSweepHand = 0; NextMaskHand = 0; LastMaskTime = -100.f;
	for (int32 i = 0; i < 2; ++i)
	{
		HandSt[i] = EHand::Rest; HandT[i] = 0.f; ThrowFlash[i] = 0.f; bSweepResolved[i] = false;
		SetHandTilt(i, 0.f);
	}
}

void AFCTalchumBoss::OnPhase2()
{
	Super::OnPhase2();  // log + "MASK CRACK!" banner
	// Mask crack: cracked body sheet (falls back to keeping the current body if the crack art is missing).
	if (UTexture2D* T = LoadKitTex(Kit.BodyPhase2, *Kit.Body)) Body->SetSprite(T, 4, 0.f);
	const FVector BC = GetBodyCenter();
	FFCSound::PlayAt(this, TEXT("hit_l_thud"), 5, BC, 1.f, 0.7f);
	FFCSound::PlayOne2D(this, TEXT("kor_buk"), 1.f, 0.8f);
	if (AFCPencilCharacter* P = FCTalchum::GetPencil(this))
	{
		if (P->Swing) P->Swing->PlayTimeFx(P->Swing->HitStopLarge * 1.5f, true);
		if (!P->bReducedEffects) UFCHUDWidget::NotifyImpactFrame(BC);  // direct notify: the crack must flash even right after another impact frame
		P->AddCameraShake(P->Swing ? P->Swing->ShakeLarge : 28.f, 0.5f);
	}
	PunchVel -= 6.f; FlashV = 1.f; FlashRate = 3.f;
	UE_LOG(LogTemp, Log, TEXT("FC: MALTTUGI mask crack -> tempo %.2f s/beat"), GetCurrentBeatPeriod());
}

FString AFCTalchumBoss::PatternNameImpl() const
{
	if (IsDead()) return TEXT("Dead");
	if (bDormant) return TEXT("Idle");
	for (int32 i = 0; i < 2; ++i) if (HandSt[i] == EHand::Sweep) return TEXT("FanSweep");
	for (int32 i = 0; i < 2; ++i) if (HandSt[i] == EHand::Raise) return TEXT("FanTelegraph");
	for (int32 i = 0; i < 2; ++i) if (HandSt[i] == EHand::Stun) return TEXT("FanStunned");
	if (Time - LastMaskTime < 1.2f) return TEXT("MaskThrow");
	return TEXT("Idle");
}

bool AFCTalchumBoss::ForcePatternImpl(const FString& Name)
{
	if (Name.Equals(TEXT("FanSweep"), ESearchCase::IgnoreCase))
	{
		const int32 I = PickRestHand(NextSweepHand);
		if (I < 0) { UE_LOG(LogTemp, Warning, TEXT("FC: ForcePattern FanSweep: no hand at rest")); return true; }
		// Re-sync the jangdan so that now is beat 4 and the sweep lands on the next downbeat.
		bBeatRunning = true; BeatClock = 0.f;
		BeatIndex = FMath::Max(0, BeatIndex / 4) * 4 + 3;
		NextSweepHand = 1 - I;
		BeginRaise(I);
		FFCSound::PlayOne2D(this, TEXT("kor_kkwaenggwari"), DrumVolume, 1.f);
		return true;
	}
	if (Name.Equals(TEXT("MaskThrow"), ESearchCase::IgnoreCase)) { ThrowMask(NextMaskHand); NextMaskHand = 1 - NextMaskHand; return true; }
	UE_LOG(LogTemp, Warning, TEXT("FC: ForcePattern '%s' not supported by MALTTUGI (FanSweep, MaskThrow)"), *Name);
	return true;  // never fall through to the Nekormancer step machine (it is not ticked for this boss)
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
	TickHands(Dt);
	if (IsDead()) return;  // a parried sweep can finish the boss inside TickHands
	if (!bBeatRunning) { bBeatRunning = true; BeatClock = 0.f; ++BeatIndex; OnBeat(); return; }
	BeatClock += Dt;
	for (int32 Guard = 0; Guard < 4 && BeatClock >= GetCurrentBeatPeriod() && !IsDead(); ++Guard)
	{
		BeatClock -= GetCurrentBeatPeriod();
		++BeatIndex;
		OnBeat();
	}
}

bool AFCTalchumBoss::WantsSweepInCycle(int32 Cycle) const
{
	if (!bPhase2) return Cycle >= 1;  // every cycle after the first (3 s apart at 80 BPM)
	return (Cycle % 2) == 0;          // after the crack: even cycles sweep, odd cycles throw mask shards
}

int32 AFCTalchumBoss::PickRestHand(int32 Preferred) const
{
	Preferred = FMath::Clamp(Preferred, 0, 1);
	if (HandSt[Preferred] == EHand::Rest) return Preferred;
	if (HandSt[1 - Preferred] == EHand::Rest) return 1 - Preferred;
	return -1;
}

void AFCTalchumBoss::OnBeat()
{
	const int32 B = BeatIndex % 4, C = BeatIndex / 4;
	const float V = DrumVolume;
	bool bSweepHit = false;
	if (B == 0 && PendingSweepHand >= 0)
	{
		const int32 I = PendingSweepHand;
		PendingSweepHand = -1;
		if (HandSt[I] == EHand::Raise) { BeginSweep(I); bSweepHit = true; }
	}

	// Percussion: deong on the downbeat, kung on 2-3, kkwaenggwari on 4 when a sweep is coming, buk on the sweep itself.
	if (bSweepHit)
	{
		FFCSound::PlayOne2D(this, TEXT("kor_buk"), V, 1.f);
		FFCSound::PlayOne2D(this, TEXT("kor_janggu_deong"), V * 0.6f, 1.f);
	}
	else if (B == 0) FFCSound::PlayOne2D(this, TEXT("kor_janggu_deong"), V, 1.f);
	else if (B == 1 || B == 2) FFCSound::PlayOne2D(this, TEXT("kor_janggu_kung"), V * 0.8f, 1.f);
	if (B == 3)
	{
		const int32 I = WantsSweepInCycle(C + 1) ? PickRestHand(NextSweepHand) : -1;
		if (I >= 0)
		{
			NextSweepHand = 1 - I;
			BeginRaise(I);
			FFCSound::PlayOne2D(this, TEXT("kor_kkwaenggwari"), V, 1.f);
		}
		else FFCSound::PlayOne2D(this, TEXT("kor_janggu_kung"), V * 0.5f, 1.f);
	}

	// After the crack, odd cycles: a mask shard on beats 1 and 2 (each telegraphs its line for one beat).
	if (bPhase2 && (C % 2) == 1 && (B == 0 || B == 1))
	{
		ThrowMask(NextMaskHand);
		NextMaskHand = 1 - NextMaskHand;
	}

	PunchVel -= B == 0 ? 0.9f : 0.35f;  // the dancer keeps time: small body squash on every beat
}

// ------------------------------------------------------------------ hands
float AFCTalchumBoss::HandArtWorldX(int32 I) const
{
	return GetActorLocation().X + HX[I] + HandArtBottomOffset(I).X;  // hands never mirror (Side = 1 in the base Tick)
}

void AFCTalchumBoss::SetHandTilt(int32 I, float Deg)
{
	if (FMath::IsNearlyEqual(HandTilt[I], Deg, 0.01f)) return;
	HandTilt[I] = Deg;
	if (UFCSpriteComponent* H = I == 0 ? HandA.Get() : HandB.Get()) H->SetTiltDeg(Deg);
}

void AFCTalchumBoss::BeginRaise(int32 I)
{
	HandSt[I] = EHand::Raise; HandT[I] = 0.f;
	PendingSweepHand = I;
	const AFCPencilCharacter* P = FCTalchum::GetPencil(this);
	const float PX = P ? P->GetActorLocation().X : GetActorLocation().X - 1000.f;
	SweepDirX[I] = PX >= GetBodyCenter().X ? 1.f : -1.f;  // sweep travels from the boss side through the player
}

void AFCTalchumBoss::BeginSweep(int32 I)
{
	HandSt[I] = EHand::Sweep; HandT[I] = 0.f;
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
	SetPartTint(FCTalchum::StunCol, I == 0, I == 1);
}

void AFCTalchumBoss::BeginReturn(int32 I)
{
	HandSt[I] = EHand::Return; HandT[I] = 0.f;
	RetFromX[I] = HX[I]; RetFromZ[I] = HZ[I];
	SetPartTint(FLinearColor::White, I == 0, I == 1);
	SetHandTilt(I, 0.f);
}

void AFCTalchumBoss::ThrowMask(int32 I)
{
	AFCPencilCharacter* P = FCTalchum::GetPencil(this);
	UWorld* W = GetWorld();
	if (!P || !W) return;
	const FVector A = GetActorLocation(), Off = HandArtBottomOffset(I), PL = P->GetActorLocation();
	const FVector Spawn(A.X + HX[I] + Off.X, PL.Y + 40.f, A.Z + HZ[I] + Off.Z + 120.f);
	FVector Dir = FVector(PL.X - Spawn.X, 0.f, PL.Z - Spawn.Z).GetSafeNormal();
	if (Dir.IsNearlyZero()) Dir = FVector(-1.f, 0.f, 0.f);
	const FVector Target = FVector(PL.X, Spawn.Y, PL.Z) + Dir * 400.f;  // line ends a bit past the player; the shard flies on from there
	FActorSpawnParameters SP; SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AFCCat* C = W->SpawnActor<AFCCat>(Spawn, FRotator::ZeroRotator, SP))
		C->Init(this, Spawn, Target, GetCurrentBeatPeriod());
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
	const FVector PL = P->GetActorLocation();
	const float HalfH = P->GetCapsuleComponent() ? P->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 45.f;
	const float Feet = PL.Z - HalfH, Floor = GetActorLocation().Z;
	const float Lo = FMath::Min(Prev, Cur) - SweepHitHalfW, Hi = FMath::Max(Prev, Cur) + SweepHitHalfW;
	if (PL.X < Lo || PL.X > Hi || Feet - Floor >= SweepHitHeight) return;  // missed, or jumped over the fan

	float Stagger = 0.f;
	if (P->Swing && P->Swing->IsParryWindowActive() && P->Swing->TryParry(this, Stagger))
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
			HZ[i] = FMath::FInterpTo(HZ[i], HandHeight, Dt, 4.f);
			HandBobMul[i] = FMath::FInterpTo(HandBobMul[i], 1.f, Dt, 6.f);
			if (PrevFlash > 0.f)  // the throwing hand glows for one beat (the shard's telegraph), ends exactly on white
				SetPartTint(FMath::Lerp(FLinearColor::White, FCTalchum::Accent, ThrowFlash[i]), i == 0, i == 1);
			break;
		}
		case EHand::Raise:  // exactly one beat: raise, track the player, pulse like the Nekormancer telegraph, mark the floor lane
		{
			const float PX = P ? P->GetActorLocation().X : A.X - 1000.f;
			const float TargArtX = PX - SweepDirX[i] * SweepLead;
			HX[i] = FMath::FInterpTo(HX[i], TargArtX - A.X - Off.X, Dt, 9.f);
			HZ[i] = FMath::FInterpTo(HZ[i], HandHeight + TelegraphRaise, Dt, 10.f);
			HandBobMul[i] = FMath::FInterpTo(HandBobMul[i], 0.f, Dt, 12.f);
			const float Al = FMath::Clamp(HandT[i] / Period, 0.f, 1.f);
			const float Pulse = 0.5f + 0.5f * FMath::Sin(HandT[i] * (14.f + 30.f * Al));
			SetPartTint(FMath::Lerp(FLinearColor::White, FCTalchum::Accent, 0.4f + 0.6f * Pulse), i == 0, i == 1);
			SetHandTilt(i, -SweepDirX[i] * 14.f * FCTalchum::Smooth01(Al));  // wind-up lean
			if (UWorld* W = GetWorld())
			{
				const float Y = (P ? P->GetActorLocation().Y : A.Y) + 80.f, Z = A.Z + 12.f;
				const float X0 = HandArtWorldX(i), X1 = X0 + SweepDirX[i] * SweepReach;
				const FColor Col = FLinearColor(1.f, 0.15f * (1.f - Pulse), 0.02f, 1.f).ToFColor(true);
				DrawDebugLine(W, FVector(X0, Y, Z), FVector(X1, Y, Z), Col, false, 0.f, SDPG_Foreground, 6.f + 14.f * Pulse * (0.3f + Al));
			}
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
		}
	}
}
