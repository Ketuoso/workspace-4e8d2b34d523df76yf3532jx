// Ketuoso Games

#pragma once

#include "CoreMinimal.h"
#include "Game/Tools/ACD_ToolBase.h"
#include "ACD_LampTool.generated.h"

class AACD_ItemBase;
class USpotLightComponent;

UCLASS(Blueprintable)
class STORAGECONDITIONS_API AACD_LampTool : public AACD_ToolBase
{
	GENERATED_BODY()

public:

	AACD_LampTool();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Activated_Implementation(AACD_PlayerController* Interactor) override;
	virtual void Deactivated_Implementation(AACD_PlayerController* Interactor) override;

	// Центрирует модель в InspectionPoint, не изменяя фактические данные предмета.
	UFUNCTION(BlueprintCallable, Category = "Lamp|Inspection")
	void PlaceItemForInspection(AACD_ItemBase* Item);

protected:

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USpotLightComponent> LeftSpotLight = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USpotLightComponent> RightSpotLight = nullptr;

private:

	UPROPERTY(Transient)
	TObjectPtr<AACD_ItemBase> InspectedItem = nullptr;

	void UpdateLightAim();
	void SetLightsVisible(bool bVisible);
};
