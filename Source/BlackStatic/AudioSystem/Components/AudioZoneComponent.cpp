#include "AudioZoneComponent.h"
#include "AudioDataAssets.h"
#include "AudioManagerSubsystem.h"
#include "Components/PrimitiveComponent.h"
#include "GameFramework/Volume.h"
#include "GameFramework/Pawn.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

UAudioZoneComponent::UAudioZoneComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UAudioZoneComponent::BeginPlay()
{
	Super::BeginPlay();

	if (!bAutoBindToOwnerOverlap)
	{
		return;
	}

	UPrimitiveComponent* Primitive = ResolveOverlapPrimitive();
	if (!Primitive)
	{
		UE_LOG(LogTemp, Warning, TEXT("UAudioZoneComponent on '%s' has bAutoBindToOwnerOverlap set but could not find a primitive component to bind overlap events to."), *GetNameSafe(GetOwner()));
		return;
	}

	Primitive->OnComponentBeginOverlap.AddDynamic(this, &UAudioZoneComponent::OnOverlapBegin);
	Primitive->OnComponentEndOverlap.AddDynamic(this, &UAudioZoneComponent::OnOverlapEnd);
	BoundPrimitive = Primitive;
}

void UAudioZoneComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UPrimitiveComponent* Primitive = BoundPrimitive.Get())
	{
		Primitive->OnComponentBeginOverlap.RemoveDynamic(this, &UAudioZoneComponent::OnOverlapBegin);
		Primitive->OnComponentEndOverlap.RemoveDynamic(this, &UAudioZoneComponent::OnOverlapEnd);
	}
	BoundPrimitive = nullptr;

	if (bZoneActive)
	{
		ExitZone(nullptr);
	}

	Super::EndPlay(EndPlayReason);
}

UPrimitiveComponent* UAudioZoneComponent::ResolveOverlapPrimitive() const
{
	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return nullptr;
	}

	// AVolume actors keep their collision shape on a dedicated brush component rather than
	// exposing it as the actor's root component.
	if (AVolume* OwnerVolume = Cast<AVolume>(Owner))
	{
		return OwnerVolume->GetBrushComponent();
	}

	return Cast<UPrimitiveComponent>(Owner->GetRootComponent());
}

bool UAudioZoneComponent::IsRelevantInstigator(const AActor* OtherActor)
{
	const APawn* Pawn = Cast<APawn>(OtherActor);
	return Pawn && Pawn->IsLocallyControlled();
}

void UAudioZoneComponent::OnOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (IsRelevantInstigator(OtherActor))
	{
		EnterZone(OtherActor);
	}
}

void UAudioZoneComponent::OnOverlapEnd(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (IsRelevantInstigator(OtherActor))
	{
		ExitZone(OtherActor);
	}
}

void UAudioZoneComponent::EnterZone(AActor* InstigatorActor)
{
	if (bZoneActive || !ZoneData)
	{
		return;
	}

	const UWorld* World = GetWorld();
	UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	UAudioManagerSubsystem* AudioManager = GameInstance ? GameInstance->GetSubsystem<UAudioManagerSubsystem>() : nullptr;
	if (!AudioManager)
	{
		return;
	}

	AudioManager->PushAudioZone(ZoneData);
	bZoneActive = true;
}

void UAudioZoneComponent::ExitZone(AActor* InstigatorActor)
{
	if (!bZoneActive || !ZoneData)
	{
		return;
	}

	// Always clear the local flag even if the world/subsystem is already gone (e.g. teardown),
	// so a stale component never reports itself as still active.
	bZoneActive = false;

	const UWorld* World = GetWorld();
	UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	UAudioManagerSubsystem* AudioManager = GameInstance ? GameInstance->GetSubsystem<UAudioManagerSubsystem>() : nullptr;
	if (AudioManager)
	{
		AudioManager->PopAudioZone(ZoneData);
	}
}
