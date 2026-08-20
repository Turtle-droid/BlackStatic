#include "AudioManagerSubsystem.h"
#include "AudioDataAssets.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundMix.h"
#include "Sound/SoundClass.h"
#include "Sound/ReverbEffect.h"
#include "Sound/SoundAttenuation.h"
#include "MetasoundSource.h"
#include "Components/SkeletalMeshComponent.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "AnomalyEmitterComponent.h"
#include "GameFramework/Pawn.h"

// Frequency treated as "unfiltered" when clearing the interior low-pass dampening. Matches
// UAudioZoneDataAsset::LowPassCutoff's own default so an interior zone with the default value is
// audibly indistinguishable from having no filter applied at all.
static constexpr float UnfilteredCutoffHz = 20000.0f;

void UAudioManagerSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	MusicComponent = NewObject<UAudioComponent>(this, TEXT("MusicComponent"));
	if (MusicComponent)
	{
		MusicComponent->RegisterComponent();
		if (MusicSystemMetaSound)
		{
			MusicComponent->SetSound(MusicSystemMetaSound);
			MusicComponent->Play();
		}
	}

	AmbienceComponentA = NewObject<UAudioComponent>(this, TEXT("AmbienceComponentA"));
	if (AmbienceComponentA) AmbienceComponentA->RegisterComponent();

	AmbienceComponentB = NewObject<UAudioComponent>(this, TEXT("AmbienceComponentB"));
	if (AmbienceComponentB) AmbienceComponentB->RegisterComponent();

	AnomalyAudioComponent = NewObject<UAudioComponent>(this, TEXT("AnomalyAudioComponent"));
	if (AnomalyAudioComponent)
	{
		AnomalyAudioComponent->RegisterComponent();
		if (KohinaAnomalyMetaSound)
		{
			AnomalyAudioComponent->SetSound(KohinaAnomalyMetaSound);
			AnomalyAudioComponent->Play();
		}
	}

	if (UWorld* World = GetWorld())
	{
		// Deferred so any UAudioZoneComponent that overlaps the player at level start has a chance
		// to PushAudioZone before we resolve the initial ambience/music/reverb state.
		FTimerHandle InitialZoneCheckTimer;
		World->GetTimerManager().SetTimer(InitialZoneCheckTimer, this, &UAudioManagerSubsystem::RefreshActiveZone, 0.2f, false);
		World->GetTimerManager().SetTimer(AnomalyUpdateTimerHandle, this, &UAudioManagerSubsystem::UpdateAnomalyIntensity, AnomalyUpdateInterval, true);
	}
}

void UAudioManagerSubsystem::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearAllTimersForObject(this);
	}
	Super::Deinitialize();
}

void UAudioManagerSubsystem::SetGameplayState(EGameplayState NewState)
{
	if (CurrentState != NewState)
	{
		CurrentState = NewState;
		UpdateMusic();
	}
}

void UAudioManagerSubsystem::SetTimeOfDay(ETimeOfDay NewTime)
{
	if (CurrentTimeOfDay != NewTime)
	{
		CurrentTimeOfDay = NewTime;
		BP_OnTimeOfDayChanged(NewTime); // Call Blueprint event for timeline
		UpdateAmbience();
	}
}

void UAudioManagerSubsystem::PlayFootstepFromSocket(USkeletalMeshComponent* MeshComp, FName FootSocketName, float TraceDistance, float VolumeScale)
{
	if (!MeshComp || !DefaultFootstepData || !MeshComp->DoesSocketExist(FootSocketName))
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const FVector TraceStart = MeshComp->GetSocketLocation(FootSocketName);
	const FVector TraceEnd = TraceStart - FVector(0.0f, 0.0f, TraceDistance);

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(Footstep), false);
	QueryParams.bReturnPhysicalMaterial = true;
	QueryParams.AddIgnoredActor(MeshComp->GetOwner());

	FHitResult HitResult;
	if (!World->LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, ECC_Visibility, QueryParams))
	{
		return;
	}

	const EPhysicalSurface SurfaceType = HitResult.PhysMaterial.IsValid() ? HitResult.PhysMaterial->SurfaceType.GetValue() : SurfaceType_Default;
	USoundBase* FootstepSound = DefaultFootstepData->GetSoundForSurface(SurfaceType);
	if (!FootstepSound)
	{
		return;
	}

	const float PitchMultiplier = FMath::FRandRange(0.95f, 1.05f);
	UGameplayStatics::SpawnSoundAtLocation(World, FootstepSound, HitResult.ImpactPoint, FRotator::ZeroRotator, VolumeScale, PitchMultiplier);
}

