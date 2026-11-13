#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Containers/Ticker.h"
#include "FCHitInfo.h"
#include "FCSwingComponent.generated.h"

class AFCDotWeapon;
class AActor;

UENUM()
enum class EFCSwingState : uint8 { Rest, Windup, Swing, Brake, Recover, Charge, Guard };

/**
 * Rigid-body pendulum swing about the handle (angle theta in the XZ plane).
 * Torque-driven swing -> brake (overshoot grows with weight) -> PD recovery to rest pose A(-55) / B(+55).
 */
/** Nominal front-swing numbers for a weapon (editor preview). */
struct FFCSwingPlan { float AngStart = 80.f, AngEnd = -30.f; float T = 0.f, Antic = 0.f, Strike = 0.f, Hold = 0.f, Recover = 0.f, PeakOmega = 0.f, PeakTip = 0.f; };

UCLASS(ClassGroup = (FinalCut), meta = (BlueprintSpawnableComponent))
class UFCSwingComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UFCSwingComponent();
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	void SetWeapon(AFCDotWeapon* InWeapon);
	void ResetToRest();
	/** Left button: tap (<HoldTime) = front swing, hold = charge (behind head) and release = overhead slam. */
	void LeftPressed();
	void LeftReleased();
	/** Right button: parry (raise weapon to guard angle). */
	void RightPressed();
	/** Called by an attacker during its strike. Returns true (and the stagger time) if the parry window is open. */
	bool TryParry(AActor* Attacker, float& OutStagger);
	bool IsParryWindowActive() const { return State == EFCSwingState::Guard && GuardPhase == 1; }
	/** [H3] + parry upgrade, x1.5 with the sword core. */
	float ParryWindowLen() const;
	float ParryRecoveryLen() const { return FMath::Lerp(0.20f, 0.45f, ParryT()); }
	FString GetStateText() const;
	float ParryT() const;
	/** Same formulas as StartSwing for a nominal overhead-to-low front swing, without a spawned weapon. */
	FFCSwingPlan PlanFrontSwing(float InInertia, float InReach) const;
	/** Hit damage of a column: mass x (omega * dist)^k x DamageScale. */
	float DamageAt(float ColMass, float InOmega, float DistM) const { return ColMass * FMath::Pow(InOmega * DistM, DamageExponent) * DamageScale; }
	/** External juice (cat reflect etc.): real-time hit-stop, optional slow-mo tail. */
	void PlayTimeFx(float StopTime, bool bSlowMo) { StartTimeFx(StopTime, bSlowMo); }
	float GetCharge() const { return Charge; }

	// --- Tuning ---
	UPROPERTY(EditAnywhere, Category = "Swing") float PlayerTorque = 6000.f;   // N*m
	UPROPERTY(EditAnywhere, Category = "Swing") float BrakeMul = 1.5f;
	UPROPERTY(EditAnywhere, Category = "Swing") float DampingCoef = 0.05f;   // quadratic air drag (N*m per (rad/s)^2)
	UPROPERTY(EditAnywhere, Category = "Swing") float GravityScale = 1.f;
	UPROPERTY(EditAnywhere, Category = "Swing") float PDStiffness = 200.f;   // 1/s^2, critically damped
	UPROPERTY(EditAnywhere, Category = "Swing") float HoldTime = 0.14f;       // tap/hold threshold
	UPROPERTY(EditAnywhere, Category = "Swing") float HighAngleDeg = 80.f;    // combo top
	UPROPERTY(EditAnywhere, Category = "Swing") float ChargeAngleDeg = 160.f; // behind the head
	UPROPERTY(EditAnywhere, Category = "Swing") float ChargeTimeRef = 0.5f;   // s for the reference sword (scaled by sqrt(I/ISword))
	UPROPERTY(EditAnywhere, Category = "Swing") float ChargeTorqueBonus = 0.8f;
	UPROPERTY(EditAnywhere, Category = "Swing") float LowEndMinDeg = -30.f;
	UPROPERTY(EditAnywhere, Category = "Swing") float DriveTorqueMul = 0.5f;  // charge raise torque (x PlayerTorque)
	UPROPERTY(EditAnywhere, Category = "Parry") float GuardAngleDeg = 60.f;
	UPROPERTY(EditAnywhere, Category = "Parry") float GuardTolDeg = 15.f;
	UPROPERTY(EditAnywhere, Category = "Parry") float GuardTorqueMul = 0.8f;
	UPROPERTY(EditAnywhere, Category = "Parry") float IDagger = 3.9f;
	UPROPERTY(EditAnywhere, Category = "Parry") float ISword = 41.f;
	UPROPERTY(EditAnywhere, Category = "Parry") float IHammer = 173.f;
	UPROPERTY(EditAnywhere, Category = "Swing") float MaxOmega = 30.f;       // rad/s cap
	UPROPERTY(EditAnywhere, Category = "Swing") FVector HandleOffset = FVector(25.f, 120.f, 10.f);  // Y +120: always in front of gameplay objects
	UPROPERTY(EditAnywhere, Category = "Swing") float InputBuffer = 0.2f;
	UPROPERTY(EditAnywhere, Category = "Swing") float LungeLight = 450.f;
	UPROPERTY(EditAnywhere, Category = "Swing") float LungeHeavy = 200.f;
	UPROPERTY(EditAnywhere, Category = "Swing") float HitRecoil = 120.f;
	UPROPERTY(EditAnywhere, Category = "Swing") float TrailTime = 0.12f;

	UPROPERTY(EditAnywhere, Category = "Damage") float DamageExponent = 0.6f;
	UPROPERTY(EditAnywhere, Category = "Damage") float DamageScale = 1.f;
	UPROPERTY(EditAnywhere, Category = "Damage") float MediumImpact = 60.f;
	UPROPERTY(EditAnywhere, Category = "Damage") float LargeImpact = 200.f;

	UPROPERTY(EditAnywhere, Category = "Juice") float HitStopSmall = 0.03f;
	UPROPERTY(EditAnywhere, Category = "Juice") float HitStopMedium = 0.06f;
	UPROPERTY(EditAnywhere, Category = "Juice") float HitStopLarge = 0.12f;
	UPROPERTY(EditAnywhere, Category = "Juice") float HitStopDilation = 0.05f;
	UPROPERTY(EditAnywhere, Category = "Juice") float ShakeSmall = 4.f;     // cm
	UPROPERTY(EditAnywhere, Category = "Juice") float ShakeMedium = 12.f;
	UPROPERTY(EditAnywhere, Category = "Juice") float ShakeLarge = 28.f;
	UPROPERTY(EditAnywhere, Category = "Juice") float SlowMoTime = 0.3f;    // real seconds, large hit only
	UPROPERTY(EditAnywhere, Category = "Juice") float SlowMoDilation = 0.3f;

	// --- Debug read-outs ---
	float GetOmega() const { return Omega; }
	float GetTheta() const { return Theta; }
	float GetTipSpeed() const;
	float GetPeakOmega() const { return PeakOmega; }
	float GetPeakTipSpeed() const;
	FString GetPhaseText() const;
	/** Attack body pose: true during strike+hold; duration for the sprite flipbook; lean 0..1 (strike progress). */
	bool IsAttackPose() const { return State == EFCSwingState::Swing || State == EFCSwingState::Brake; }
	float GetAttackPoseDur() const { return StrikeDur + HoldDur; }
	float GetLeanAlpha() const { return State == EFCSwingState::Swing ? FMath::Clamp(StateTime / FMath::Max(StrikeDur, 0.001f), 0.f, 1.f) : 0.f; }
	FString GetLastHitText() const { return LastHitText; }
	float GetLastSwingDur() const { return LastSwingDur; }
	bool IsSwinging() const { return State == EFCSwingState::Swing || State == EFCSwingState::Brake; }

	UPROPERTY() TObjectPtr<AFCDotWeapon> Weapon;

	// ---------------- [H3] cores / parts / progression ----------------
	/** Re-read core (progression), upgrade multipliers and the weapon's special parts. Called from ResetToRest. */
	void RefreshLoadout();
	uint8 GetCore() const { return CoreId; }
	/** State text + core / attack kind / combo / stance / parts (test hook GetSwingStateText). */
	FString GetDebugText() const;
	bool IsCounterStance() const { return bStance; }
	EFCAttackKind GetAttackKind() const { return Kind; }
	/** Launcher projectile hit (FCLauncherShot). */
	void DealLauncherHit(AActor* T, float Dmg, const FVector& Dir, const FVector& Pt);
	UPROPERTY(EditAnywhere, Category = "Core") float DaggerSpeedMul = 3.f;
	UPROPERTY(EditAnywhere, Category = "Core") float DaggerDamageMul = 0.6f;    // per combo hit (3x speed alone = x1.93 damage)
	UPROPERTY(EditAnywhere, Category = "Core") float SwordParryMul = 1.5f;
	UPROPERTY(EditAnywhere, Category = "Core") float StanceMaxTime = 1.0f;
	UPROPERTY(EditAnywhere, Category = "Core") float CounterDamageMul = 1.5f;
	UPROPERTY(EditAnywhere, Category = "Core") float HammerSlamMul = 1.25f;
	UPROPERTY(EditAnywhere, Category = "Core") float AxeBleedFrac = 0.35f;
	UPROPERTY(EditAnywhere, Category = "Core") float BleedTime = 3.f;
	UPROPERTY(EditAnywhere, Category = "Core") int32 BleedTicks = 6;
	UPROPERTY(EditAnywhere, Category = "Core") float ThrustCm = 60.f;
	UPROPERTY(EditAnywhere, Category = "Core") float DashThrustCm = 85.f;
	UPROPERTY(EditAnywhere, Category = "Core") float ThrustDamageMul = 0.8f;    // vs the equivalent tap swing
	UPROPERTY(EditAnywhere, Category = "Core") float DashThrustDamageMul = 1.3f;
	UPROPERTY(EditAnywhere, Category = "Core") float DashSpeed = 1800.f;        // cm/s launch (~1.5-2 m)
	UPROPERTY(EditAnywhere, Category = "Parts") float EchoDelay = 0.5f;
	UPROPERTY(EditAnywhere, Category = "Parts") float EchoDamageMul = 0.5f;
	UPROPERTY(EditAnywhere, Category = "Parts") float EchoRecoverAdd = 0.08f;
	UPROPERTY(EditAnywhere, Category = "Parts") float BoosterSpeedMul = 1.3f;
	UPROPERTY(EditAnywhere, Category = "Parts") float BoosterRecoil = 700.f;
	UPROPERTY(EditAnywhere, Category = "Parts") float LauncherInterval = 4.f;
	UPROPERTY(EditAnywhere, Category = "Parts") float LauncherRange = 1800.f;

