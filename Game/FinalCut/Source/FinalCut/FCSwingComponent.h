#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Containers/Ticker.h"
#include "FCSwingComponent.generated.h"

class AFCDotWeapon;
class AFCDummyTarget;

UENUM()
enum class EFCSwingState : uint8 { Rest, Windup, Swing, Brake, Recover };

/**
 * Rigid-body pendulum swing about the handle (angle theta in the XZ plane).
 * Torque-driven swing -> brake (overshoot grows with weight) -> PD recovery to rest pose A(-55) / B(+55).
 */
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
	/** bRight: right click (long reverse swing); else left click (short forward swing). */
	void RequestSwing(bool bRightClick);

	// --- Tuning ---
	UPROPERTY(EditAnywhere, Category = "Swing") float PlayerTorque = 60.f;   // N*m
	UPROPERTY(EditAnywhere, Category = "Swing") float BrakeMul = 1.5f;
	UPROPERTY(EditAnywhere, Category = "Swing") float DampingCoef = 0.05f;   // quadratic air drag (N*m per (rad/s)^2)
	UPROPERTY(EditAnywhere, Category = "Swing") float GravityScale = 1.f;
	UPROPERTY(EditAnywhere, Category = "Swing") float PDStiffness = 200.f;   // 1/s^2, critically damped
	UPROPERTY(EditAnywhere, Category = "Swing") float RestAngleDeg = 55.f;
	UPROPERTY(EditAnywhere, Category = "Swing") float FrontArcDeg = 110.f;
	UPROPERTY(EditAnywhere, Category = "Swing") float BackArcDeg = 250.f;
	UPROPERTY(EditAnywhere, Category = "Swing") float MaxOmega = 60.f;       // rad/s safety clamp
	UPROPERTY(EditAnywhere, Category = "Swing") FVector HandleOffset = FVector(25.f, 0.f, 10.f);

	UPROPERTY(EditAnywhere, Category = "Damage") float DamageExponent = 0.6f;
	UPROPERTY(EditAnywhere, Category = "Damage") float DamageScale = 5.f;
	UPROPERTY(EditAnywhere, Category = "Damage") float MediumImpact = 10.f;
	UPROPERTY(EditAnywhere, Category = "Damage") float LargeImpact = 25.f;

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
	FString GetLastHitText() const { return LastHitText; }

	UPROPERTY() TObjectPtr<AFCDotWeapon> Weapon;

private:
	void Step(float h);
	void StartSwing(bool bRightClick);
	void EnterRest();
	void Sweep(const TArray<FVector>& Prev, const TArray<FVector>& Cur);
	void ApplyHit(AFCDummyTarget* T, float Dmg, float Impact, const FVector& Dir);
	void StartTimeFx(float StopTime, bool bSlowMo);
	bool TimeFxTick(float RealDt);
	void PlaceWeapon(float ThetaDeg) const;

	EFCSwingState State = EFCSwingState::Rest;
	float Theta = -55.f, Omega = 0.f, StateTime = 0.f;
	float RestUnwrapped = -55.f, SwingTarget = -55.f, WindTarget = 0.f, WindTime = 0.1f;
	int32 RestSign = -1, PendingRestSign = -1;
	float Dir = 1.f;
	int32 Buffered = 0;  // 0 none, 1 left, 2 right
	TSet<TObjectPtr<AActor>> HitActors;
	FString LastHitText = TEXT("-");

	FTSTicker::FDelegateHandle TimeHandle;
	float StopLeft = 0.f, SlowLeft = 0.f;
};
