#include "FCSwingComponent.h"
#include "FCDotWeapon.h"
#include "FCHittable.h"
#include "FCPencilCharacter.h"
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
	static const TCHAR* N[] = { TEXT("Rest"), TEXT("Windup"), TEXT("Swing"), TEXT("Brake"), TEXT("Recover"), TEXT("Charge"), TEXT("Guard") };
	FString Out = N[(int32)State];
	if (State == EFCSwingState::Charge) Out += FString::Printf(TEXT(" %.0f%%"), Charge * 100.f);
	if (State == EFCSwingState::Guard) Out += GuardPhase == 0 ? TEXT(" (raising)") : GuardPhase == 1 ? TEXT(" PARRY WINDOW") : TEXT(" (recovery)");
	return Out;
}

float UFCSwingComponent::GetTipSpeed() const { return Weapon ? FMath::Abs(Omega) * Weapon->Reach : 0.f; }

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
	RequestSwing();  // swing on press (no tap latency); holding past HoldTime then rolls into a charge
}

void UFCSwingComponent::LeftReleased()
{
	if (!Weapon || !bLeftDown) return;
	bLeftDown = false;
	if (bChargeBegun && State == EFCSwingState::Charge) { StartSwing(true); return; }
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
	else if (State == EFCSwingState::Recover) EnterRest();  // recovery/overshoot is cancelable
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
	StartTimeFx(HitStopMedium, false);
	FlashV = 1.f;
	if (AFCPencilCharacter* C = Cast<AFCPencilCharacter>(GetOwner())) C->AddCameraShake(ShakeMedium, 0.3f);
	GuardPhase = 2; StateTime = ParryRecoveryLen();  // success: no lockout
	return true;
}

void UFCSwingComponent::StartSwing(bool bFromCharge)
{
	const float Heavy = FMath::Clamp(Weapon->Mass / 20.f, 0.f, 1.f);
	StageBonus = 0; TorqueMul = 1.f;
	if (bFromCharge)
	{
		Dir = -1.f; SwingTarget = LowEnd();
		TorqueMul = 1.f + ChargeTorqueBonus * Charge;
		StageBonus = Charge >= 0.9f ? 1 : 0;
		State = EFCSwingState::Swing; bDownNext = false;
	}
	else if (bDownNext)
	{
		Dir = -1.f; SwingTarget = LowEnd();
		WindTarget = HighAngleDeg; WindTime = 0.6f;  // raise to +80 first when starting from the low end
		State = EFCSwingState::Windup; bDownNext = false;
	}
	else
	{
		Dir = 1.f; SwingTarget = HighAngleDeg;
		WindTarget = Theta - FMath::Lerp(4.f, 8.f, Heavy); WindTime = FMath::Lerp(0.04f, 0.08f, Heavy);
		State = EFCSwingState::Windup; bDownNext = true;
	}
	StateTime = 0.f; Buffered = 0; HitActors.Reset(); SwingClock = 0.f; Charge = 0.f;
	if (AFCPencilCharacter* C = Cast<AFCPencilCharacter>(GetOwner()))
		C->LaunchCharacter(FVector((C->bFacingRight ? 1.f : -1.f) * FMath::Lerp(LungeLight, LungeHeavy, Heavy), 0.f, 0.f), false, false);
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
	RecordTrail(DeltaTime);
}

void UFCSwingComponent::RecordTrail(float Dt)
{
	for (float& A : TrailAge) A += Dt;
	while (TrailAge.Num() && TrailAge[0] > TrailTime) { TrailAge.RemoveAt(0); TrailInner.RemoveAt(0); TrailTip.RemoveAt(0); }
	if (IsSwinging())
	{
		const FTransform T = Weapon->GetActorTransform();
		const float R = Weapon->Reach * 100.f;
		FVector In = T.TransformPosition(FVector(R * 0.6f, 0.f, 0.f)), Tp = T.TransformPosition(FVector(R, 0.f, 0.f));
		In.Y = Tp.Y = GetOwner()->GetActorLocation().Y + HandleOffset.Y - 5.f;  // Y +115
		TrailInner.Add(In); TrailTip.Add(Tp); TrailAge.Add(0.f);
	}
	Weapon->UpdateTrail(TrailInner, TrailTip);
}

