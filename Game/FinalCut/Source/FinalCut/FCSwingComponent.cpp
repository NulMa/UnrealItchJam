#include "FCSwingComponent.h"
#include "FCDotWeapon.h"
#include "FCHittable.h"
#include "FCSound.h"
#include "FCPencilCharacter.h"
#include "FCHUDWidget.h"
#include "Kismet/GameplayStatics.h"
#include "DrawDebugHelpers.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"

bool GFCDebugHitboxes = false;

UFCSwingComponent::UFCSwingComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

void UFCSwingComponent::SetWeapon(AFCDotWeapon* InWeapon)
{
	Weapon = InWeapon;
	ResetToRest();
}

float UFCSwingComponent::ThetaMin() const
{
	const AFCPencilCharacter* C = Cast<AFCPencilCharacter>(GetOwner());
	const float R = Weapon ? Weapon->Reach * 100.f : 0.f;
	if (R < 1.f) return LowEndMinDeg;
	const float H = HandleOffset.Z + (C ? C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 45.f);  // handle above capsule bottom
	return -FMath::RadiansToDegrees(FMath::Asin(FMath::Min(1.f, H / R)));
}

float UFCSwingComponent::LowEnd() const { return FMath::Max(ThetaMin(), LowEndMinDeg); }

float UFCSwingComponent::ParryT() const
{
	return Weapon ? FMath::Clamp((Weapon->Inertia - IDagger) / (IHammer - IDagger), 0.f, 1.f) : 0.f;
}

void UFCSwingComponent::ResetToRest()
{
	State = EFCSwingState::Rest;
	Theta = SwingTarget = LowEnd();
	Omega = 0.f; Buffered = 0; HitActors.Reset(); bDownNext = true; Charge = 0.f; bChargeBegun = false; StageBonus = 0;
	if (Weapon) PlaceWeapon(Theta);
}

FString UFCSwingComponent::GetStateText() const
{
	static const TCHAR* N[] = { TEXT("Rest"), TEXT("Anticipation"), TEXT("Strike"), TEXT("Impact hold"), TEXT("Recover"), TEXT("Charge"), TEXT("Guard") };
	FString Out = N[(int32)State];
	if (State == EFCSwingState::Charge) Out += FString::Printf(TEXT(" %.0f%%"), Charge * 100.f);
	if (State == EFCSwingState::Guard) Out += GuardPhase == 0 ? TEXT(" (raising)") : GuardPhase == 1 ? TEXT(" PARRY WINDOW") : TEXT(" (recovery)");
	return Out;
}

float UFCSwingComponent::GetTipSpeed() const { return Weapon ? FMath::Abs(Omega) * Weapon->Reach : 0.f; }
float UFCSwingComponent::GetPeakTipSpeed() const { return Weapon ? PeakOmega * Weapon->Reach : 0.f; }

FString UFCSwingComponent::GetPhaseText() const
{
	return FString::Printf(TEXT("antic %.3fs  strike %.3fs  hold %.3fs  recover %.3fs  | peak omega %.1f rad/s  peak tip %.1f m/s"),
		AnticDur, StrikeDur, HoldDur, RecoverDur, PeakOmega, GetPeakTipSpeed());
}

/** Critically damped exponential approach (no overshoot, no oscillation). */
void UFCSwingComponent::Approach(float Target, float K, float h)
{
	const float New = Theta + (Target - Theta) * (1.f - FMath::Exp(-K * h));
	Omega = FMath::DegreesToRadians((New - Theta) / h);
	Theta = New;
}

void UFCSwingComponent::PlaceWeapon(float ThetaDeg) const
{
	const AFCPencilCharacter* C = Cast<AFCPencilCharacter>(GetOwner());
	const bool bR = C ? C->bFacingRight : true;
	const FVector Off(HandleOffset.X * (bR ? 1.f : -1.f), HandleOffset.Y, HandleOffset.Z);
	Weapon->SetPose(GetOwner()->GetActorLocation() + Off, ThetaDeg, bR);
}

