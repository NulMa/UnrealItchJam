#include "FCSound.h"
#include "Sound/SoundBase.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/PlatformTime.h"

static TMap<FString, TWeakObjectPtr<USoundBase>> GSfxCache;
static TMap<FString, double> GSfxMissing;  // name -> time of the last failed load (retried every 10 s, logged once per retry)

static USoundBase* LoadSfx(const FString& Name)
{
	if (TWeakObjectPtr<USoundBase>* F = GSfxCache.Find(Name)) { if (F->IsValid()) return F->Get(); }
	const double Now = FPlatformTime::Seconds();
	if (const double* Miss = GSfxMissing.Find(Name)) { if (Now - *Miss < 10.0) return nullptr; }  // beat-driven callers ask several times a second
	USoundBase* S = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/FinalCut/Audio/%s.%s"), *Name, *Name));
	if (S) { S->AddToRoot(); GSfxCache.Add(Name, S); GSfxMissing.Remove(Name); }
	else { UE_LOG(LogTemp, Warning, TEXT("FCSound: missing %s"), *Name); GSfxMissing.Add(Name, Now); }
	return S;
}

static FString Pick(const FString& Prefix, int32 Count)
{
	return Count > 1 ? FString::Printf(TEXT("%s_%d"), *Prefix, FMath::RandRange(0, Count - 1)) : Prefix;
}

static float RandPitch(float P) { return P * FMath::FRandRange(0.94f, 1.06f); }

void FFCSound::Play2D(UObject* World, const FString& Prefix, int32 Count, float Volume, float Pitch)
{
	if (USoundBase* S = LoadSfx(Pick(Prefix, Count))) UGameplayStatics::PlaySound2D(World, S, Volume, RandPitch(Pitch));
}

void FFCSound::PlayOne2D(UObject* World, const FString& Name, float Volume, float Pitch)
{
	if (USoundBase* S = LoadSfx(Name)) UGameplayStatics::PlaySound2D(World, S, Volume, RandPitch(Pitch));
}

void FFCSound::PlayAt(UObject* World, const FString& Prefix, int32 Count, const FVector& Loc, float Volume, float Pitch)
{
	if (USoundBase* S = LoadSfx(Pick(Prefix, Count))) UGameplayStatics::PlaySoundAtLocation(World, S, Loc, Volume, RandPitch(Pitch));
}
