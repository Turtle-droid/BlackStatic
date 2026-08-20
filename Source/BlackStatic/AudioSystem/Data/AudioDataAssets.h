#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "AudioSystemTypes.h"
#include "AudioDataAssets.generated.h"

class USoundBase;
class USoundAttenuation;
class UReverbEffect;

// Defines a complete, reusable environmental audio space: music stems, ambience, random stings,
// and (optionally) interior acoustics/reverb. Author these in the Content Browser
// (e.g. DA_Zone_GraniteVault, DA_Zone_SurfaceShed, DA_Zone_ConcreteCorridor) and assign one to a
// UAudioZoneComponent placed in the level. Replaces the old AAudioZone / AInteriorAudioZone
// per-instance config structs with a single shared, data-driven definition.
UCLASS(BlueprintType)
class BLACKSTATIC_API UAudioZoneDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	virtual FPrimaryAssetId GetPrimaryAssetId() const override;

	// --- Zone Identity & Priority ---

	// Higher priority zones win when multiple zones overlap (e.g. a small interior room nested
	// inside a large exterior valley). Drives UAudioManagerSubsystem's ActiveZoneStack ordering.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Zone Identity")
	int32 Priority = 0;

	// Free-form identifier for gameplay/debug lookups (e.g. reverb tag override, StateTree queries).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Zone Identity")
	FName ZoneTag;

	// --- Music Configuration ---
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Music")
	FZoneMusicData MusicData;

	// --- Ambience Configuration ---
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ambience")
	TObjectPtr<USoundBase> DayAmbience;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ambience")
	TObjectPtr<USoundBase> NightAmbience;

	// --- Random Stings / Sounds ---
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ambience|Random Sounds")
	TArray<TObjectPtr<USoundBase>> RandomSounds;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ambience|Random Sounds", meta = (ClampMin = "0.0"))
	float MinRandomDelay = 5.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ambience|Random Sounds", meta = (ClampMin = "0.0"))
	float MaxRandomDelay = 15.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ambience|Random Sounds")
	TObjectPtr<USoundAttenuation> RandomSoundAttenuation;

	// --- Interior Acoustics & Reverb ---

	// If true, this zone dampens/low-passes the exterior ambience bed and (optionally) activates
	// ReverbEffect while active - unifying what used to be the separate AInteriorAudioZone system.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Interior Acoustics")
	bool bIsInterior = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Interior Acoustics", meta = (EditCondition = "bIsInterior"))
	TObjectPtr<UReverbEffect> ReverbEffect;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Interior Acoustics", meta = (EditCondition = "bIsInterior", ClampMin = "0.0"))
	float ReverbVolume = 1.0f;

	// Crossfade/transition duration used for ambience, reverb, and mix changes driven by this zone.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Interior Acoustics", meta = (ClampMin = "0.0"))
	float FadeTime = 2.0f;

	// Outdoor ambience volume multiplier applied while inside (0 = fully silenced, 1 = unaffected).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Interior Acoustics", meta = (EditCondition = "bIsInterior", ClampMin = "0.0", ClampMax = "1.0"))
	float ExteriorAmbienceDampening = 0.15f;

	// Low-pass cutoff (Hz) applied to the OutdoorAmbienceSoundClass while inside. 20000 = unfiltered.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Interior Acoustics", meta = (EditCondition = "bIsInterior", ClampMin = "20.0", ClampMax = "20000.0"))
	float LowPassCutoff = 20000.0f;

	// Returns the ambience sound appropriate for the given time of day.
	UFUNCTION(BlueprintPure, Category = "Ambience")
	USoundBase* GetAmbienceForTimeOfDay(ETimeOfDay TimeOfDay) const;
};

// Maps physical surface types (Project Settings > Physics > Physical Surface) to footstep sounds.
// Author reusable sets in the Content Browser (e.g. DA_Footsteps_Default) and assign one to
// UAudioManagerSubsystem so PlayFootstepFromSocket can resolve a sound per surface hit.
UCLASS(BlueprintType)
class BLACKSTATIC_API UFootstepDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	virtual FPrimaryAssetId GetPrimaryAssetId() const override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Footsteps")
	TObjectPtr<USoundBase> DefaultSound;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Footsteps")
	TMap<TEnumAsByte<EPhysicalSurface>, TObjectPtr<USoundBase>> SurfaceSoundMap;

	// Returns the sound mapped to SurfaceType, falling back to DefaultSound if unmapped or null.
	UFUNCTION(BlueprintPure, Category = "Footsteps")
	USoundBase* GetSoundForSurface(EPhysicalSurface SurfaceType) const;
};
