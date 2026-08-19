#include "InteriorAudioZone.h"
#include "Components/SphereComponent.h"
#include "Components/BillboardComponent.h"
#include "AudioManagerSubsystem.h"
#include "Kismet/GameplayStatics.h"

AInteriorAudioZone::AInteriorAudioZone()
{
	PrimaryActorTick.bCanEverTick = false;

	InsideVolume = CreateDefaultSubobject<USphereComponent>(TEXT("InsideVolume"));
	RootComponent = InsideVolume;
	InsideVolume->SetCollisionProfileName(TEXT("Trigger"));
	InsideVolume->SetSphereRadius(500.f);

	EditorIcon = CreateDefaultSubobject<UBillboardComponent>(TEXT("EditorIcon"));
	if (EditorIcon)
	{
		EditorIcon->SetupAttachment(RootComponent);
		EditorIcon->bIsEditorOnly = true;
	}

	if (!IsTemplate())
	{
		InsideVolume->OnComponentBeginOverlap.AddDynamic(this, &AInteriorAudioZone::OnInsideVolumeOverlapBegin);
		InsideVolume->OnComponentEndOverlap.AddDynamic(this, &AInteriorAudioZone::OnInsideVolumeOverlapEnd);
	}
}

void AInteriorAudioZone::OnInsideVolumeOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (OtherActor && OtherActor == UGameplayStatics::GetPlayerPawn(GetWorld(), 0))
	{
		if (UAudioManagerSubsystem* AudioManager = GetGameInstance()->GetSubsystem<UAudioManagerSubsystem>())
		{
			AudioManager->SetInteriorSoundscape(this);
		}
	}
}

void AInteriorAudioZone::OnInsideVolumeOverlapEnd(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (OtherActor && OtherActor == UGameplayStatics::GetPlayerPawn(GetWorld(), 0))
	{
		if (UAudioManagerSubsystem* AudioManager = GetGameInstance()->GetSubsystem<UAudioManagerSubsystem>())
		{
			AudioManager->ClearInteriorSoundscape(this);
		}
	}
}