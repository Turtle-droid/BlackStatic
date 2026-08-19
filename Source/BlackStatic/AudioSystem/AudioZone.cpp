#include "AudioZone.h"
#include "Components/BoxComponent.h"
#include "Components/BillboardComponent.h"
#include "AudioManagerSubsystem.h"
#include "Kismet/GameplayStatics.h"

AAudioZone::AAudioZone()
{
	PrimaryActorTick.bCanEverTick = false;

	ZoneVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("ZoneVolume"));
	RootComponent = ZoneVolume;
	ZoneVolume->SetCollisionProfileName(TEXT("Trigger"));

	EditorIcon = CreateDefaultSubobject<UBillboardComponent>(TEXT("EditorIcon"));
	if (EditorIcon)
	{
		EditorIcon->SetupAttachment(RootComponent);
		EditorIcon->bIsEditorOnly = true;
	}

	// This check prevents the dynamic delegates from being bound on the default archetype object, which can cause issues.
	if (!IsTemplate())
	{
		ZoneVolume->OnComponentBeginOverlap.AddDynamic(this, &AAudioZone::OnOverlapBegin);
		ZoneVolume->OnComponentEndOverlap.AddDynamic(this, &AAudioZone::OnOverlapEnd);
	}
}

void AAudioZone::OnOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (OtherActor && OtherActor == UGameplayStatics::GetPlayerPawn(GetWorld(), 0))
	{
		if (UAudioManagerSubsystem* AudioManager = GetGameInstance()->GetSubsystem<UAudioManagerSubsystem>())
		{
			AudioManager->OnPlayerEnterZone(this);
		}
	}
}

void AAudioZone::OnOverlapEnd(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (OtherActor && OtherActor == UGameplayStatics::GetPlayerPawn(GetWorld(), 0))
	{
		if (UAudioManagerSubsystem* AudioManager = GetGameInstance()->GetSubsystem<UAudioManagerSubsystem>())
		{
			AudioManager->OnPlayerExitZone(this);
		}
	}
}