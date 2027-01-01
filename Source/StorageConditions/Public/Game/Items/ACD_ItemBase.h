// Ketuoso Games

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Game/Core/Interface/ACD_Interactable.h"
#include "Game/Data/ACD_GameData.h"
#include "ACD_ItemBase.generated.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;
class UStaticMeshComponent;

UCLASS()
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

	UFUNCTION(BlueprintCallable, Category = "Player Report")
	void SetPlayerReportData(const FACD_PlayerReportData& NewReportData) { PlayerReportData = NewReportData; }

	UFUNCTION(BlueprintPure, Category = "Player Report")
	FACD_PlayerReportData GetPlayerReportData() const { return PlayerReportData; }

	void RotateItem(FVector2D ActionValue);
	FBox GetItemMeshBounds() const;

	virtual void MoveItemToLocation_Implementation(FVector TargetLocation, FRotator TargetRotation) override;

protected:

	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components") TObjectPtr<USceneComponent> SceneRoot = nullptr;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components") TObjectPtr<UStaticMeshComponent> ItemMesh = nullptr;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Item") FACD_AnomalyData ItemData;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Item") FACD_InspectorProfile InspectorProfile;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Incoming Report") FACD_IncomingReportData IncomingReportData;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Player Report") FACD_PlayerReportData PlayerReportData;

	UPROPERTY(EditAnywhere, Category = "Inspection") float RotationSensitivity = 2.0f;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item|Visual Properties") TObjectPtr<UMaterialInterface> VisualPropertiesMaterial = nullptr;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item|Visual Properties") TMap<FGameplayTag, FName> VisualPropertyParameters;

private:

	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> VisualPropertiesMID = nullptr;
	void InitializeVisualPropertyParameters();
	void RebuildVisualProperties();
	void ClearVisualProperties();
};