private:
	// [H3]
	void StartAttack(EFCAttackKind K);
	void BeginCounterStance();
	float AimAngleDeg() const;
	void DealHit(AActor* T, const FFCHitInfo& Info, const FVector& Dir, const FVector& Pt, bool bJuice);
	void TickExtras(float Dt);
	void FireLauncher();
	uint8 CoreId = 0;
	EFCAttackKind Kind = EFCAttackKind::Tap;
	float AtkDamageMul = 1.f, AtkCharge = 0.f, SwingTimeMul = 1.f, ChargeTimeMul = 1.f, ParryBonus = 0.f;
	int32 ComboLeft = 0, ComboIdx = 0, ComboHits = 0;
	TWeakObjectPtr<AActor> ComboTarget;
	bool bStance = false, bHasEcho = false, bHasBooster = false, bHasLauncher = false, bHasThread = false;
	float ThrustOff = 0.f, ThrustStart = 0.f, ThrustFrom = 0.f, ThrustTo = 0.f, AimDeg = 0.f, ThrustTapPeak = 0.f, LauncherT = 0.f, SweepW = 0.f;
	bool IsThrustKind() const { return Kind == EFCAttackKind::Thrust || Kind == EFCAttackKind::DashThrust; }
	struct FBleed { TWeakObjectPtr<AActor> Target; float PerTick = 0.f, Timer = 0.f; int32 Left = 0; uint8 Core = 0; };
	struct FEcho { TWeakObjectPtr<AActor> Target; FFCHitInfo Info; FVector Dir, Pt; float Delay = 0.f; };
	TArray<FBleed> Bleeds;
	TArray<FEcho> Echoes;
	void Step(float h);
	void StartSwing(bool bFromCharge);
	void StartParry();
	void StartBuffered();
	void BeginCharge();
	void EnterRest();
	void RequestSwing();
	float ThetaMin() const;
	float LowEnd() const;
	void Sweep(const TArray<FVector>& Prev, const TArray<FVector>& Cur);
	void ApplyHit(AActor* T, float Dmg, float Impact, const FVector& Dir, const FVector& Pt = FVector::ZeroVector, int32 ColIdx = -1);
	void StartTimeFx(float StopTime, bool bSlowMo);
	bool TimeFxTick(float RealDt);
	void PlaceWeapon(float ThetaDeg) const;
	void AgeTrail(float Dt);
	void AddTrailSample();
	void Approach(float Target, float K, float h);

	EFCSwingState State = EFCSwingState::Rest;
	float Theta = -30.f, Omega = 0.f, StateTime = 0.f;
	float SwingTarget = -30.f, WindTarget = 0.f, WindTime = 0.1f;
	float Dir = 1.f, TorqueMul = 1.f, Charge = 0.f, ChargePhase = 0.f, RestIdle = 0.f;
	int32 StageBonus = 0, GuardPhase = 0;
	bool bDownNext = true, bLeftDown = false, bChargeBegun = false;
	double LeftPressT = 0.0;
	int32 Buffered = 0;  // 0 none, 1 left tap, 2 parry
	float BufferAge = 0.f, SwingClock = 0.f, LastSwingDur = 0.f, FlashV = 0.f;
	// Authored swing curve (Windup = anticipation, Swing = strike, Brake = impact hold, Recover)
	float AnticDur = 0.1f, StrikeDur = 0.08f, HoldDur = 0.08f, RecoverDur = 0.2f;
	float AnticFrom = 0.f, AnticTo = 0.f, StrikeA = 0.f, StrikeE = 0.f, OvDeg = 0.f, PlannedPeak = 1.f;
	bool bSlamSwing = false;
	float PeakOmega = 0.f, StretchCur = 1.f, TrailWide = 0.f;
	bool bHitThisSwing = false, bHoldExtended = false;
	TArray<FVector> TrailInner, TrailTip;
	TArray<float> TrailAge;
	TSet<TObjectPtr<AActor>> HitActors;
	FString LastHitText = TEXT("-");

	FTSTicker::FDelegateHandle TimeHandle;
	float StopLeft = 0.f, SlowLeft = 0.f;
};