void UFCSwingComponent::Step(float h)
{
	const float I = Weapon->Inertia;
	const float Cm = Weapon->COM.Size(), Psi = FMath::Atan2(Weapon->COM.Y, Weapon->COM.X);
	const float TauG = -Weapon->Mass * 9.8f * Cm * FMath::Cos(FMath::DegreesToRadians(Theta) + Psi) * GravityScale;
	const float Drag = -DampingCoef * Omega * FMath::Abs(Omega);
	auto PD = [&](float Target, float K) { return K * FMath::DegreesToRadians(Target - Theta) - 2.f * FMath::Sqrt(K) * Omega; };
	// Torque-limited drive (heavier = slower), gravity cancelled so it can hold the pose.
	auto Drive = [&](float Target, float K, float MaxTau) { return FMath::Clamp(PD(Target, K), -MaxTau / I, MaxTau / I); };

	PlaceWeapon(Theta);
	const float PlaneY = GetOwner()->GetActorLocation().Y;  // sweeps run in the gameplay plane, weapon is drawn at +Y
	TArray<FVector> Prev; for (int32 i = 0; i < Weapon->Columns.Num(); ++i) { FVector P = Weapon->ColumnWorld(i); P.Y = PlaneY; Prev.Add(P); }
	const bool bSweeping = State == EFCSwingState::Swing || State == EFCSwingState::Brake;

	float Alpha = 0.f;
	switch (State)
	{
	case EFCSwingState::Rest:    Alpha = PD(LowEnd(), PDStiffness) + TauG / I; break;
	case EFCSwingState::Recover: Alpha = PD(SwingTarget, PDStiffness) + TauG / I; break;
	case EFCSwingState::Windup:  Alpha = Drive(WindTarget, PDStiffness * 4.f, PlayerTorque * 1.2f); break;
	case EFCSwingState::Charge:  Alpha = Drive(ChargeAngleDeg, PDStiffness, PlayerTorque * DriveTorqueMul); break;
	case EFCSwingState::Guard:   Alpha = Drive(GuardAngleDeg, PDStiffness, PlayerTorque * GuardTorqueMul); break;
	case EFCSwingState::Swing:   Alpha = (Dir * PlayerTorque * TorqueMul + TauG + Drag) / I; break;
	case EFCSwingState::Brake:   Alpha = (-Dir * PlayerTorque * BrakeMul + TauG + Drag) / I; break;
	}
	if (!FMath::IsFinite(Alpha)) { Alpha = 0.f; Omega = 0.f; }
	Omega = FMath::Clamp(Omega + Alpha * h, -MaxOmega, MaxOmega);
	Theta += FMath::RadiansToDegrees(Omega) * h;
	{
		// Tip clamp: the tip never goes below the feet (front side theta >= min; back side mirrored).
		const float Mn = ThetaMin(), Mx = 180.f - Mn;
		if (Theta <= 90.f && Theta < Mn) { Theta = Mn; Omega = FMath::Max(0.f, -Omega * 0.1f); }
		else if (Theta > 90.f && Theta > Mx) { Theta = Mx; Omega = FMath::Min(0.f, -Omega * 0.1f); }
	}
	StateTime += h; SwingClock += h;

	switch (State)
	{
	case EFCSwingState::Windup:
		if (FMath::Abs(Theta - WindTarget) < 1.5f || StateTime > WindTime) { State = EFCSwingState::Swing; StateTime = 0.f; }
		break;
	case EFCSwingState::Swing:
		if (Dir * (Theta - SwingTarget) >= 0.f || StateTime > 1.5f) { LastSwingDur = SwingClock; State = EFCSwingState::Brake; StateTime = 0.f; }
		break;
	case EFCSwingState::Brake:
		if (Dir * Omega <= 0.f) { Omega = 0.f; State = EFCSwingState::Recover; StateTime = 0.f; if (Buffered) EnterRest(); }
		break;
	case EFCSwingState::Recover:
		if (FMath::Abs(Theta - SwingTarget) < 3.f || (StateTime > 0.08f && FMath::Abs(Omega) < 1.5f)) EnterRest();
		break;
	case EFCSwingState::Rest:
		RestIdle += h;
		if (RestIdle > 0.6f) bDownNext = true;  // combo resets after a pause
		break;
	case EFCSwingState::Charge:
		Charge = FMath::Min(1.f, Charge + h / (ChargeTimeRef * FMath::Sqrt(I / ISword)));
		break;
	case EFCSwingState::Guard:
		if (GuardPhase == 1) { if (StateTime >= ParryWindowLen()) { GuardPhase = 2; StateTime = 0.f; } }
		else if (StateTime >= ParryRecoveryLen()) EnterRest();
		break;
	default: break;
	}

	PlaceWeapon(Theta);
	if (bSweeping)
	{
		TArray<FVector> Cur; for (int32 i = 0; i < Weapon->Columns.Num(); ++i) { FVector P = Weapon->ColumnWorld(i); P.Y = PlaneY; Cur.Add(P); }
		Sweep(Prev, Cur);
	}
}