void UFCSwingComponent::LeftPressed()
{
	if (!Weapon) return;
	bLeftDown = true; bChargeBegun = false; LeftPressT = GetWorld()->GetRealTimeSeconds();
	// Tap vs hold is decided first (user 11/13: a hold must never fire a weak swing before the charge).
	// Release before HoldTime = tap swing (RequestSwing in LeftReleased); still held at HoldTime = charge only.
}

void UFCSwingComponent::LeftReleased()
{
	if (!Weapon || !bLeftDown) return;
	bLeftDown = false;
	if (bChargeBegun && State == EFCSwingState::Charge) { StartSwing(true); return; }
	if (!bChargeBegun) RequestSwing();  // it was a tap
	bChargeBegun = false;
}

void UFCSwingComponent::RightPressed()
{
	if (!Weapon) return;
	if (State == EFCSwingState::Guard) return;  // raising / window / recovery: no re-parry
	if (State == EFCSwingState::Swing || State == EFCSwingState::Windup) { Buffered = 2; BufferAge = 0.f; return; }
	StartParry();
}

void UFCSwingComponent::RequestSwing()
{
	Buffered = 1; BufferAge = 0.f;  // single-slot input buffer (InputBuffer s)
	if (State == EFCSwingState::Rest) StartBuffered();
	else if (State == EFCSwingState::Recover || State == EFCSwingState::Brake) StartBuffered();  // impact hold / recovery are cancelable
}

void UFCSwingComponent::StartBuffered()
{
	const int32 B = Buffered; Buffered = 0;
	if (B == 1) StartSwing(false);
	else if (B == 2) StartParry();
}

void UFCSwingComponent::BeginCharge()
{
	State = EFCSwingState::Charge; StateTime = 0.f; Charge = 0.f; ChargePhase = 0.f; bChargeBegun = true; Buffered = 0; StageBonus = 0;
}

void UFCSwingComponent::StartParry()
{
	State = EFCSwingState::Guard; GuardPhase = 1; StateTime = 0.f; Buffered = 0; Charge = 0.f;  // window opens on press
}

bool UFCSwingComponent::TryParry(AActor* Attacker, float& OutStagger)
{
	if (!IsParryWindowActive()) return false;
	const float T = ParryT();
	OutStagger = FMath::Lerp(0.4f, 1.2f, T);
	LastHitText = TEXT("PARRY");
	FFCSound::Play2D(this, TEXT("parry"), 5, 1.f, FMath::FRandRange(1.0f, 1.1f));
	if (GetOwner()) UFCHUDWidget::NotifyParry(GetOwner()->GetActorLocation() + FVector(0.f, 0.f, 170.f));
	FFCSound::Play2D(this, TEXT("hit_l_thud"), 5, 0.5f, 1.f);
	StartTimeFx(HitStopMedium, false);
	FlashV = 1.f;
	if (AFCPencilCharacter* C = Cast<AFCPencilCharacter>(GetOwner())) C->AddCameraShake(ShakeMedium, 0.3f);
	GuardPhase = 2; StateTime = ParryRecoveryLen();  // success: no lockout
	return true;
}

