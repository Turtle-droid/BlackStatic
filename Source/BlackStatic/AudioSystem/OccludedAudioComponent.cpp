#include "OccludedAudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "DrawDebugHelpers.h"

UOccludedAudioComponent::UOccludedAudioComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UOccludedAudioComponent::Activate(bool bReset)
{
	Super::Activate(bReset);
	RefreshActivationState();
}

void UOccludedAudioComponent::Deactivate()
{
	Super::Deactivate();
	RefreshActivationState();
}

void UOccludedAudioComponent::Play(float StartTime)
{
	Super::Play(StartTime);
	RefreshActivationState();
}

void UOccludedAudioComponent::Stop()
{
	Super::Stop();
	RefreshActivationState();
}

void UOccludedAudioComponent::RefreshActivationState()
{
	UWorld* World = GetWorld();

	if (IsActive())
	{
		SetComponentTickEnabled(true);

		if (World && !World->GetTimerManager().IsTimerActive(OcclusionTimerHandle))
		{
			World->GetTimerManager().SetTimer(OcclusionTimerHandle, this, &UOccludedAudioComponent::CheckOcclusion, OcclusionTraceInterval, true);
			CheckOcclusion(); // don't wait a full interval for the first correct occlusion state
		}
	}
	else
	{
		SetComponentTickEnabled(false);

		if (World)
		{
			World->GetTimerManager().ClearTimer(OcclusionTimerHandle);
		}
	}
}

void UOccludedAudioComponent::CheckOcclusion()
{
	if (!IsActive())
	{
		return;
	}

	UWorld* World = GetWorld();
	AActor* Owner = GetOwner();
	if (!World || !Owner)
	{
		return;
	}

	const APlayerCameraManager* CameraManager = UGameplayStatics::GetPlayerCameraManager(World, 0);
	if (!CameraManager)
	{
		return;
	}

	const FVector TraceStart = GetComponentLocation();
	const FVector TraceEnd = CameraManager->GetCameraLocation();

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(OccludedAudio), /*bTraceComplex*/ true);
	QueryParams.AddIgnoredActor(Owner);
	if (const APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(World, 0))
	{
		QueryParams.AddIgnoredActor(PlayerPawn);
	}

	FHitResult HitResult;
	const bool bBlocked = World->LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, OcclusionTraceChannel, QueryParams);

	TargetOcclusionFactor = bBlocked ? 1.0f : 0.0f;

	if (bDebugDraw)
	{
		DrawDebugLine(World, TraceStart, TraceEnd, bBlocked ? FColor::Red : FColor::Green, false, OcclusionTraceInterval, 0, 1.5f);
	}
}

void UOccludedAudioComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	CurrentOcclusionFactor = FMath::FInterpTo(CurrentOcclusionFactor, TargetOcclusionFactor, DeltaTime, InterpolationSpeed);

	const float CurrentLPF = FMath::Lerp(UnoccludedLPFFrequency, OccludedLPFFrequency, CurrentOcclusionFactor);
	const float CurrentVolume = FMath::Lerp(1.0f, OccludedVolumeMultiplier, CurrentOcclusionFactor);

	// Skip pushing parameters to the audio render thread once they've settled - avoids redundant
	// command queuing every tick while fully occluded/unoccluded and stationary.
	if (!FMath::IsNearlyEqual(CurrentLPF, LastAppliedLPF, 1.0f) || !FMath::IsNearlyEqual(CurrentVolume, LastAppliedVolume, KINDA_SMALL_NUMBER))
	{
		SetLowPassFilterEnabled(true);
		SetLowPassFilterFrequency(CurrentLPF);
		SetVolumeMultiplier(CurrentVolume);

		LastAppliedLPF = CurrentLPF;
		LastAppliedVolume = CurrentVolume;
	}
}
