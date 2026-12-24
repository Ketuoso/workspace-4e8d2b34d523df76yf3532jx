// Ketuoso Games

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Game/Data/ACD_GameData.h"
#include "ACD_AnomalyBehaviorBase.generated.h"

class UACD_AnomalyBehaviorBase;
class UACD_AnomalyReactionComponent;

// Общее описание аномалии. Конкретное поведение задаётся отдельным классом.
USTRUCT(BlueprintType)
struct FACD_AnomalyDefinition : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anomaly")
	FName AnomalyID = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anomaly")
	TSubclassOf<UACD_AnomalyBehaviorBase> BehaviorClass;

	// Общие числовые параметры: задержка, сила, скорость и т. п.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anomaly")
	TMap<FName, float> Parameters;
};

UCLASS(Abstract, Blueprintable)
class STORAGECONDITIONS_API UACD_AnomalyBehaviorBase : public UObject
{
	GENERATED_BODY()

public:

	void Initialize(
		UACD_AnomalyReactionComponent* InReactionComponent,
		const FACD_AnomalyData& InItemData,
		const FACD_AnomalyDefinition& InDefinition);

	UFUNCTION(BlueprintPure, Category = "Anomaly")
	bool RequiresTick() const { return bRequiresTick; }

	UFUNCTION(BlueprintPure, Category = "Anomaly")
	UACD_AnomalyReactionComponent* GetReactionComponent() const { return ReactionComponent; }

	UFUNCTION(BlueprintPure, Category = "Anomaly")
	FACD_AnomalyData GetItemData() const { return ItemData; }

	UFUNCTION(BlueprintPure, Category = "Anomaly")
	float GetParameter(FName ParameterID, float DefaultValue = 0.0f) const;

	// Вызывается один раз при инициализации предмета.
	UFUNCTION(BlueprintNativeEvent, Category = "Anomaly")
	void OnInitialize();
	virtual void OnInitialize_Implementation() {}

	// Внешнее воздействие: загрязнение, нагрев, удар, помещение в воду и т. п.
	UFUNCTION(BlueprintNativeEvent, Category = "Anomaly|Stimulus")
	void OnStimulus(FName StimulusID, float Value, AActor* SourceActor);
	virtual void OnStimulus_Implementation(FName StimulusID, float Value, AActor* SourceActor);

	// Изменяет показание инструмента. Если аномалия не влияет на измерение,
	// поведение должно вернуть CurrentValue без изменений.
	UFUNCTION(BlueprintNativeEvent, Category = "Anomaly|Measurement")
	float OnMeasure(FName MeasurementID, float CurrentValue, AActor* Instrument);
	virtual float OnMeasure_Implementation(FName MeasurementID, float CurrentValue, AActor* Instrument);

	// Вызывается только если включён bRequiresTick.
	UFUNCTION(BlueprintNativeEvent, Category = "Anomaly|Tick")
	void OnTick(float DeltaTime);
	virtual void OnTick_Implementation(float DeltaTime);

protected:

	UPROPERTY(Transient)
	TObjectPtr<UACD_AnomalyReactionComponent> ReactionComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Anomaly")
	FACD_AnomalyData ItemData;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Anomaly")
	FACD_AnomalyDefinition Definition;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Anomaly")
	bool bRequiresTick = false;
};
