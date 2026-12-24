// Ketuoso Games

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Game/Data/ACD_GameData.h"
#include "ACD_AnomalyReactionComponent.generated.h"

class UACD_AnomalyBehaviorBase;
class UDataTable;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FACD_OnAnomalyRuntimeStateChanged, FACD_AnomalyRuntimeState, NewState);

UCLASS(ClassGroup = (Anomaly), meta = (BlueprintSpawnableComponent))
class STORAGECONDITIONS_API UACD_AnomalyReactionComponent : public UActorComponent
{
	GENERATED_BODY()

public:

	UACD_AnomalyReactionComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "Anomaly")
	void InitializeFromItemData(const FACD_AnomalyData& NewItemDefinition, UDataTable* NewAnomalyDefinitions);

	// Передаёт воздействие всем поведениям предмета. Сам компонент не знает его смысл.
	UFUNCTION(BlueprintCallable, Category = "Anomaly|Stimulus")
	void ApplyStimulus(FName StimulusID, float Value = 1.0f, AActor* SourceActor = nullptr);

	// Последовательно пропускает базовое показание через поведения предмета.
	UFUNCTION(BlueprintCallable, Category = "Anomaly|Measurement")
	float Measure(FName MeasurementID, float BaselineValue = 0.0f, AActor* Instrument = nullptr);

	UFUNCTION(BlueprintCallable, Category = "Anomaly|State")
	void SetRuntimeValue(FName ValueID, float NewValue);

	UFUNCTION(BlueprintPure, Category = "Anomaly|State")
	float GetRuntimeValue(FName ValueID, float DefaultValue = 0.0f) const;

	UFUNCTION(BlueprintCallable, Category = "Anomaly|State")
	void SetRuntimeFlag(FName FlagID, bool bNewValue);

	UFUNCTION(BlueprintPure, Category = "Anomaly|State")
	bool GetRuntimeFlag(FName FlagID, bool bDefaultValue = false) const;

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

private:

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Anomaly", meta = (AllowPrivateAccess = "true"))
	FACD_AnomalyData ItemDefinition;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Anomaly", meta = (AllowPrivateAccess = "true"))
	FACD_AnomalyRuntimeState RuntimeState;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UACD_AnomalyBehaviorBase>> BehaviorInstances;

	void CreateBehaviors(UDataTable* AnomalyDefinitions);
	void NotifyStateChanged();
};