void UFCSwingComponent::StartSwing(bool bFromCharge)
{
	const float T = ParryT(), C = bFromCharge ? Charge : 0.f;
	StageBonus = 0; TorqueMul = 1.f; bSlamSwing = bFromCharge;
	const float Pull = FMath::Lerp(8.f, 14.f, T);
	float End, Start;
	if (bFromCharge)
	{
		Dir = -1.f; End = LowEnd(); Start = ChargeAngleDeg;
		StageBonus = Charge >= 0.9f ? 1 : 0;
		bDownNext = false;
	}
	else if (bDownNext) { Dir = -1.f; End = LowEnd(); Start = HighAngleDeg; bDownNext = false; }
	else { Dir = 1.f; End = HighAngleDeg; Start = LowEnd(); bDownNext = true; }

	// Anticipation: pull back opposite the swing (ease-out). From a far pose it also travels to the start pose.
	AnticFrom = Theta;
	AnticTo = FMath::Max(Start - Dir * Pull, ThetaMin());
	const float Travel = FMath::Max(0.f, FMath::Abs(AnticTo - AnticFrom) - Pull * 1.5f);
	AnticDur = FMath::Lerp(0.04f, 0.15f, T) + Travel / 110.f * FMath::Lerp(0.07f, 0.20f, T);
	StrikeA = AnticTo; StrikeE = End;
	Dir = (StrikeE >= StrikeA) ? 1.f : -1.f;
	StrikeDur = FMath::Lerp(0.05f, 0.13f, T) * (1.f - 0.25f * C);
	HoldDur = FMath::Lerp(0.06f, 0.12f, T);
	RecoverDur = FMath::Lerp(0.12f, 0.30f, T);
	OvDeg = T > 0.5f ? 6.f * T : 0.f;
	PlannedPeak = FMath::Max(0.01f, FMath::DegreesToRadians(FMath::Abs(StrikeE - StrikeA)) * 2.2f / StrikeDur);
	PeakOmega = 0.f; bHitThisSwing = false; bHoldExtended = false; StretchCur = 1.f; TrailWide = 0.f;

	State = EFCSwingState::Windup;
	StateTime = 0.f; Buffered = 0; HitActors.Reset(); SwingClock = 0.f; Charge = 0.f;
	LastSwingDur = StrikeDur;
}

void UFCSwingComponent::EnterRest()
{
	State = EFCSwingState::Rest; StateTime = 0.f; RestIdle = 0.f;
	if (Buffered) StartBuffered();
}

void UFCSwingComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!Weapon || !FMath::IsFinite(DeltaTime) || DeltaTime <= 0.f) return;
	DeltaTime = FMath::Min(DeltaTime, 1.f / 30.f);
	// Hold detection: tap < HoldTime, otherwise start charging as soon as the weapon is free.
	if (bLeftDown && !bChargeBegun && GetWorld()->GetRealTimeSeconds() - LeftPressT >= HoldTime
		&& (State == EFCSwingState::Rest || State == EFCSwingState::Recover))
		BeginCharge();
	AgeTrail(DeltaTime);
	const int32 N = FMath::Clamp(FMath::CeilToInt(DeltaTime * 240.f), 1, 4);
	for (int32 i = 0; i < N; ++i) Step(DeltaTime / N);
	if (!FMath::IsFinite(Theta) || !FMath::IsFinite(Omega)) ResetToRest();
	if (Buffered && (BufferAge += DeltaTime) > InputBuffer) Buffered = 0;
	FlashV = FMath::Max(0.f, FlashV - DeltaTime * 6.f);
	float Pulse = 0.f;
	if (State == EFCSwingState::Charge)
	{
		ChargePhase += DeltaTime * (6.f + 40.f * Charge);  // pulse speeds up as the charge fills
		Pulse = (0.5f + 0.5f * FMath::Sin(ChargePhase)) * (0.2f + 0.5f * Charge);
	}
	else if (IsParryWindowActive())
	{
		ChargePhase += DeltaTime * 60.f;  // fast bright pulse while the parry window is open
		Pulse = 0.65f + 0.35f * FMath::Sin(ChargePhase);
	}
	Weapon->SetFlash(FMath::Max(FlashV, Pulse));
	Weapon->UpdateTrail(TrailInner, TrailTip);
}

void UFCSwingComponent::AgeTrail(float Dt)
{
	for (float& A : TrailAge) A += Dt;
	while (TrailAge.Num() && TrailAge[0] > TrailTime) { TrailAge.RemoveAt(0); TrailInner.RemoveAt(0); TrailTip.RemoveAt(0); }
}

// One ribbon sample per sub-step during the strike; the ribbon widens (inner edge moves toward the handle) with omega.
void UFCSwingComponent::AddTrailSample()
{
	const FTransform T = Weapon->GetActorTransform();
	const float R = Weapon->Reach * 100.f;
	FVector In = T.TransformPosition(FVector(R * FMath::Lerp(0.6f, 0.15f, TrailWide), 0.f, 0.f)), Tp = T.TransformPosition(FVector(R, 0.f, 0.f));
	In.Y = Tp.Y = GetOwner()->GetActorLocation().Y + HandleOffset.Y - 5.f;  // Y +115
	TrailInner.Add(In); TrailTip.Add(Tp); TrailAge.Add(0.f);
}

