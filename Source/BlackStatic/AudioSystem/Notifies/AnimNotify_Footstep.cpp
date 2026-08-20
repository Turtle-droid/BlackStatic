#include "AnimNotify_Footstep.h"
#include "AudioManagerSubsystem.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"

UAnimNotify_Footstep::UAnimNotify_Footstep()
{
#if WITH_EDITORONLY_DATA
	NotifyColor = FColor(200, 160, 40);
#endif
}

void UAnimNotify_Footstep::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	if (!MeshComp)
	{
		return;
	}

	const UWorld* World = MeshComp->GetWorld();
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	UAudioManagerSubsystem* AudioManager = GameInstance ? GameInstance->GetSubsystem<UAudioManagerSubsystem>() : nullptr;
	if (AudioManager)
	{
		AudioManager->PlayFootstepFromSocket(MeshComp, FootSocketName, TraceDistance, VolumeScale);
	}
}

#if WITH_EDITOR
FString UAnimNotify_Footstep::GetNotifyName_Implementation() const
{
	return FString::Printf(TEXT("Footstep: %s"), *FootSocketName.ToString());
}
#endif
