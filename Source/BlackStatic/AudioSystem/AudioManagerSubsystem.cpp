#include "AudioManagerSubsystem.h"
#include "AudioZone.h"
#include "InteriorAudioZone.h"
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
		FTimerHandle InitialZoneCheckTimer;
		World->GetTimerManager().SetTimer(InitialZoneCheckTimer, this, &UAudioManagerSubsystem::UpdateAudioZone, 0.2f, false);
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
	if (!MeshComp || !MeshComp->DoesSocketExist(FootSocketName))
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

	const TEnumAsByte<EPhysicalSurface> SurfaceType = HitResult.PhysMaterial.IsValid() ? HitResult.PhysMaterial->SurfaceType : TEnumAsByte<EPhysicalSurface>(SurfaceType_Default);
	USoundBase* FootstepSound = DefaultFootstepMatrix.GetSoundForSurface(SurfaceType);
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

void UAudioManagerSubsystem::OnPlayerEnterZone(AAudioZone* Zone)
{
	if (Zone && !ActiveZones.Contains(Zone))
	{
		ActiveZones.Add(Zone);
		UpdateAudioZone();
	}
}

void UAudioManagerSubsystem::OnPlayerExitZone(AAudioZone* Zone)
{
	const bool bWasCurrentZone = (CurrentZone == Zone);
	if (ActiveZones.Remove(Zone) > 0 && bWasCurrentZone)
	{
		UpdateAudioZone();
	}
}

void UAudioManagerSubsystem::UpdateAudioZone()
{
	AAudioZone* HighestPriorityZone = nullptr;
	int32 MaxPriority = -1;
	for (AAudioZone* Zone : ActiveZones)
	{
		if (Zone && Zone->Priority > MaxPriority)
		{
			MaxPriority = Zone->Priority;
			HighestPriorityZone = Zone;
		}
	}

	if (CurrentZone != HighestPriorityZone)
	{
		CurrentZone = HighestPriorityZone;
		UpdateMusic();
		UpdateAmbience();
	}
}

void UAudioManagerSubsystem::SetInteriorSoundscape(AInteriorAudioZone* InteriorZone)
{
	if (InteriorZone && CurrentInteriorZone != InteriorZone)
	{
		CurrentInteriorZone = InteriorZone;
		ApplyInteriorMix(true, InteriorZone);
		UpdateAmbience();
	}
}

void UAudioManagerSubsystem::ClearInteriorSoundscape(AInteriorAudioZone* InteriorZone)
{
	if (InteriorZone && CurrentInteriorZone == InteriorZone)
	{
		CurrentInteriorZone = nullptr;
		ApplyInteriorMix(false, InteriorZone);
		UpdateAmbience();
	}
}

void UAudioManagerSubsystem::ApplyInteriorMix(bool bIsEntering, AInteriorAudioZone* InteriorZone)
{
	if (!MasterSoundMix || !OutdoorAmbienceSoundClass || !InteriorZone) return;

	const float TargetVolume = bIsEntering ? InteriorZone->OutdoorAmbienceVolumeMultiplier : 1.0f;
	const float FadeDuration = 2.0f;

	UGameplayStatics::SetSoundMixClassOverride(GetWorld(), MasterSoundMix, OutdoorAmbienceSoundClass, TargetVolume, 1.0f, FadeDuration, true);
	UGameplayStatics::PushSoundMixModifier(GetWorld(), MasterSoundMix);

	if (InteriorZone->ReverbSetting)
	{
		if (bIsEntering)
		{
			UGameplayStatics::ActivateReverbEffect(GetWorld(), InteriorZone->ReverbSetting, InteriorZone->GetFName(), InteriorZone->ReverbPriority, 1.0f, FadeDuration);
		}
		else
		{
			UGameplayStatics::DeactivateReverbEffect(GetWorld(), InteriorZone->GetFName());
		}
	}
}

void UAudioManagerSubsystem::UpdateMusic()
{
	const FZoneMusicData& MusicDataToUse = CurrentZone ? CurrentZone->MusicData : DefaultMusicData;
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
	USoundBase* NewSound = nullptr;
	if (CurrentInteriorZone && CurrentInteriorZone->InteriorAmbience)
	{
		NewSound = CurrentInteriorZone->InteriorAmbience;
	}
	else
	{
		const FZoneAmbienceData& AmbienceDataToUse = CurrentZone ? CurrentZone->AmbienceData : DefaultAmbienceData;
		NewSound = (CurrentTimeOfDay == ETimeOfDay::ETOD_Day) ? AmbienceDataToUse.DayAmbience : AmbienceDataToUse.NightAmbience;
	}

	BP_OnAmbienceStateChanged(NewSound);

	GetWorld()->GetTimerManager().ClearTimer(RandomSoundTimerHandle);
	ScheduleNextRandomSound();
}

void UAudioManagerSubsystem::ScheduleNextRandomSound()
{
	if (!CurrentZone) return;

	const FZoneAmbienceData& AmbienceData = CurrentZone->AmbienceData;
	if (!GetWorld() || AmbienceData.RandomSounds.Num() == 0) return;

	float Delay = FMath::RandRange(AmbienceData.MinRandomSoundDelay, AmbienceData.MaxRandomSoundDelay);
	GetWorld()->GetTimerManager().SetTimer(RandomSoundTimerHandle, this, &UAudioManagerSubsystem::PlayRandomSound, Delay, false);
}

void UAudioManagerSubsystem::PlayRandomSound()
{
	if (!CurrentZone)
	{
		ScheduleNextRandomSound();
		return;
	}

	const FZoneAmbienceData& AmbienceData = CurrentZone->AmbienceData;
	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);

	if (AmbienceData.RandomSounds.Num() == 0 || !PlayerPawn)
	{
		ScheduleNextRandomSound();
		return;
	}

	const int32 RandomIndex = FMath::RandRange(0, AmbienceData.RandomSounds.Num() - 1);
	USoundBase* SoundToPlay = AmbienceData.RandomSounds[RandomIndex];
	if (!SoundToPlay)
	{
		ScheduleNextRandomSound();
		return;
	}

	FVector Origin, BoxExtent;
	CurrentZone->GetActorBounds(false, Origin, BoxExtent);
	FVector SpawnLocation = FMath::RandPointInBox(FBox(Origin - BoxExtent, Origin + BoxExtent));

	UGameplayStatics::SpawnSoundAtLocation(
		GetWorld(),
		SoundToPlay,
		SpawnLocation,
		FRotator::ZeroRotator,
		1.0f, 1.0f, 0.0f,
		AmbienceData.RandomSoundAttenuation,
		nullptr,
		true);

	ScheduleNextRandomSound();
}