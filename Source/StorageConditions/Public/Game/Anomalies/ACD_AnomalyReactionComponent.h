// Ketuoso Games

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Game/Data/ACD_GameData.h"
#include "TimerManager.h"
#include "ACD_AnomalyReactionComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FACD_OnAnomalyRuntimeStateChanged, FACD_AnomalyRuntimeState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FACD_OnWaterProduced);

UCLASS(ClassGroup = (Anomaly), meta = (BlueprintSpawnableComponent))
class STORAGECONDITIONS_API UACD_AnomalyReactionComponent : public UActorComponent
{
	GENERATED_BODY()

public:

	UACD_AnomalyReactionComponent();

	UFUNCTION(BlueprintCallable, Category = "Anomaly")
	void InitializeFromItemData(const FACD_AnomalyData& NewItemDefinition);

	UFUNCTION(BlueprintCallable, Category = "Anomaly|Heat")
	void ApplyHeat(float NewTemperatureCelsius);

	UFUNCTION(BlueprintCallable, Category = "Anomaly")
	void SetWet(bool bNewWet);

	UFUNCTION(BlueprintCallable, Category = "Anomaly|Properties")
	void AddProperty(FName PropertyID);

	UFUNCTION(BlueprintCallable, Category = "Anomaly|Properties")
	void RemoveProperty(FName PropertyID);

	UFUNCTION(BlueprintPure, Category = "Anomaly|Properties")
	bool HasProperty(FName PropertyID) const;

	UFUNCTION(BlueprintPure, Category = "Anomaly")
	FACD_AnomalyRuntimeState GetRuntimeState() const { return RuntimeState; }

	UPROPERTY(BlueprintAssignable, Category = "Anomaly")
	FACD_OnAnomalyRuntimeStateChanged OnRuntimeStateChanged;

	UPROPERTY(BlueprintAssignable, Category = "Anomaly")
	FACD_OnWaterProduced OnWaterProduced;

protected:

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Anomaly", meta = (AllowPrivateAccess = "true"))
	FACD_AnomalyData ItemDefinition;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Anomaly", meta = (AllowPrivateAccess = "true"))
	FACD_AnomalyRuntimeState RuntimeState;

	UPROPERTY(EditDefaultsOnly, Category = "Reaction IDs")
	FName SelfCleaningAnomalyID = TEXT("SelfCleaning");

	UPROPERTY(EditDefaultsOnly, Category = "Reaction IDs")
	FName ProducesWaterWhenHeatedAnomalyID = TEXT("ProducesWaterWhenHeated");

	UPROPERTY(EditDefaultsOnly, Category = "Reaction IDs")
	FName RustPropertyID = TEXT("Rust");

	UPROPERTY(EditDefaultsOnly, Category = "Reaction IDs")
	FName DirtPropertyID = TEXT("Dirt");

	UPROPERTY(EditDefaultsOnly, Category = "Reaction IDs")
	FName WornPropertyID = TEXT("Worn");

	UPROPERTY(EditDefaultsOnly, Category = "Reactions")
	bool bEnableSelfCleaningTimer = true;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> FallbackBaseMaterial = nullptr;

	FTimerHandle SelfCleaningTimer;
	bool bComponentBeganPlay = false;

	void RefreshVisuals();
	void NotifyStateChanged();
	void UpdateSelfCleaningTimer();
	void HandleSelfCleaningInterval();
	bool HasCleaningTargets() const;
};
