#include "AnomalyEmitterComponent.h"
#include "AudioManagerSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

UAnomalyEmitterComponent::UAnomalyEmitterComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UAnomalyEmitterComponent::BeginPlay()
{
	Super::BeginPlay();

	if (UWorld* World = GetWorld())
	{
		if (UGameInstance* GameInstance = World->GetGameInstance())
		{
			if (UAudioManagerSubsystem* AudioManager = GameInstance->GetSubsystem<UAudioManagerSubsystem>())
			{
				AudioManager->RegisterAnomalyEmitter(this);
			}
		}
	}
}

void UAnomalyEmitterComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		if (UGameInstance* GameInstance = World->GetGameInstance())
		{
			if (UAudioManagerSubsystem* AudioManager = GameInstance->GetSubsystem<UAudioManagerSubsystem>())
			{
				AudioManager->UnregisterAnomalyEmitter(this);
			}
		}
	}

	Super::EndPlay(EndPlayReason);
}

void UAnomalyEmitterComponent::SetAnomalyActive(bool bNewActive)
{
	bAnomalyActive = bNewActive;
}

void UAnomalyEmitterComponent::SetEmissionStrength(float NewStrength)
{
	EmissionStrength = NewStrength;
}
