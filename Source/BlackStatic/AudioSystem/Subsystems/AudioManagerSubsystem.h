#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "AudioSystemTypes.h"
#include "AudioManagerSubsystem.generated.h"

class UAudioZoneDataAsset;
class UFootstepDataAsset;
class UAudioComponent;
class USoundMix;
class USoundClass;
class UMetaSoundSource;
class USkeletalMeshComponent;
class UAnomalyEmitterComponent;

// Central runtime audio director. Owns the priority stack of active UAudioZoneDataAsset instances
// (pushed/popped by UAudioZoneComponent), crossfades ambience/music/reverb whenever the top of
// that stack changes, and retains the footstep line-trace dispatcher and Kohina anomaly tracking
// loop from the previous actor-based system.
UCLASS(Blueprintable)
class BLACKSTATIC_API UAudioManagerSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// --- C++ API for UAudioZoneComponent ---

	// Pushes NewZone onto the priority stack. If it becomes (or stays) the highest-priority entry,
	// the manager crossfades to it. No-op if NewZone is null.
	void PushAudioZone(const UAudioZoneDataAsset* NewZone);

	// Removes OldZone from the priority stack. If it was the current zone, the manager crossfades
	// to whatever is now highest priority (or DefaultZoneData if the stack is empty). No-op if
	// OldZone is null or not currently on the stack.
	void PopAudioZone(const UAudioZoneDataAsset* OldZone);

	UFUNCTION(BlueprintPure, Category = "Audio Manager|Zones")
	const UAudioZoneDataAsset* GetCurrentZoneData() const { return CurrentZoneData; }

	// --- C++ API for Anomaly Emitters ("Kohina") ---
	void RegisterAnomalyEmitter(UAnomalyEmitterComponent* Emitter);
	void UnregisterAnomalyEmitter(UAnomalyEmitterComponent* Emitter);

	// --- C++ & Blueprint API for Gameplay Systems ---
	UFUNCTION(BlueprintCallable, Category = "Audio Manager")
	void SetGameplayState(EGameplayState NewState);

	UFUNCTION(BlueprintCallable, Category = "Audio Manager")
	void SetTimeOfDay(ETimeOfDay NewTime);

	// Line-traces down from the given socket and plays the footstep sound matching the hit physical
	// surface, resolved via DefaultFootstepData.
	UFUNCTION(BlueprintCallable, Category = "Audio Manager|Footsteps")
	void PlayFootstepFromSocket(USkeletalMeshComponent* MeshComp, FName FootSocketName, float TraceDistance = 50.0f, float VolumeScale = 1.0f);

protected:
	// --- Blueprint Implementable Events (To be implemented in your BP child class) ---
	UFUNCTION(BlueprintImplementableEvent, Category = "Audio Manager|Implementation", meta = (DisplayName = "On Music State Changed"))
	void BP_OnMusicStateChanged(const FMusicStateData& NewMusicStateData, EGameplayState NewState);

	UFUNCTION(BlueprintImplementableEvent, Category = "Audio Manager|Implementation", meta = (DisplayName = "On Time Of Day Changed"))
	void BP_OnTimeOfDayChanged(ETimeOfDay NewTime);

private:
	// --- Core C++ Logic (The "What") ---

	// Re-sorts ActiveZoneStack by Priority (descending) and, if the top entry changed, crossfades
	// music/ambience/reverb to it.
	void RefreshActiveZone();
	void UpdateMusic();
	void UpdateAmbience();
	void UpdateInteriorMix();

	// Finds or creates the OutdoorAmbienceSoundClass entry in MasterSoundMix's SoundClassEffects and
	// sets its LowPassFilterFrequency. UGameplayStatics has no Blueprint-exposed way to override a
	// SoundMix class adjuster's low-pass frequency at runtime, only volume/pitch, so the interior
	// low-pass dampening is applied by editing the mix's baked adjuster directly (idempotent: it
	// updates the existing entry in place rather than appending duplicates).
	void ApplyOutdoorLowPass(float TargetFrequency);

	const FZoneMusicData& GetActiveMusicData() const;
	float GetCurrentFadeTime() const;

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

	// Fallback environment profile used whenever no UAudioZoneComponent is currently active.
	UPROPERTY(EditDefaultsOnly, Category = "Audio Settings|Defaults")
	TObjectPtr<UAudioZoneDataAsset> DefaultZoneData;

	// Assign in the Class Defaults of your BP_AudioManagerSubsystem.
	UPROPERTY(EditDefaultsOnly, Category = "Audio Settings|Footsteps")
	TObjectPtr<UFootstepDataAsset> DefaultFootstepData;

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

	UPROPERTY() TArray<TObjectPtr<UAudioZoneDataAsset>> ActiveZoneStack;
	UPROPERTY() TObjectPtr<UAudioZoneDataAsset> CurrentZoneData = nullptr;

	// Which of the two ambience components currently holds the audible bed; the other is the
	// crossfade target for the next UpdateAmbience() call.
	bool bAmbienceAIsActive = true;

	// Tag the currently active reverb effect was activated under, so it can be deactivated by name
	// when the zone changes. NAME_None when no reverb is active.
	FName ActiveReverbTag = NAME_None;

	FTimerHandle RandomSoundTimerHandle;

	// --- Anomaly ("Kohina") state ---
	static constexpr float AnomalyUpdateInterval = 0.05f; // 20Hz
	TArray<TWeakObjectPtr<UAnomalyEmitterComponent>> ActiveAnomalyEmitters;
	float CurrentAnomalyIntensity = 0.0f;
	FTimerHandle AnomalyUpdateTimerHandle;
};
