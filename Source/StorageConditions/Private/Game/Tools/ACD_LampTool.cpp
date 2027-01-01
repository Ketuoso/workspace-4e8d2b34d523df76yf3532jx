// Ketuoso Games

#include "Game/Tools/ACD_LampTool.h"
#include "Components/SpotLightComponent.h"
#include "Game/Items/ACD_ItemBase.h"

AACD_LampTool::AACD_LampTool()
{
	ToolType = EACD_ToolType::Lamp;
	ToolDisplayName = NSLOCTEXT("ACD_Tool", "LampName", "Лампа");
	InteractionText = NSLOCTEXT("ACD_Tool", "LampInteraction", "Осмотреть предмет на лампе");

	// Значения по умолчанию для прототипа; в Blueprint можно переставить точки под конкретную модель станции.
	InspectionPoint->SetRelativeLocation(FVector(0.0, 0.0, 100.0));
	InspectorPoint->SetRelativeLocation(FVector(0.0, -180.0, 140.0));

	LeftSpotLight = CreateDefaultSubobject<USpotLightComponent>(TEXT("LeftSpotLight"));
	LeftSpotLight->SetupAttachment(SceneRoot);
	LeftSpotLight->SetRelativeLocation(FVector(-75.0, 0.0, 165.0));
	LeftSpotLight->SetIntensity(4500.0f);
	LeftSpotLight->SetAttenuationRadius(400.0f);
	LeftSpotLight->SetInnerConeAngle(12.0f);
	LeftSpotLight->SetOuterConeAngle(38.0f);
	LeftSpotLight->SetLightColor(FLinearColor(1.0f, 0.93f, 0.82f));
	LeftSpotLight->SetVisibility(false);

	RightSpotLight = CreateDefaultSubobject<USpotLightComponent>(TEXT("RightSpotLight"));
	RightSpotLight->SetupAttachment(SceneRoot);
	RightSpotLight->SetRelativeLocation(FVector(75.0, 0.0, 165.0));
	RightSpotLight->SetIntensity(4500.0f);
	RightSpotLight->SetAttenuationRadius(400.0f);
	RightSpotLight->SetInnerConeAngle(12.0f);
	RightSpotLight->SetOuterConeAngle(38.0f);
	RightSpotLight->SetLightColor(FLinearColor(0.88f, 0.94f, 1.0f));
	RightSpotLight->SetVisibility(false);
}

void AACD_LampTool::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	UpdateLightAim();
}

void AACD_LampTool::Activated_Implementation(AACD_PlayerController* Interactor)
{
	Super::Activated_Implementation(Interactor);
	SetLightsVisible(true);
	if (IsValid(InspectedItem))
	{
		InspectedItem->SetVisualPropertiesVisible(true);
	}
}

void AACD_LampTool::Deactivated_Implementation(AACD_PlayerController* Interactor)
{
	SetLightsVisible(false);
	if (IsValid(InspectedItem))
	{
		InspectedItem->SetVisualPropertiesVisible(false);
	}
	InspectedItem = nullptr;
	Super::Deactivated_Implementation(Interactor);
}

void AACD_LampTool::PlaceItemForInspection(AACD_ItemBase* Item)
{
	if (!IsValid(Item) || !InspectionPoint)
	{
		return;
	}

	if (IsValid(InspectedItem) && InspectedItem != Item)
	{
		InspectedItem->SetVisualPropertiesVisible(false);
	}
	InspectedItem = Item;
	InspectedItem->SetVisualPropertiesVisible(false);

	const FRotator TargetRotation = InspectionPoint->GetComponentRotation();
	Item->SetActorRotation(TargetRotation, ETeleportType::TeleportPhysics);

	FVector TargetLocation = InspectionPoint->GetComponentLocation();
	const FBox ItemBounds = Item->GetItemMeshBounds();
	if (ItemBounds.IsValid)
	{
		// Сохраняем смещение Actor Pivot относительно центра модели, но центр модели ставим в рабочую точку.
		TargetLocation += Item->GetActorLocation() - ItemBounds.GetCenter();
	}
	IACD_Interactable::Execute_MoveItemToLocation(Item, TargetLocation, TargetRotation);
}

void AACD_LampTool::UpdateLightAim()
{
	if (!InspectionPoint)
	{
		return;
	}

	const FVector TargetLocation = InspectionPoint->GetComponentLocation();
	for (USpotLightComponent* SpotLight : {LeftSpotLight, RightSpotLight})
	{
		if (!SpotLight)
		{
			continue;
		}
		const FVector LightDirection = TargetLocation - SpotLight->GetComponentLocation();
		if (!LightDirection.IsNearlyZero())
		{
			SpotLight->SetWorldRotation(LightDirection.Rotation());
		}
	}
}

void AACD_LampTool::SetLightsVisible(bool bVisible)
{
	if (LeftSpotLight)
	{
		LeftSpotLight->SetVisibility(bVisible);
	}
	if (RightSpotLight)
	{
		RightSpotLight->SetVisibility(bVisible);
	}
}