void UFCSwingComponent::Step(float h)
{
	const float I = Weapon->Inertia;
	const float TN = ParryT();
	auto PD = [&](float Target, float K) { return K * FMath::DegreesToRadians(Target - Theta) - 2.f * FMath::Sqrt(K) * Omega; };  // critically damped
	// Torque-limited drive (heavier = slower), used by charge raise and parry guard only.
	auto Drive = [&](float Target, float K, float MaxTau) { return FMath::Clamp(PD(Target, K), -MaxTau / I, MaxTau / I); };

	PlaceWeapon(Theta);
	const float PlaneY = GetOwner()->GetActorLocation().Y;  // sweeps run in the gameplay plane, weapon is drawn at +Y
	TArray<FVector> Prev; for (int32 i = 0; i < Weapon->Columns.Num(); ++i) { FVector P = Weapon->ColumnWorld(i); P.Y = PlaneY; Prev.Add(P); }
	const bool bSweeping = State == EFCSwingState::Swing;
	const float NewT = StateTime + h;
	float Ratio = 0.f;  // strike omega / planned peak omega

	switch (State)
	{
	case EFCSwingState::Rest:    Approach(LowEnd(), 14.f, h); break;
	case EFCSwingState::Recover: Approach(LowEnd(), 4.f / RecoverDur, h); break;
	case EFCSwingState::Windup:
	{
		const float X = FMath::Clamp(NewT / AnticDur, 0.f, 1.f), S = 1.f - FMath::Square(1.f - X);  // ease-out
		const float New = AnticFrom + (AnticTo - AnticFrom) * S;
		Omega = FMath::DegreesToRadians((New - Theta) / h); Theta = New;
		break;
	}
	case EFCSwingState::Swing:
	{
		const float X = FMath::Clamp(NewT / StrikeDur, 0.f, 1.f);
		Theta = StrikeA + (StrikeE - StrikeA) * FMath::Pow(X, 2.2f);
		Omega = FMath::DegreesToRadians((StrikeE - StrikeA) * 2.2f * FMath::Pow(X, 1.2f) / StrikeDur);  // analytic dtheta/dt
		Ratio = FMath::Clamp(FMath::Abs(Omega) / PlannedPeak, 0.f, 1.f);
		PeakOmega = FMath::Max(PeakOmega, FMath::Abs(Omega));
		break;
	}
	case EFCSwingState::Brake:  // impact hold: frozen at the end angle; heavy weapons overshoot and settle (critically damped, no bounce)
		if (OvDeg > 0.f)
		{
			const float Wn = 1.f / (0.3f * HoldDur), V0 = OvDeg * Wn * 2.71828f, E = FMath::Exp(-Wn * NewT);
			Theta = StrikeE + Dir * V0 * NewT * E;
			Omega = FMath::DegreesToRadians(Dir * V0 * (1.f - Wn * NewT) * E);
		}
		else { Theta = StrikeE; Omega = 0.f; }
		break;
	case EFCSwingState::Charge:
		Omega = FMath::Clamp(Omega + Drive(ChargeAngleDeg, PDStiffness, PlayerTorque * DriveTorqueMul) * h, -MaxOmega, MaxOmega);
		Theta += FMath::RadiansToDegrees(Omega) * h; break;
	case EFCSwingState::Guard:
		Omega = FMath::Clamp(Omega + Drive(GuardAngleDeg, PDStiffness, PlayerTorque * GuardTorqueMul) * h, -MaxOmega, MaxOmega);
		Theta += FMath::RadiansToDegrees(Omega) * h; break;
	}
	if (!FMath::IsFinite(Theta) || !FMath::IsFinite(Omega)) { Theta = LowEnd(); Omega = 0.f; }
	{
		// Tip clamp: the tip never goes below the feet (front side theta >= min; back side mirrored). No bounce.
		const float Mn = ThetaMin(), Mx = 180.f - Mn;
		if (Theta <= 90.f && Theta < Mn) { Theta = Mn; Omega = FMath::Max(0.f, Omega); }
		else if (Theta > 90.f && Theta > Mx) { Theta = Mx; Omega = FMath::Min(0.f, Omega); }
	}
	StateTime += h; SwingClock += h;

	// Smear stretch (up to 1.12 at peak omega) and trail widening.
	if (State == EFCSwingState::Swing) { StretchCur = 1.f + 0.12f * Ratio; TrailWide = Ratio; }
	else { StretchCur += (1.f - StretchCur) * (1.f - FMath::Exp(-30.f * h)); TrailWide = 0.f; }

	switch (State)
	{
	case EFCSwingState::Windup:
		if (StateTime >= AnticDur)
		{
			State = EFCSwingState::Swing; StateTime = 0.f;
			if (bSlamSwing) FFCSound::Play2D(this, TEXT("whoosh_2"), 1, 1.f, 0.75f);
			else
			{
				const int32 Idx = TN < 0.33f ? 0 : TN < 0.66f ? 1 : 2;
				const float Tip = Weapon ? PlannedPeak * Weapon->Reach : 0.f;
				const float Vol = FMath::Clamp(0.5f + 0.5f * Tip / 25.f, 0.5f, 1.f);
				FFCSound::Play2D(this, FString::Printf(TEXT("whoosh_%d"), Idx), 1, Vol, FMath::Lerp(1.25f, 0.8f, TN));
			}
			if (AFCPencilCharacter* C = Cast<AFCPencilCharacter>(GetOwner()))  // lunge only during the strike
				C->LaunchCharacter(FVector((C->bFacingRight ? 1.f : -1.f) * FMath::Lerp(350.f, 150.f, TN), 0.f, 0.f), false, false);
		}
		break;
	case EFCSwingState::Swing:
		if (StateTime >= StrikeDur) { Theta = StrikeE; State = EFCSwingState::Brake; StateTime = 0.f; }
		break;
	case EFCSwingState::Brake:
	{
		if (bHitThisSwing && !bHoldExtended) { HoldDur += 0.04f; bHoldExtended = true; }
		if (StateTime >= HoldDur)
		{
			State = EFCSwingState::Recover; StateTime = 0.f;
			if (Buffered) { StartBuffered(); }
		}
		break;
	}
	case EFCSwingState::Recover:
		if (StateTime >= RecoverDur) EnterRest();
		break;
	case EFCSwingState::Rest:
		RestIdle += h;
		if (RestIdle > 0.6f) bDownNext = true;  // combo resets after a pause
		break;
	case EFCSwingState::Charge:
		{
			const float PrevCh = Charge;
			Charge = FMath::Min(1.f, Charge + h / (ChargeTimeRef * FMath::Sqrt(I / ISword)));
			if (PrevCh < 1.f && Charge >= 1.f) FFCSound::PlayOne2D(this, TEXT("charge_full"));
		}
		break;
	case EFCSwingState::Guard:
		if (GuardPhase == 1) { if (StateTime >= ParryWindowLen()) { GuardPhase = 2; StateTime = 0.f; } }
		else if (StateTime >= ParryRecoveryLen()) EnterRest();
		break;
	default: break;
	}

	PlaceWeapon(Theta);
	if (State == EFCSwingState::Swing || bSweeping) AddTrailSample();
	if (bSweeping)
	{
		TArray<FVector> Cur; for (int32 i = 0; i < Weapon->Columns.Num(); ++i) { FVector P = Weapon->ColumnWorld(i); P.Y = PlaneY; Cur.Add(P); }
		Sweep(Prev, Cur);
	}
}

