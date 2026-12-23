


#include "Game/Core/Interface/ACD_Interactable.h"

void IACD_Interactable::Interact_Implementation(AACD_PlayerController* Interactor)
{
}

bool IACD_Interactable::CanInteract_Implementation(AACD_PlayerController* Interactor)
{
	return false;
}

FText IACD_Interactable::GetInteractionText_Implementation(AACD_PlayerController* Interactor)
{
	return FText::GetEmpty();
}

void IACD_Interactable::GetInspectorPoint_Implementation(FVector& OutTargetLocation, FRotator& OutTargetRotation)
{
	OutTargetLocation = FVector::ZeroVector;
	OutTargetRotation = FRotator::ZeroRotator;
}

void IACD_Interactable::GetInspectionPoint_Implementation(FVector& OutTargetLocation, FRotator& OutTargetRotation)
{
	OutTargetLocation = FVector::ZeroVector;
	OutTargetRotation = FRotator::ZeroRotator;
}

void IACD_Interactable::MoveItemToLocation_Implementation(FVector TargetLocation, FRotator TargetRotation)
{
}

void IACD_Interactable::Activated_Implementation(AACD_PlayerController* Interactor)
{
}

void IACD_Interactable::Deactivated_Implementation(AACD_PlayerController* Interactor)
{
}

EACD_ToolType IACD_Interactable::GetToolType_Implementation()
{
	return EACD_ToolType::None;
}
