#pragma once
#include "CoreMinimal.h"
#include "FCDummyTarget.h"
#include "FCParryDummy.generated.h"

class UMaterialInstanceDynamic;

/** Training dummy B: repeats idle -> telegraph -> strike -> recovery with a small arm. Damage 0; parry it to stagger it. */
UCLASS()
class AFCParryDummy : public AFCDummyTarget
{
	GENERATED_BODY()
public:
	AFCParryDummy();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	/** Parry handler: attacker staggers (tilts back, skips cycles) for StaggerTime seconds. */
	void OnParried(float StaggerTime);

	UFUNCTION(BlueprintCallable, Category = "Test") FString GetPhaseName() const;
	/** Seconds until the strike; -1 if not in telegraph. */
	UFUNCTION(BlueprintCallable, Category = "Test") float GetTimeToStrike() const;
	/** Rehearsal: false keeps the dummy idle (no telegraph/strike). */
	bool bAttackEnabled = true;
	UPROPERTY(BlueprintReadOnly, VisibleAnywhere, Category = "Test") int32 ParryCount = 0;
	UPROPERTY(BlueprintReadOnly, VisibleAnywhere, Category = "Test") int32 HitCount = 0;

	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> ArmPivot;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Arm;
	UPROPERTY(EditAnywhere, Category = "Attack") float IdleTime = 1.2f;
	UPROPERTY(EditAnywhere, Category = "Attack") float TelegraphTime = 0.6f;
	UPROPERTY(EditAnywhere, Category = "Attack") float StrikeTime = 0.1f;
	UPROPERTY(EditAnywhere, Category = "Attack") float RecoveryTime = 0.5f;
	UPROPERTY(EditAnywhere, Category = "Attack") float RingStartRadius = 160.f;
	UPROPERTY(EditAnywhere, Category = "Attack") float RingEndRadius = 25.f;
	UPROPERTY(EditAnywhere, Category = "Attack") float RangeX = 250.f;

private:
	enum class EPhase : uint8 { Idle, Telegraph, Strike, Recovery, Stagger };
	EPhase Phase = EPhase::Idle;
	float PhaseT = 0.f, StaggerLen = 0.f, FaceSign = 1.f, TiltBlend = 0.f;
	bool bResolved = false;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MID;
	void SetPhase(EPhase P) { Phase = P; PhaseT = 0.f; }
	void SetColor(const FLinearColor& C);
};
