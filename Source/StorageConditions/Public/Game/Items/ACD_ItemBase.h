// Ketuoso Games

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Game/Core/Interface/ACD_Interactable.h"
#include "Game/Data/ACD_GameData.h"
#include "ACD_ItemBase.generated.h"

class UStaticMeshComponent;
class UACD_AnomalyReactionComponent;

UCLASS(Blueprintable)
class STORAGECONDITIONS_API AACD_ItemBase : public AActor, public IACD_Interactable
{
	GENERATED_BODY()

public:

	AACD_ItemBase();

	UFUNCTION(BlueprintCallable, Category = "Item")
	void SetItemData(const FACD_AnomalyData& NewItemData);

	UFUNCTION(BlueprintPure, Category = "Item")
	FACD_AnomalyData GetItemData() const { return ItemData; }

	UFUNCTION(BlueprintCallable, Category = "Item")
	void SetInspectorProfile(const FACD_InspectorProfile& NewInspectorProfile);

	UFUNCTION(BlueprintPure, Category = "Item")
	FACD_InspectorProfile GetInspectorProfile() const { return InspectorProfile; }

	UFUNCTION(BlueprintCallable, Category = "Incoming Report")
	void SetIncomingReportData(const FACD_IncomingReportData& NewReportData);

	UFUNCTION(BlueprintPure, Category = "Incoming Report")
	FACD_IncomingReportData GetIncomingReportData() const { return IncomingReportData; }

	UFUNCTION(BlueprintPure, Category = "Anomaly")
	UACD_AnomalyReactionComponent* GetAnomalyReactionComponent() const { return AnomalyReactionComponent; }

	UFUNCTION(BlueprintPure, Category = "Anomaly")
	FACD_AnomalyRuntimeState GetRuntimeState() const;

	UFUNCTION(BlueprintCallable, Category = "Anomaly|Heat")
	void ApplyHeat(float NewTemperatureCelsius);

	void RotateItem(FVector2D ActionValue);

	virtual void MoveItemToLocation_Implementation(FVector TargetLocation, FRotator TargetRotation) override;

protected:

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> SceneRoot = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> ItemMesh = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UACD_AnomalyReactionComponent> AnomalyReactionComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Item")
	FACD_AnomalyData ItemData;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Item")
	FACD_InspectorProfile InspectorProfile;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Incoming Report")
	FACD_IncomingReportData IncomingReportData;

	UPROPERTY(EditAnywhere, Category = "Inspection")
	float RotationSensitivity = 2.0f;
};
