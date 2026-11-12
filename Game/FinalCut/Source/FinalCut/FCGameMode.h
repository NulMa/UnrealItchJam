#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "FCGameMode.generated.h"

/** Pencil pawn + cursor controller; spawns two dummy targets ahead of the player. */
UCLASS()
class AFCGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	AFCGameMode();
	virtual void BeginPlay() override;
};