void UFCSwingComponent::Sweep(const TArray<FVector>& Prev, const TArray<FVector>& Cur)
{
	struct FCand { int32 Col = -1; float Dmg = 0.f, Impact = 0.f; FVector Dir = FVector::ZeroVector, Pt = FVector::ZeroVector; };
	TMap<AActor*, FCand> Best;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(FCSwing), false, GetOwner());
	Q.AddIgnoredActor(Weapon);
	const FCollisionShape Sphere = FCollisionShape::MakeSphere(AFCDotWeapon::CellCm * 1.3f);
	const float W = FMath::Abs(Omega);
	for (int32 i = 0; i < Weapon->Columns.Num(); ++i)
	{
		const FFCColumn& Col = Weapon->Columns[i];
		if (Col.DistM <= 0.f || Prev[i].Equals(Cur[i], 0.01f)) continue;
			TArray<FHitResult> Hits;
		if (!GetWorld()->SweepMultiByChannel(Hits, Prev[i], Cur[i], FQuat::Identity, ECC_Visibility, Sphere, Q)) continue;
		const float V = W * Col.DistM;
		const float Impact = Col.Mass * V;
		const float Dmg = DamageAt(Col.Mass, W, Col.DistM);
		for (const FHitResult& Hit : Hits)
		{
			AActor* T = Hit.GetActor();
			if (!T || !Cast<IFCHittable>(T) || HitActors.Contains(T)) continue;
			FCand& C = Best.FindOrAdd(T);
			if (Impact > C.Impact) { C.Impact = Impact; C.Col = i; C.Dmg = Dmg; C.Dir = (Cur[i] - Prev[i]).GetSafeNormal(); C.Pt = Hit.ImpactPoint.IsZero() ? Cur[i] : FVector(Hit.ImpactPoint); }
		}
	}
	for (const TPair<AActor*, FCand>& KV : Best)
	{
		HitActors.Add(KV.Key);
		ApplyHit(KV.Key, KV.Value.Dmg, KV.Value.Impact, KV.Value.Dir, KV.Value.Pt, KV.Value.Col);
	}
}

