#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "AudioSystemTypes.h"
#include "AudioManagerSubsystem.generated.h"

class AAudioZone;
class AInteriorAudioZone;
class UAudioComponent;
class USoundMix;
class USoundClass;
class UMetaSoundSource;
class USkeletalMeshComponent;
class UAnomalyEmitterComponent;

UCLASS(Blueprintable)
class BLACKSTATIC_API UAudioManagerSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// --- C++ API for Zone Actors ---
	void OnPlayerEnterZone(AAudioZone* Zone);
	void OnPlayerExitZone(AAudioZone* Zone);
	void SetInteriorSoundscape(AInteriorAudioZone* InteriorZone);
	void ClearInteriorSoundscape(AInteriorAudioZone* InteriorZone);

	// --- C++ API for Anomaly Emitters ("Kohina") ---
	void RegisterAnomalyEmitter(UAnomalyEmitterComponent* Emitter);
	void UnregisterAnomalyEmitter(UAnomalyEmitterComponent* Emitter);

	// --- C++ & Blueprint API for Gameplay Systems ---
	UFUNCTION(BlueprintCallable, Category = "Audio Manager")
	void SetGameplayState(EGameplayState NewState);

	UFUNCTION(BlueprintCallable, Category = "Audio Manager")
	void SetTimeOfDay(ETimeOfDay NewTime);

	// Line-traces down from the given socket and plays the footstep sound matching the hit physical surface.
	UFUNCTION(BlueprintCallable, Category = "Audio Manager|Footsteps")
	void PlayFootstepFromSocket(USkeletalMeshComponent* MeshComp, FName FootSocketName, float TraceDistance = 50.0f, float VolumeScale = 1.0f);

protected:
	// --- Blueprint Implementable Events (To be implemented in your BP child class) ---
	UFUNCTION(BlueprintImplementableEvent, Category = "Audio Manager|Implementation", meta = (DisplayName = "On Music State Changed"))
	void BP_OnMusicStateChanged(const FMusicStateData& NewMusicStateData, EGameplayState NewState);

	UFUNCTION(BlueprintImplementableEvent, Category = "Audio Manager|Implementation", meta = (DisplayName = "On Ambience State Changed"))
	void BP_OnAmbienceStateChanged(USoundBase* NewAmbienceSound);

	UFUNCTION(BlueprintImplementableEvent, Category = "Audio Manager|Implementation", meta = (DisplayName = "On Time Of Day Changed"))
	void BP_OnTimeOfDayChanged(ETimeOfDay NewTime);

private:
	// --- Core C++ Logic (The "What") ---
	void UpdateAudioZone();
	void UpdateMusic();
	void UpdateAmbience();
	void ApplyInteriorMix(bool bIsEntering, AInteriorAudioZone* InteriorZone);
	void ScheduleNextRandomSound();
	UFUNCTION()
	void PlayRandomSound();
	void UpdateAnomalyIntensity();

public:
	// --- COMPONENTS ---
	// Public so they can be accessed by the Blueprint implementation.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Audio Manager|Components")
	TObjectPtr<UAudioComponent> MusicComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Audio Manager|Components")
	TObjectPtr<UAudioComponent> AmbienceComponentA;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Audio Manager|Components")
	TObjectPtr<UAudioComponent> AmbienceComponentB;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Audio Manager|Components")
	TObjectPtr<UAudioComponent> AnomalyAudioComponent;

protected:
	// --- CONFIGURABLE ASSETS ---
	// Assign these in the Class Defaults of your BP_AudioManagerSubsystem
	UPROPERTY(EditDefaultsOnly, Category = "Audio Settings|Required")
	TObjectPtr<UMetaSoundSource> MusicSystemMetaSound;

	UPROPERTY(EditDefaultsOnly, Category = "Audio Settings|Required")
	TObjectPtr<USoundMix> MasterSoundMix;

	UPROPERTY(EditDefaultsOnly, Category = "Audio Settings|Required")
	TObjectPtr<USoundClass> OutdoorAmbienceSoundClass;

	// --- Default sound data ---
	UPROPERTY(EditDefaultsOnly, Category = "Audio Settings|Defaults")
	FZoneMusicData DefaultMusicData;
	UPROPERTY(EditDefaultsOnly, Category = "Audio Settings|Defaults")
	FZoneAmbienceData DefaultAmbienceData;

	// Assign per-surface footstep sounds in the Class Defaults of your BP_AudioManagerSubsystem
	UPROPERTY(EditDefaultsOnly, Category = "Audio Settings|Footsteps")
	FFootstepSurfaceData DefaultFootstepMatrix;

	// Persistent procedural MetaSound driven by the closest active anomaly emitter's distance.
	UPROPERTY(EditDefaultsOnly, Category = "Audio Settings|Anomaly")
	TObjectPtr<UMetaSoundSource> KohinaAnomalyMetaSound;

	// Smoothing speed (see FMath::FInterpTo) applied to intensity changes to avoid audio jitter
	// as the player moves in and out of radiation range.
	UPROPERTY(EditDefaultsOnly, Category = "Audio Settings|Anomaly")
	float AnomalyInterpSpeed = 5.0f;

private:
	// --- STATE & DATA ---
	EGameplayState CurrentState = EGameplayState::EGS_Exploration;
	ETimeOfDay CurrentTimeOfDay = ETimeOfDay::ETOD_Day;

	UPROPERTY() TArray<TObjectPtr<AAudioZone>> ActiveZones;
	UPROPERTY() TObjectPtr<AAudioZone> CurrentZone = nullptr;
	UPROPERTY() TObjectPtr<AInteriorAudioZone> CurrentInteriorZone = nullptr;

	FTimerHandle RandomSoundTimerHandle;

	// --- Anomaly ("Kohina") state ---
	static constexpr float AnomalyUpdateInterval = 0.05f; // 20Hz
	TArray<TWeakObjectPtr<UAnomalyEmitterComponent>> ActiveAnomalyEmitters;
	float CurrentAnomalyIntensity = 0.0f;
	FTimerHandle AnomalyUpdateTimerHandle;
};