void UAudioManagerSubsystem::RegisterAnomalyEmitter(UAnomalyEmitterComponent* Emitter)
{
	if (Emitter)
	{
		ActiveAnomalyEmitters.AddUnique(Emitter);
	}
}

void UAudioManagerSubsystem::UnregisterAnomalyEmitter(UAnomalyEmitterComponent* Emitter)
{
	if (Emitter)
	{
		ActiveAnomalyEmitters.RemoveSingleSwap(Emitter);
	}
}

void UAudioManagerSubsystem::UpdateAnomalyIntensity()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(World, 0);

	float TargetIntensity = 0.0f;
	const UAnomalyEmitterComponent* ClosestEmitter = nullptr;
	float ClosestDistance = 0.0f;

	if (PlayerPawn)
	{
		const FVector PlayerLocation = PlayerPawn->GetActorLocation();
		float ClosestDistanceSq = TNumericLimits<float>::Max();

		for (int32 Index = ActiveAnomalyEmitters.Num() - 1; Index >= 0; --Index)
		{
			UAnomalyEmitterComponent* Emitter = ActiveAnomalyEmitters[Index].Get();
			if (!IsValid(Emitter))
			{
				ActiveAnomalyEmitters.RemoveAtSwap(Index);
				continue;
			}

			const AActor* EmitterOwner = Emitter->GetOwner();
			if (!Emitter->bAnomalyActive || !EmitterOwner)
			{
				continue;
			}

			const float DistanceSq = FVector::DistSquared(PlayerLocation, EmitterOwner->GetActorLocation());
			if (DistanceSq < ClosestDistanceSq)
			{
				ClosestDistanceSq = DistanceSq;
				ClosestEmitter = Emitter;
			}
		}

		if (ClosestEmitter)
		{
			ClosestDistance = FMath::Sqrt(ClosestDistanceSq);
		}
	}

	if (ClosestEmitter)
	{
		const float MappedIntensity = FMath::GetMappedRangeValueClamped(
			FVector2D(ClosestEmitter->CoreRadiationRadius, ClosestEmitter->MaxRadiationRadius),
			FVector2D(1.0f, 0.0f),
			ClosestDistance);
		TargetIntensity = FMath::Clamp(MappedIntensity * ClosestEmitter->EmissionStrength, 0.0f, 1.0f);
	}

	CurrentAnomalyIntensity = FMath::FInterpTo(CurrentAnomalyIntensity, TargetIntensity, AnomalyUpdateInterval, AnomalyInterpSpeed);

	if (AnomalyAudioComponent)
	{
		AnomalyAudioComponent->SetFloatParameter(FName("AnomalyIntensity"), CurrentAnomalyIntensity);
		AnomalyAudioComponent->SetFloatParameter(FName("GeigerRate"), FMath::Pow(CurrentAnomalyIntensity, 2.0f));
	}
}

void UAudioManagerSubsystem::PushAudioZone(const UAudioZoneDataAsset* NewZone)
{
	if (!NewZone)
	{
		return;
	}

	// Data assets are read-only at runtime; ActiveZoneStack only ever needs to compare pointers and
	// read from them, so widening to a mutable TObjectPtr here never mutates the asset itself.
	ActiveZoneStack.AddUnique(const_cast<UAudioZoneDataAsset*>(NewZone));
	RefreshActiveZone();
}

