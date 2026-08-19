#pragma once

#include "CoreMinimal.h"

#if WITH_EDITOR

#include "Commandlets/Commandlet.h"
#include "FootstepNotifySetupCommandlet.generated.h"

// One-off tool: adds UAnimNotify_Footstep events to the Unarmed walk/jog cycle AnimSequences.
// Run via: UnrealEditor-Cmd.exe <uproject> -run=FootstepNotifySetup
UCLASS()
class UFootstepNotifySetupCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	virtual int32 Main(const FString& Params) override;
};

#endif // WITH_EDITOR
