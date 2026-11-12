#pragma once
#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "FCPlayerController.generated.h"

/** Shows the mouse cursor (used for aim / facing) and keeps it visible while clicking. */
UCLASS()
class AFCPlayerController : public APlayerController
{
	GENERATED_BODY()
public:
	AFCPlayerController();
	virtual void BeginPlay() override;
};
