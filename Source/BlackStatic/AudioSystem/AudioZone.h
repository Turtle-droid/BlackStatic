#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AudioSystemTypes.h"
#include "AudioZone.generated.h"

class UBoxComponent;
class UBillboardComponent;

UCLASS()
class BLACKSTATIC_API AAudioZone : public AActor
{
	GENERATED_BODY()

public:
	AAudioZone();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio Settings")
	FZoneMusicData MusicData;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio Settings")
	FZoneAmbienceData AmbienceData;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio Settings")
	int32 Priority = 0;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> ZoneVolume;

private:
	UFUNCTION()
	void OnOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnOverlapEnd(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	UPROPERTY()
	TObjectPtr<UBillboardComponent> EditorIcon;
};