void UFCSwingComponent::ApplyHit(AActor* T, float Dmg, float Impact, const FVector& Dir3, const FVector& Pt, int32 ColIdx)
{
	const int32 Stage = FMath::Min(2, (Impact >= LargeImpact ? 2 : Impact >= MediumImpact ? 1 : 0) + StageBonus);
	static const TCHAR* StageName[] = { TEXT("small"), TEXT("medium"), TEXT("LARGE") };
	LastHitText = FString::Printf(TEXT("dmg %.1f  impact %.1f  (%s)"), Dmg, Impact, StageName[Stage]);

	const float Tw = ParryT();
	{
		const float Vol = FMath::Clamp(0.7f + 0.3f * Impact / FMath::Max(1.f, LargeImpact), 0.7f, 1.f);
		const FVector P = Pt.IsNearlyZero() ? T->GetActorLocation() : Pt;
		if (Stage == 0) FFCSound::PlayAt(this, TEXT("hit_s"), 5, P, Vol, FMath::Lerp(1.3f, 1.0f, Tw));
		else
		{
			FFCSound::PlayAt(this, TEXT("hit_m"), 5, P, Vol, FMath::Lerp(1.15f, 0.95f, Tw));
			if (Stage == 2) FFCSound::PlayAt(this, TEXT("hit_l_thud"), 5, P, 1.f, 0.85f);
		}
	}
	static const float StageMul[] = { 0.7f, 1.f, 1.3f };
	bHitThisSwing = true;
	const FVector Dir2 = FVector(Dir3.X, 0.f, Dir3.Z).GetSafeNormal();
	if (IFCHittable* H = Cast<IFCHittable>(T))
	{
		H->ReceiveFCHit(Dmg, Stage, Dir3);
		H->ReceiveFCKnockback(Dir2 * FMath::Lerp(150.f, 700.f, Tw) * StageMul[Stage]);
	}
	UFCHUDWidget::NotifyDamage(T->GetActorLocation() + FVector(0, 0, 130.f), Dmg, Stage);

	StartTimeFx(FMath::Lerp(0.035f, 0.14f, Tw) * StageMul[Stage], Stage == 2);
	FlashV = 1.f;
	if (AFCPencilCharacter* C = Cast<AFCPencilCharacter>(GetOwner()))
	{
		C->LaunchCharacter(FVector((C->bFacingRight ? -1.f : 1.f) * (30.f + 25.f * Stage), 0.f, 0.f), false, false);  // tiny recoil, <= 80 cm/s
		C->AddCameraKick(Dir2, FMath::Lerp(6.f, 30.f, Tw) * StageMul[Stage]);  // along the tip velocity, not random
		C->OnTargetHit(T, bSlamSwing, Dmg, Stage);
		const FVector HitPt = Pt.IsNearlyZero() ? T->GetActorLocation() : Pt;
		FLinearColor Main = AFCDotWeapon::CellColorOf(Weapon && Weapon->Columns.IsValidIndex(ColIdx) ? Weapon->Columns[ColIdx].Val : 1);
		C->SpawnHitDebris(HitPt, Dir2, Stage, Main);
		if (Stage == 2) C->TriggerImpactFrame(HitPt);
	}
}