void UAudioManagerSubsystem::PopAudioZone(const UAudioZoneDataAsset* OldZone)
{
	if (!OldZone)
	{
		return;
	}

	if (ActiveZoneStack.RemoveSingleSwap(const_cast<UAudioZoneDataAsset*>(OldZone)) > 0)
	{
		RefreshActiveZone();
	}
}

void UAudioManagerSubsystem::RefreshActiveZone()
{
	ActiveZoneStack.Sort([](const TObjectPtr<UAudioZoneDataAsset>& A, const TObjectPtr<UAudioZoneDataAsset>& B)
	{
		return A->Priority > B->Priority;
	});

	UAudioZoneDataAsset* NewCurrent = ActiveZoneStack.Num() > 0 ? ActiveZoneStack[0] : DefaultZoneData;
	if (NewCurrent == CurrentZoneData)
	{
		return;
	}

	CurrentZoneData = NewCurrent;
	UpdateMusic();
	UpdateAmbience();
	UpdateInteriorMix();
}

const FZoneMusicData& UAudioManagerSubsystem::GetActiveMusicData() const
{
	static const FZoneMusicData EmptyMusicData;
	if (CurrentZoneData)
	{
		return CurrentZoneData->MusicData;
	}
	return DefaultZoneData ? DefaultZoneData->MusicData : EmptyMusicData;
}

float UAudioManagerSubsystem::GetCurrentFadeTime() const
{
	return CurrentZoneData ? CurrentZoneData->FadeTime : 2.0f;
}

void UAudioManagerSubsystem::UpdateMusic()
{
	const FZoneMusicData& MusicDataToUse = GetActiveMusicData();
	const FMusicStateData* NewMusicStateData = nullptr;

	switch (CurrentState)
	{
	case EGameplayState::EGS_Exploration: NewMusicStateData = &MusicDataToUse.Exploration; break;
	case EGameplayState::EGS_Tension:     NewMusicStateData = &MusicDataToUse.Tension; break;
	case EGameplayState::EGS_Pursuit:     NewMusicStateData = &MusicDataToUse.Pursuit; break;
	}

	if (NewMusicStateData)
	{
		BP_OnMusicStateChanged(*NewMusicStateData, CurrentState);
	}
}

void UAudioManagerSubsystem::UpdateAmbience()
{
	USoundBase* NewAmbience = nullptr;
	if (CurrentZoneData)
	{
		NewAmbience = CurrentZoneData->GetAmbienceForTimeOfDay(CurrentTimeOfDay);
	}
	else if (DefaultZoneData)
	{
		NewAmbience = DefaultZoneData->GetAmbienceForTimeOfDay(CurrentTimeOfDay);
	}

	const float FadeTime = GetCurrentFadeTime();
	UAudioComponent* OutgoingComponent = bAmbienceAIsActive ? AmbienceComponentA : AmbienceComponentB;
	UAudioComponent* IncomingComponent = bAmbienceAIsActive ? AmbienceComponentB : AmbienceComponentA;

	if (OutgoingComponent && OutgoingComponent->IsPlaying())
	{
		OutgoingComponent->FadeOut(FadeTime, 0.0f);
	}

	if (NewAmbience && IncomingComponent)
	{
		IncomingComponent->SetSound(NewAmbience);
		IncomingComponent->FadeIn(FadeTime, 1.0f);
		bAmbienceAIsActive = !bAmbienceAIsActive;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RandomSoundTimerHandle);
	}
	ScheduleNextRandomSound();
}

