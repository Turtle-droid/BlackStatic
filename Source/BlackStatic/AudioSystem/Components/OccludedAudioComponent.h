#pragma once

#include "CoreMinimal.h"
#include "Components/AudioComponent.h"
#include "OccludedAudioComponent.generated.h"

// Drop-in UAudioComponent replacement that muffles and attenuates itself when line-of-sight to
// the listener is blocked by bunker geometry (granite/concrete). Throttles occlusion line traces
// to OcclusionCheckInterval instead of tracing every frame, and only ticks/traces while playing.
UCLASS(ClassGroup = (Audio), meta = (BlueprintSpawnableComponent))
class BLACKSTATIC_API UOccludedAudioComponent : public UAudioComponent
{
	GENERATED_BODY()

public:
	UOccludedAudioComponent();

	// Channel traced from the emitter to the listener to detect occluding geometry.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Occlusion")
	TEnumAsByte<ECollisionChannel> OcclusionTraceChannel = ECC_Visibility;

	// Throttle interval for occlusion line traces, in seconds (0.1 = 10Hz).
	// Named distinctly from UAudioComponent's own OcclusionCheckInterval (its built-in, unrelated
	// attenuation-driven occlusion system) to avoid UHT member shadowing and semantic confusion.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Occlusion", meta = (ClampMin = "0.01"))
	float OcclusionTraceInterval = 0.1f;

	// Volume multiplier applied when fully occluded.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Occlusion", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float OccludedVolumeMultiplier = 0.35f;

	// Low-pass cutoff (Hz) applied when fully occluded.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Occlusion", meta = (ClampMin = "20.0"))
	float OccludedLPFFrequency = 750.0f;

	// Low-pass cutoff (Hz) applied with clear line-of-sight.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Occlusion", meta = (ClampMin = "20.0"))
	float UnoccludedLPFFrequency = 20000.0f;

	// FInterpTo speed used to smooth volume/filter changes as occlusion state changes.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Occlusion")
	float InterpolationSpeed = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Occlusion|Debug")
	bool bDebugDraw = false;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void Activate(bool bReset = false) override;
	virtual void Deactivate() override;
	virtual void Play(float StartTime = 0.0f) override;
	virtual void Stop() override;

private:
	// Casts the occlusion trace and updates TargetOcclusionFactor. Bound to OcclusionTimerHandle.
	void CheckOcclusion();

	// Starts/stops ticking and the occlusion timer to match the component's current IsActive() state.
	// Called from every activation entry point (Activate/Deactivate/Play/Stop) since UAudioComponent's
	// Play()/Stop() don't route through Activate()/Deactivate() internally.
	void RefreshActivationState();

	float TargetOcclusionFactor = 0.0f;
	float CurrentOcclusionFactor = 0.0f;

	// Last values actually pushed to the audio render thread, to skip redundant Set* calls once settled.
	float LastAppliedLPF = -1.0f;
	float LastAppliedVolume = -1.0f;

	FTimerHandle OcclusionTimerHandle;
};