// Hit-stop / slow-mo run on FTSTicker (real time), because timers are scaled by global time dilation.
void UFCSwingComponent::StartTimeFx(float StopTime, bool bSlowMo)
{
	StopLeft = FMath::Max(StopLeft, StopTime);
	if (bSlowMo) SlowLeft = SlowMoTime;
	UGameplayStatics::SetGlobalTimeDilation(this, HitStopDilation);
	if (!TimeHandle.IsValid())
		TimeHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UFCSwingComponent::TimeFxTick), 0.f);
}

bool UFCSwingComponent::TimeFxTick(float RealDt)
{
	if (StopLeft > 0.f)
	{
		StopLeft -= RealDt;
		if (StopLeft > 0.f) return true;
	}
	if (SlowLeft > 0.f)
	{
		SlowLeft -= RealDt;
		if (SlowLeft > 0.f)
		{
			UGameplayStatics::SetGlobalTimeDilation(this, FMath::Lerp(SlowMoDilation, 1.f, 1.f - SlowLeft / SlowMoTime));
			return true;
		}
	}
	UGameplayStatics::SetGlobalTimeDilation(this, 1.f);
	StopLeft = SlowLeft = 0.f;
	TimeHandle.Reset();
	return false;
}

void UFCSwingComponent::EndPlay(const EEndPlayReason::Type Reason)
{
	if (TimeHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(TimeHandle);
		TimeHandle.Reset();
		UGameplayStatics::SetGlobalTimeDilation(this, 1.f);
	}
	Super::EndPlay(Reason);
}

FFCSwingPlan UFCSwingComponent::PlanFrontSwing(float InInertia, float InReach) const
{
	FFCSwingPlan P;
	const AFCPencilCharacter* C = Cast<AFCPencilCharacter>(GetOwner());
	const float Tt = FMath::Clamp((InInertia - IDagger) / (IHammer - IDagger), 0.f, 1.f);
	float TMin = LowEndMinDeg;
	const float R = InReach * 100.f;
	if (R >= 1.f)
	{
		const float H = HandleOffset.Z + (C ? C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 45.f);
		TMin = -FMath::RadiansToDegrees(FMath::Asin(FMath::Min(1.f, H / R)));
	}
	const float Low = FMath::Max(TMin, LowEndMinDeg);
	const float Pull = FMath::Lerp(8.f, 14.f, Tt);
	const float ATo = FMath::Max(HighAngleDeg + Pull, TMin);
	const float Travel = FMath::Max(0.f, FMath::Abs(ATo - Low) - Pull * 1.5f);
	P.T = Tt; P.AngStart = ATo; P.AngEnd = Low;
	P.Antic = FMath::Lerp(0.04f, 0.15f, Tt) + Travel / 110.f * FMath::Lerp(0.07f, 0.20f, Tt);
	P.Strike = FMath::Lerp(0.05f, 0.13f, Tt);
	P.Hold = FMath::Lerp(0.06f, 0.12f, Tt);
	P.Recover = FMath::Lerp(0.12f, 0.30f, Tt);
	P.PeakOmega = FMath::Max(0.01f, FMath::DegreesToRadians(FMath::Abs(Low - ATo)) * 2.2f / P.Strike);
	P.PeakTip = P.PeakOmega * InReach;
	return P;
}
