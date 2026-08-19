#include "FootstepNotifySetupCommandlet.h"

#if WITH_EDITOR

#include "AnimNotify_Footstep.h"
#include "AnimationBlueprintLibrary.h"
#include "EditorAssetLibrary.h"
#include "Animation/AnimSequence.h"

DEFINE_LOG_CATEGORY_STATIC(LogFootstepNotifySetup, Log, All);

int32 UFootstepNotifySetupCommandlet::Main(const FString& Params)
{
	const FString Base = TEXT("/Game/Characters/Mannequins/Anims/Unarmed");

	const TArray<FString> RelativePaths = {
		TEXT("Walk/MF_Unarmed_Walk_Fwd"),
		TEXT("Walk/MF_Unarmed_Walk_Bwd"),
		TEXT("Walk/MF_Unarmed_Walk_Left"),
		TEXT("Walk/MF_Unarmed_Walk_Right"),
		TEXT("Walk/MF_Unarmed_Walk_Fwd_Left"),
		TEXT("Walk/MF_Unarmed_Walk_Fwd_Right"),
		TEXT("Walk/MF_Unarmed_Walk_Bwd_Left"),
		TEXT("Walk/MF_Unarmed_Walk_Bwd_Right"),
		TEXT("Jog/MF_Unarmed_Jog_Fwd"),
		TEXT("Jog/MF_Unarmed_Jog_Bwd"),
		TEXT("Jog/MF_Unarmed_Jog_Left"),
		TEXT("Jog/MF_Unarmed_Jog_Right"),
		TEXT("Jog/MF_Unarmed_Jog_Fwd_Left"),
		TEXT("Jog/MF_Unarmed_Jog_Fwd_Right"),
		TEXT("Jog/MF_Unarmed_Jog_Bwd_Left"),
		TEXT("Jog/MF_Unarmed_Jog_Bwd_Right"),
	};

	static const FName NotifyTrackName(TEXT("Footsteps"));

	// Rough estimated contact points for a 2-step gait cycle - not measured from the actual
	// foot-plant frames. Nudge these by eye in the Editor's AnimSequence Notifies timeline.
	constexpr float LeftFootTimeRatio = 0.02f;
	constexpr float RightFootTimeRatio = 0.52f;

	int32 SuccessCount = 0;

	for (const FString& RelativePath : RelativePaths)
	{
		const FString AssetPath = Base / RelativePath;
		UAnimSequence* AnimSeq = Cast<UAnimSequence>(UEditorAssetLibrary::LoadAsset(AssetPath));
		if (!AnimSeq)
		{
			UE_LOG(LogFootstepNotifySetup, Error, TEXT("Could not load %s"), *AssetPath);
			continue;
		}

		UAnimationBlueprintLibrary::RemoveAnimationNotifyEventsByTrack(AnimSeq, NotifyTrackName);
		UAnimationBlueprintLibrary::AddAnimationNotifyTrack(AnimSeq, NotifyTrackName, FLinearColor(0.9f, 0.6f, 0.1f, 1.0f));

		const float SequenceLength = AnimSeq->GetPlayLength();
		const float LeftTime = SequenceLength * LeftFootTimeRatio;
		const float RightTime = SequenceLength * RightFootTimeRatio;

		UAnimNotify* LeftNotify = UAnimationBlueprintLibrary::AddAnimationNotifyEvent(AnimSeq, NotifyTrackName, LeftTime, UAnimNotify_Footstep::StaticClass());
		if (UAnimNotify_Footstep* LeftFootstep = Cast<UAnimNotify_Footstep>(LeftNotify))
		{
			LeftFootstep->FootSocketName = TEXT("foot_l");
		}

		UAnimNotify* RightNotify = UAnimationBlueprintLibrary::AddAnimationNotifyEvent(AnimSeq, NotifyTrackName, RightTime, UAnimNotify_Footstep::StaticClass());
		if (UAnimNotify_Footstep* RightFootstep = Cast<UAnimNotify_Footstep>(RightNotify))
		{
			RightFootstep->FootSocketName = TEXT("foot_r");
		}

		if (LeftNotify && RightNotify)
		{
			const bool bSaved = UEditorAssetLibrary::SaveLoadedAsset(AnimSeq, false);
			UE_LOG(LogFootstepNotifySetup, Display, TEXT("%s len=%.3f L=%.3f R=%.3f saved=%d"), *AssetPath, SequenceLength, LeftTime, RightTime, bSaved ? 1 : 0);
			++SuccessCount;
		}
		else
		{
			UE_LOG(LogFootstepNotifySetup, Error, TEXT("Failed to add notify events on %s"), *AssetPath);
		}
	}

	UE_LOG(LogFootstepNotifySetup, Display, TEXT("%d/%d sequences updated"), SuccessCount, RelativePaths.Num());
	return 0;
}

#endif // WITH_EDITOR
