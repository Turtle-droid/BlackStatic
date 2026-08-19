#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InteriorAudioZone.generated.h"

class USphereComponent;
class UBillboardComponent;
class USoundBase;
class UReverbEffect;

UCLASS()
class BLACKSTATIC_API AInteriorAudioZone : public AActor
{
	GENERATED_BODY()

public:
	AInteriorAudioZone();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USphereComponent> InsideVolume;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio Settings")
	TObjectPtr<USoundBase> InteriorAmbience;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio Settings")
	TObjectPtr<UReverbEffect> ReverbSetting;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio Settings", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float OutdoorAmbienceVolumeMultiplier = 0.1f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio Settings")
	float ReverbPriority = 1.0f;

protected:
	UPROPERTY()
	TObjectPtr<UBillboardComponent> EditorIcon;

	UFUNCTION()
	void OnInsideVolumeOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnInsideVolumeOverlapEnd(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);
};
