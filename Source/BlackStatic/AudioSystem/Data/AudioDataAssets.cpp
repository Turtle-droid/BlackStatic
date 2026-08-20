#include "AudioDataAssets.h"
#include "Sound/SoundBase.h"

FPrimaryAssetId UAudioZoneDataAsset::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(TEXT("AudioZoneData"), GetFName());
}

USoundBase* UAudioZoneDataAsset::GetAmbienceForTimeOfDay(ETimeOfDay TimeOfDay) const
{
	return (TimeOfDay == ETimeOfDay::ETOD_Day) ? DayAmbience : NightAmbience;
}

FPrimaryAssetId UFootstepDataAsset::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(TEXT("FootstepData"), GetFName());
}

USoundBase* UFootstepDataAsset::GetSoundForSurface(EPhysicalSurface SurfaceType) const
{
	if (const TObjectPtr<USoundBase>* Found = SurfaceSoundMap.Find(TEnumAsByte<EPhysicalSurface>(SurfaceType)))
	{
		if (*Found)
		{
			return *Found;
		}
	}
	return DefaultSound;
}