void UAudioManagerSubsystem::UpdateInteriorMix()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// Always clear whatever reverb tag was previously active before (maybe) activating a new one -
	// covers zone->zone, zone->exterior, and exterior->zone transitions uniformly.
	if (ActiveReverbTag != NAME_None)
	{
		UGameplayStatics::DeactivateReverbEffect(World, ActiveReverbTag);
		ActiveReverbTag = NAME_None;
	}

	const bool bEnteringInterior = CurrentZoneData && CurrentZoneData->bIsInterior;

	if (bEnteringInterior && CurrentZoneData->ReverbEffect)
	{
		ActiveReverbTag = CurrentZoneData->GetFName();
		UGameplayStatics::ActivateReverbEffect(
			World,
			CurrentZoneData->ReverbEffect,
			ActiveReverbTag,
			static_cast<float>(CurrentZoneData->Priority),
			CurrentZoneData->ReverbVolume,
			CurrentZoneData->FadeTime);
	}

	if (MasterSoundMix && OutdoorAmbienceSoundClass)
	{
		const float TargetVolume = bEnteringInterior ? CurrentZoneData->ExteriorAmbienceDampening : 1.0f;
		const float TargetLowPass = bEnteringInterior ? CurrentZoneData->LowPassCutoff : UnfilteredCutoffHz;
		const float FadeTime = GetCurrentFadeTime();

		UGameplayStatics::SetSoundMixClassOverride(World, MasterSoundMix, OutdoorAmbienceSoundClass, TargetVolume, 1.0f, FadeTime, true);
		ApplyOutdoorLowPass(TargetLowPass);
		UGameplayStatics::PushSoundMixModifier(World, MasterSoundMix);
	}
}

void UAudioManagerSubsystem::ApplyOutdoorLowPass(float TargetFrequency)
{
	if (!MasterSoundMix || !OutdoorAmbienceSoundClass)
	{
		return;
	}

	FSoundClassAdjuster* Adjuster = MasterSoundMix->SoundClassEffects.FindByPredicate(
		[this](const FSoundClassAdjuster& Entry) { return Entry.SoundClassObject == OutdoorAmbienceSoundClass; });

	if (!Adjuster)
	{
		Adjuster = &MasterSoundMix->SoundClassEffects.AddDefaulted_GetRef();
		Adjuster->SoundClassObject = OutdoorAmbienceSoundClass;
		Adjuster->bApplyToChildren = true;
	}

	Adjuster->LowPassFilterFrequency = TargetFrequency;
}

void UAudioManagerSubsystem::ScheduleNextRandomSound()
{
	UWorld* World = GetWorld();
	if (!World || !CurrentZoneData || CurrentZoneData->RandomSounds.Num() == 0)
	{
		return;
	}

	const float Delay = FMath::RandRange(CurrentZoneData->MinRandomDelay, CurrentZoneData->MaxRandomDelay);
	World->GetTimerManager().SetTimer(RandomSoundTimerHandle, this, &UAudioManagerSubsystem::PlayRandomSound, Delay, false);
}

void UAudioManagerSubsystem::PlayRandomSound()
{
	UWorld* World = GetWorld();
	if (!World || !CurrentZoneData || CurrentZoneData->RandomSounds.Num() == 0)
	{
		ScheduleNextRandomSound();
		return;
	}

	const APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(World, 0);
	if (!PlayerPawn)
	{
		ScheduleNextRandomSound();
		return;
	}

	const int32 RandomIndex = FMath::RandRange(0, CurrentZoneData->RandomSounds.Num() - 1);
	USoundBase* SoundToPlay = CurrentZoneData->RandomSounds[RandomIndex];
	if (SoundToPlay)
	{
		// Zones are now data assets with no world bounds of their own, so random stings are
		// scattered around the player instead of within a placed volume's extent.
		constexpr float RandomSoundSpreadRadius = 1500.0f;
		const FVector SpawnLocation = PlayerPawn->GetActorLocation() + (FMath::VRand() * FMath::FRandRange(0.0f, RandomSoundSpreadRadius));

		UGameplayStatics::SpawnSoundAtLocation(
			World,
			SoundToPlay,
			SpawnLocation,
			FRotator::ZeroRotator,
			1.0f, 1.0f, 0.0f,
			CurrentZoneData->RandomSoundAttenuation,
			nullptr,
			true);
	}

	ScheduleNextRandomSound();
}
