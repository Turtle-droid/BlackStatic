#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AnomalyEmitterComponent.generated.h"

// Marks an actor (Musta-Routa crystal formation, Frost Husk, Otso-Kalma) as a source of
// radiometric "Kohina" noise. UAudioManagerSubsystem polls registered emitters each tick
// of its anomaly update timer and drives the persistent Kohina MetaSound off the closest one.
UCLASS(ClassGroup = (Audio), meta = (BlueprintSpawnableComponent))
class BLACKSTATIC_API UAnomalyEmitterComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UAnomalyEmitterComponent();

	// Distance at which the anomaly starts to be audible at all.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Anomaly")
	float MaxRadiationRadius = 1500.0f;

	// Distance at or within which radiation intensity is fully saturated (1.0).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Anomaly")
	float CoreRadiationRadius = 250.0f;

	// Multiplier applied to the computed intensity - use >1 for boss entities, <1 for minor shards.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Anomaly")
	float EmissionStrength = 1.0f;

	// Emission on/off switch. Deliberately independent of UActorComponent's own Activate/Deactivate
	// state (bIsActive is already taken by the base class) so gameplay code can silence an emitter
	// without touching component activation.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Anomaly")
	bool bAnomalyActive = true;

	UFUNCTION(BlueprintCallable, Category = "Anomaly")
	void SetAnomalyActive(bool bNewActive);

	UFUNCTION(BlueprintCallable, Category = "Anomaly")
	void SetEmissionStrength(float NewStrength);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
};
