#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AudioZoneComponent.generated.h"

class UAudioZoneDataAsset;
class UPrimitiveComponent;

// Generic, modular environmental audio space. Attach to any actor that has a primitive collision
// component - a trigger volume, an AVolume-derived actor, or a bespoke Blueprint actor - and
// assign a UAudioZoneDataAsset to make that actor drive music/ambience/reverb through
// UAudioManagerSubsystem while a locally-controlled pawn is inside it. Replaces the old
// AAudioZone / AInteriorAudioZone actor pair: any placed actor becomes a zone just by adding
// this component and assigning data, instead of requiring a dedicated actor class per zone shape.
UCLASS(ClassGroup = (Audio), meta = (BlueprintSpawnableComponent))
class BLACKSTATIC_API UAudioZoneComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UAudioZoneComponent();

	// The environment profile this zone pushes onto the audio manager's priority stack while active.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio Zone")
	TObjectPtr<UAudioZoneDataAsset> ZoneData;

	// If true, resolves the owner's root primitive component (or an AVolume owner's brush
	// component) at BeginPlay and binds overlap events to automatically call EnterZone/ExitZone.
	// Set false to drive EnterZone/ExitZone manually (e.g. from a StateTree task, cutscene, or a
	// trigger Blueprint that already has its own overlap handling).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio Zone")
	bool bAutoBindToOwnerOverlap = true;

	// Pushes ZoneData onto UAudioManagerSubsystem's active zone stack. Safe to call multiple times;
	// only the first call while inactive has an effect. InstigatorActor is informational only.
	UFUNCTION(BlueprintCallable, Category = "Audio Zone")
	void EnterZone(AActor* InstigatorActor);

	// Pops ZoneData from UAudioManagerSubsystem's active zone stack. Safe to call multiple times;
	// only the first call while active has an effect. InstigatorActor is informational only.
	UFUNCTION(BlueprintCallable, Category = "Audio Zone")
	void ExitZone(AActor* InstigatorActor);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	// Resolves the primitive to bind overlap events to: the owner's root primitive component, or
	// (for AVolume owners, which have no separate root primitive) the volume's brush component.
	UPrimitiveComponent* ResolveOverlapPrimitive() const;

	// True if OtherActor is a locally-controlled pawn - the only instigator this component reacts
	// to automatically. Checking IsLocallyControlled() instead of comparing against
	// UGameplayStatics::GetPlayerPawn(World, 0) keeps this correct under split-screen/listen-server
	// setups instead of hardcoding a single player index.
	static bool IsRelevantInstigator(const AActor* OtherActor);

	UFUNCTION()
	void OnOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnOverlapEnd(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	// Cached so EndPlay unbinds from the exact component BeginPlay bound to.
	TWeakObjectPtr<UPrimitiveComponent> BoundPrimitive;

	// Tracks whether this component currently has ZoneData pushed onto the manager's stack, so
	// EndPlay and repeated Enter/ExitZone calls can never double-push or double-pop.
	bool bZoneActive = false;
};