void UFCSwingComponent::Sweep(const TArray<FVector>& Prev, const TArray<FVector>& Cur)
{
	struct FCand { float Dmg = 0.f, Impact = 0.f; FVector Dir = FVector::ZeroVector; };
	TMap<AActor*, FCand> Best;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(FCSwing), false, GetOwner());
	Q.AddIgnoredActor(Weapon);
	const FCollisionShape Sphere = FCollisionShape::MakeSphere(AFCDotWeapon::CellCm * 1.3f);
	const float W = FMath::Abs(Omega);
	for (int32 i = 0; i < Weapon->Columns.Num(); ++i)
	{
		const FFCColumn& Col = Weapon->Columns[i];
		if (Col.DistM <= 0.f || Prev[i].Equals(Cur[i], 0.01f)) continue;
		if (GFCDebugHitboxes) DrawDebugSphere(GetWorld(), Cur[i], Sphere.GetSphereRadius(), 8, FColor::Green, false, 0.f);
			TArray<FHitResult> Hits;
		if (!GetWorld()->SweepMultiByChannel(Hits, Prev[i], Cur[i], FQuat::Identity, ECC_Visibility, Sphere, Q)) continue;
		const float V = W * Col.DistM;
		const float Impact = Col.Mass * V;
		const float Dmg = Col.Mass * FMath::Pow(V, DamageExponent) * DamageScale;
		for (const FHitResult& Hit : Hits)
		{
			AActor* T = Hit.GetActor();
			if (!T || !Cast<IFCHittable>(T) || HitActors.Contains(T)) continue;
			FCand& C = Best.FindOrAdd(T);
			if (Impact > C.Impact) { C.Impact = Impact; C.Dmg = Dmg; C.Dir = (Cur[i] - Prev[i]).GetSafeNormal(); }
		}
	}
	for (const TPair<AActor*, FCand>& KV : Best)
	{
		HitActors.Add(KV.Key);
		ApplyHit(KV.Key, KV.Value.Dmg, KV.Value.Impact, KV.Value.Dir);
	}
}

void UFCSwingComponent::ApplyHit(AActor* T, float Dmg, float Impact, const FVector& Dir3)
{
	const int32 Stage = FMath::Min(2, (Impact >= LargeImpact ? 2 : Impact >= MediumImpact ? 1 : 0) + StageBonus);
	static const TCHAR* StageName[] = { TEXT("small"), TEXT("medium"), TEXT("LARGE") };
	LastHitText = FString::Printf(TEXT("dmg %.1f  impact %.1f  (%s)"), Dmg, Impact, StageName[Stage]);

	if (IFCHittable* H = Cast<IFCHittable>(T)) H->ReceiveFCHit(Dmg, Stage, Dir3);
	static const FColor Colors[] = { FColor::White, FColor::Yellow, FColor::Red };
	DrawDebugString(GetWorld(), T->GetActorLocation() + FVector(0, 0, 130.f), FString::Printf(TEXT("%.0f"), Dmg), nullptr, Colors[Stage], 1.f, true, 1.5f + Stage);

	const float Stops[] = { HitStopSmall, HitStopMedium, HitStopLarge };
	const float Shakes[] = { ShakeSmall, ShakeMedium, ShakeLarge };
	StartTimeFx(Stops[Stage], Stage == 2);
	FlashV = 1.f;
	if (AFCPencilCharacter* C = Cast<AFCPencilCharacter>(GetOwner()))
		C->LaunchCharacter(FVector((C->bFacingRight ? -1.f : 1.f) * HitRecoil * (1.f + Stage * 0.5f), 0.f, 0.f), false, false);
	if (AFCPencilCharacter* C = Cast<AFCPencilCharacter>(GetOwner())) C->AddCameraShake(Shakes[Stage], 0.2f + 0.1f * Stage);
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
