#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "AudioSystemTypes.generated.h"

// Enum to define the current gameplay state for music
UENUM(BlueprintType)
enum class EGameplayState : uint8
{
	EGS_Exploration UMETA(DisplayName = "Exploration"),
	EGS_Tension     UMETA(DisplayName = "Tension"),
	EGS_Pursuit     UMETA(DisplayName = "Pursuit")
};

// Enum for time of day, used for ambience and sound parameters
UENUM(BlueprintType)
enum class ETimeOfDay : uint8
{
	ETOD_Day   UMETA(DisplayName = "Day"),
	ETOD_Night UMETA(DisplayName = "Night")
};

// A struct to hold the stems for a single music state (e.g., Exploration)
USTRUCT(BlueprintType)
struct FMusicStateData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Music")
	TObjectPtr<USoundWave> Intro;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Music")
	TArray<TObjectPtr<USoundWave>> Themes;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Music")
	TObjectPtr<USoundWave> Outro;
};

// This holds the music data for each gameplay state in a zone
USTRUCT(BlueprintType)
struct FZoneMusicData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Music")
	FMusicStateData Exploration;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Music")
	FMusicStateData Tension;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Music")
	FMusicStateData Pursuit;
};

// Holds all ambient sound assets for a zone
USTRUCT(BlueprintType)
struct FZoneAmbienceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ambience")
	TObjectPtr<USoundBase> DayAmbience;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ambience")
	TObjectPtr<USoundBase> NightAmbience;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ambience|Random Sounds")
	TArray<TObjectPtr<USoundBase>> RandomSounds;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ambience|Random Sounds", meta = (ClampMin = "0.0"))
	float MinRandomSoundDelay = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ambience|Random Sounds", meta = (ClampMin = "0.0"))
	float MaxRandomSoundDelay = 15.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ambience|Random Sounds")
	TObjectPtr<USoundAttenuation> RandomSoundAttenuation;
};

// Maps physical surface types (Project Settings > Physics > Physical Surface) to footstep sounds.
// Surface1-6 are expected to be configured as: Snow, Ice, Concrete, Metal, Wood, Obsidian Shards.
USTRUCT(BlueprintType)
struct FFootstepSurfaceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Footsteps")
	TObjectPtr<USoundBase> DefaultFootstepSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Footsteps")
	TMap<TEnumAsByte<EPhysicalSurface>, TObjectPtr<USoundBase>> SurfaceSounds;

	USoundBase* GetSoundForSurface(TEnumAsByte<EPhysicalSurface> SurfaceType) const
	{
		if (const TObjectPtr<USoundBase>* Found = SurfaceSounds.Find(SurfaceType))
		{
			if (*Found)
			{
				return *Found;
			}
		}
		return DefaultFootstepSound;
	}
};