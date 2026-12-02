

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FR_EscapeZone.generated.h"

class UBoxComponent;
class UFR_ObjectiveSourceComponent;

UCLASS()
class FALSEROUTES_API AFR_EscapeZone : public AActor
{
	GENERATED_BODY()
	
public:	

	AFR_EscapeZone();

protected:

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "EscapeBox") TObjectPtr<UBoxComponent> EscapeBox;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Objectives") TObjectPtr<UFR_ObjectiveSourceComponent> ObjectiveSource;


	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Objectives") FName SourceNodeId;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Objectives") bool bTriggerOnce = true;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Objectives") bool bHasTriggered = false;

private:

	UFUNCTION() void HandleActorBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
	bool TryEscape(AActor* Actor);

};
