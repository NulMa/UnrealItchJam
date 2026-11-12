#pragma once
#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "FCProgressSave.generated.h"

/** Persistent progress: best (lowest) take that cleared Scene 1, and whether the rehearsal was ever completed. */
UCLASS()
class UFCProgressSave : public USaveGame
{
	GENERATED_BODY()
public:
	static const TCHAR* SlotName() { return TEXT("FCProgress"); }
	UPROPERTY() int32 BestTakeScene1 = 0;   // 0 = not cleared yet
	UPROPERTY() bool bRehearsalDone = false;
	UPROPERTY() bool bHasNekoCore = false;
};
