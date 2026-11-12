#pragma once
#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "FCHittable.generated.h"

extern bool GFCDebugHitboxes;  // H toggle

UINTERFACE(MinimalAPI)
class UFCHittable : public UInterface
{
	GENERATED_BODY()
};

/** Anything the dot weapon swing can damage. Stage: 0 small / 1 medium / 2 large. */
class IFCHittable
{
	GENERATED_BODY()
public:
	virtual void ReceiveFCHit(float Damage, int32 Stage, const FVector& Dir) = 0;
	/** Extra shove from a swing (cm/s impulse, XZ). Default: ignored. */
	virtual void ReceiveFCKnockback(const FVector& Impulse) {}
};
