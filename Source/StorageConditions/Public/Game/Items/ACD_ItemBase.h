// Ketuoso Games

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Game/Core/Interface/ACD_Interactable.h"
#include "Game/Data/ACD_GameData.h"
#include "ACD_ItemBase.generated.h"

class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;

// Настройки временного процедурного отображения визуального свойства.
// Позже их можно заменить авторскими материалами и декалями.
USTRUCT(BlueprintType)
struct FACD_VisualPropertyStyle
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual Property")
	FLinearColor Color = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual Property", meta = (ClampMin = "1", ClampMax = "32"))
	int32 PatchCount = 5;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual Property", meta = (ClampMin = "0.1"))
	float SizeMultiplier = 1.0f;

	// Отношение ширины пятна к длине. Маленькие значения дают полосы для царапин и трещин.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual Property", meta = (ClampMin = "0.02", ClampMax = "1.0"))
	float AspectRatio = 1.0f;
};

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

	void RotateItem(FVector2D ActionValue);

	// Признаки видимы только при активной лампе. Сами фактические теги при этом не раскрываются в UI.
	UFUNCTION(BlueprintCallable, Category = "Inspection")
	void SetVisualPropertiesVisible(bool bVisible);

	// Bounds только исходной модели, без временных меток визуальных свойств.
	FBox GetItemMeshBounds() const;

	virtual void MoveItemToLocation_Implementation(FVector TargetLocation, FRotator TargetRotation) override;

protected:

	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> SceneRoot = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> ItemMesh = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Item")
	FACD_AnomalyData ItemData;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Item")
	FACD_InspectorProfile InspectorProfile;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Incoming Report")
	FACD_IncomingReportData IncomingReportData;

	UPROPERTY(EditAnywhere, Category = "Inspection")
	float RotationSensitivity = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inspection|Visual Properties")
	TMap<FGameplayTag, FACD_VisualPropertyStyle> VisualPropertyStyles;

private:

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> VisualPatchMesh = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> VisualPatchMaterial = nullptr;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> VisualPropertyComponents;

	bool bVisualPropertiesVisible = false;

	void InitializeDefaultVisualPropertyStyles();
	void RebuildVisualProperties();
	void ClearVisualProperties();
	void CreateVisualPatchesForProperty(const FGameplayTag& PropertyTag, const FACD_VisualPropertyStyle& Style);
};
