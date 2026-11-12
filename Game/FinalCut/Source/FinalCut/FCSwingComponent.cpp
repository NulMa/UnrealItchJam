#include "FCSwingComponent.h"
#include "FCDotWeapon.h"
#include "FCHittable.h"
#include "FCPencilCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "DrawDebugHelpers.h"
#include "GameFramework/CharacterMovementComponent.h"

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

void UFCSwingComponent::ResetToRest()
{
	State = EFCSwingState::Rest; RestSign = PendingRestSign = -1;
	RestUnwrapped = Theta = SwingTarget = -RestAngleDeg;
	Omega = 0.f; Buffered = 0; HitActors.Reset();
	PlaceWeapon(Theta);
}

float UFCSwingComponent::GetTipSpeed() const { return Weapon ? FMath::Abs(Omega) * Weapon->Reach : 0.f; }

void UFCSwingComponent::PlaceWeapon(float ThetaDeg) const
{
	const AFCPencilCharacter* C = Cast<AFCPencilCharacter>(GetOwner());
	const bool bR = C ? C->bFacingRight : true;
	const FVector Off(HandleOffset.X * (bR ? 1.f : -1.f), HandleOffset.Y, HandleOffset.Z);
	Weapon->SetPose(GetOwner()->GetActorLocation() + Off, ThetaDeg, bR);
}

void UFCSwingComponent::RequestSwing(bool bRightClick)
{
	if (!Weapon) return;
	Buffered = bRightClick ? 2 : 1; BufferAge = 0.f;  // single-slot input buffer (InputBuffer s)
	if (State == EFCSwingState::Rest) StartSwing(bRightClick);
	else if (State == EFCSwingState::Recover) EnterRest();  // recovery/overshoot is cancelable
}

void UFCSwingComponent::StartSwing(bool bRightClick)
{
	// A(-55) -> B(+55): left click goes the short way (+110), right click the long way back (-250); mirrored from B.
	Dir = bRightClick ? (float)RestSign : -(float)RestSign;
	SwingTarget = RestUnwrapped + Dir * (bRightClick ? BackArcDeg : FrontArcDeg);
	PendingRestSign = -RestSign;
	const float Heavy = FMath::Clamp(Weapon->Mass / 20.f, 0.f, 1.f);  // heavier -> longer wind-up
	WindTarget = Theta - Dir * FMath::Lerp(4.f, 8.f, Heavy);
	WindTime = FMath::Lerp(0.04f, 0.08f, Heavy);
	State = EFCSwingState::Windup; StateTime = 0.f; Buffered = 0; HitActors.Reset(); SwingClock = 0.f;
	if (AFCPencilCharacter* C = Cast<AFCPencilCharacter>(GetOwner()))
		C->LaunchCharacter(FVector((C->bFacingRight ? 1.f : -1.f) * FMath::Lerp(LungeLight, LungeHeavy, Heavy), 0.f, 0.f), false, false);
}

void UFCSwingComponent::EnterRest()
{
	const float NewRest = PendingRestSign * RestAngleDeg;
	Theta -= SwingTarget - NewRest;  // un-wrap multiples of 360
	RestUnwrapped = NewRest; RestSign = PendingRestSign;
	State = EFCSwingState::Rest;
	if (Buffered) StartSwing(Buffered == 2);
}

void UFCSwingComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!Weapon || DeltaTime <= 0.f) return;
	const int32 N = FMath::Clamp(FMath::CeilToInt(DeltaTime * 240.f), 1, 4);
	for (int32 i = 0; i < N; ++i) Step(DeltaTime / N);
	if (Buffered && (BufferAge += DeltaTime) > InputBuffer) Buffered = 0;
	FlashV = FMath::Max(0.f, FlashV - DeltaTime * 6.f);
	Weapon->SetFlash(FlashV);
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

	PlaceWeapon(Theta);
	const float PlaneY = GetOwner()->GetActorLocation().Y;  // sweeps run in the gameplay plane, weapon is drawn at +Y
	TArray<FVector> Prev; for (int32 i = 0; i < Weapon->Columns.Num(); ++i) { FVector P = Weapon->ColumnWorld(i); P.Y = PlaneY; Prev.Add(P); }
	const bool bSweeping = State == EFCSwingState::Swing || State == EFCSwingState::Brake;

	float Alpha = 0.f;
	switch (State)
	{
	case EFCSwingState::Rest:    Alpha = PD(RestUnwrapped, PDStiffness) + TauG / I; break;
	case EFCSwingState::Recover: Alpha = PD(SwingTarget, PDStiffness) + TauG / I; break;
	case EFCSwingState::Windup:  Alpha = PD(WindTarget, PDStiffness * 4.f) + TauG / I; break;
	case EFCSwingState::Swing:   Alpha = (Dir * PlayerTorque + TauG + Drag) / I; break;
	case EFCSwingState::Brake:   Alpha = (-Dir * PlayerTorque * BrakeMul + TauG + Drag) / I; break;
	}
	Omega = FMath::Clamp(Omega + Alpha * h, -MaxOmega, MaxOmega);
	Theta += FMath::RadiansToDegrees(Omega) * h;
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
	const int32 Stage = Impact >= LargeImpact ? 2 : Impact >= MediumImpact ? 1 : 0;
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
