#pragma once
#include "CoreMinimal.h"

class UObject;

// Static SFX helper: loads a random variant "/Game/FinalCut/Audio/<Prefix>_<n>" (cached), random pitch +-6%.
struct FFCSound
{
	static void Play2D(UObject* World, const FString& Prefix, int32 Count, float Volume = 1.f, float Pitch = 1.f);
	static void PlayAt(UObject* World, const FString& Prefix, int32 Count, const FVector& Loc, float Volume = 1.f, float Pitch = 1.f);
	static void PlayOne2D(UObject* World, const FString& Name, float Volume = 1.f, float Pitch = 1.f);  // single asset, no suffix
};
