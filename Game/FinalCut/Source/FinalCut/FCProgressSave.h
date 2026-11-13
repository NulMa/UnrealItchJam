#pragma once
#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "FCProgression.h"  // [H3] FFCProgressionData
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
	/** Player weapon design (survives level changes): editor art rows + name; empty = default preset. */
	UPROPERTY() TArray<FString> WeaponArt;
	UPROPERTY() FString WeaponName;
	UPROPERTY() int32 WeaponPresetIdx = 0;
	/** Scene 2 (Malttugi, Lvl_Madang): best take that cleared it (0 = not yet) + cleared flag (ending seen). */
	UPROPERTY() int32 BestTakeScene2 = 0;
	UPROPERTY() bool bScene2Cleared = false;
	/** [H3] Points, upgrades, unlocks, challenges, equipped core (owned by UFCProgression; SaveProgress copies it in). */
	UPROPERTY() FFCProgressionData Prog;
};
