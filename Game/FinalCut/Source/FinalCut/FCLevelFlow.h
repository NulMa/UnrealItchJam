#pragma once
#include "CoreMinimal.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"

/** Which of the game's maps we are in, and how to hop between them. Header-only. */
namespace FCLevelFlow
{
	inline const TCHAR* RehearsalMapPath() { return TEXT("/Game/FinalCut/Maps/Lvl_Rehearsal"); }
	inline const TCHAR* StageMapPath() { return TEXT("/Game/FinalCut/Maps/Lvl_Spike"); }
	inline const TCHAR* OptFromRehearsal() { return TEXT("FromRehearsal"); }  // opened by the rehearsal -> Scene 1 transition
	inline const TCHAR* OptNoTitle() { return TEXT("NoTitle"); }              // skip the title screen (back-to-rehearsal from Scene Select)

	/** Set right before OpenLevel by the pencil; consumed by the next level's pencil BeginPlay to run the iris-open. */
	inline bool bTransitionInPending = false;

	/** Current map short name without the PIE prefix (UEDPIE_<n>_). */
	inline FString CurrentMapName(const UObject* WorldContext)
	{
		FString N = UGameplayStatics::GetCurrentLevelName(WorldContext, true);
		if (N.StartsWith(TEXT("UEDPIE_")))
		{
			const int32 U1 = N.Find(TEXT("_"), ESearchCase::CaseSensitive, ESearchDir::FromStart, 7);  // after "UEDPIE_<n>"
			if (U1 != INDEX_NONE) N = N.Mid(U1 + 1);
		}
		return N;
	}
	inline bool IsRehearsalMap(const UObject* WCO) { return CurrentMapName(WCO).Equals(TEXT("Lvl_Rehearsal"), ESearchCase::IgnoreCase); }
	inline bool IsStageMap(const UObject* WCO) { return CurrentMapName(WCO).Equals(TEXT("Lvl_Spike"), ESearchCase::IgnoreCase); }
	inline bool RehearsalMapExists() { return FPackageName::DoesPackageExist(RehearsalMapPath()); }
	inline bool StageMapExists() { return FPackageName::DoesPackageExist(StageMapPath()); }

	// ---- Scene 2: talchum madang courtyard (Malttugi) ----
	inline const TCHAR* MadangMapPath() { return TEXT("/Game/FinalCut/Maps/Lvl_Madang"); }
	inline bool IsMadangMap(const UObject* WCO) { return CurrentMapName(WCO).Equals(TEXT("Lvl_Madang"), ESearchCase::IgnoreCase); }
	inline bool MadangMapExists() { return FPackageName::DoesPackageExist(MadangMapPath()); }
	/** A boss-arena map (Scene 1 or Scene 2). */
	inline bool IsArenaMap(const UObject* WCO) { return IsStageMap(WCO) || IsMadangMap(WCO); }
}
