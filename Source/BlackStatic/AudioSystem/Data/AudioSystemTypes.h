#pragma once

#include "CoreMinimal.h"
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

// This holds the music data for each gameplay state in a zone. Embedded (rather than referenced)
// in UAudioZoneDataAsset since it is always authored per-zone, never shared/reused standalone.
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
