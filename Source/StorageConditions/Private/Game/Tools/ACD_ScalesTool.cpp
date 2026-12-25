// Ketuoso Games

#include "Game/Tools/ACD_ScalesTool.h"
#include "Blueprint/UserWidget.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Game/Items/ACD_ItemBase.h"
#include "Game/UI/ACD_ScalesWidgetInterface.h"

AACD_ScalesTool::AACD_ScalesTool()
{
	ToolType = EACD_ToolType::Scales;
	ToolDisplayName = NSLOCTEXT("ACD_Tool", "ScalesName", "Весы");
	InteractionText = NSLOCTEXT("ACD_Tool", "ScalesInteraction", "Использовать весы");
}

void AACD_ScalesTool::Activated_Implementation(AACD_PlayerController* Interactor)
{
	Super::Activated_Implementation(Interactor);

	if (!ScalesWidget && ScalesWidgetClass && Interactor)
	{
		ScalesWidget = CreateWidget<UUserWidget>(Interactor, ScalesWidgetClass);
		if (ScalesWidget)
		{
			ScalesWidget->AddToViewport(10);
		}
	}

	SetWeight(0.0f, FText::GetEmpty());
	SetStatus(NSLOCTEXT("ACD_Scales", "Ready", "НАЖМИТЕ ЛКМ ДЛЯ ВЗВЕШИВАНИЯ"));
}

void AACD_ScalesTool::Deactivated_Implementation(AACD_PlayerController* Interactor)
{
	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(WeighingTimer);
	}
	bIsWeighing = false;
	ItemToWeigh = nullptr;

	if (ScalesWidget)
	{
		ScalesWidget->RemoveFromParent();
		ScalesWidget = nullptr;
	}

	Super::Deactivated_Implementation(Interactor);
}

void AACD_ScalesTool::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(WeighingTimer);
	}
	Super::EndPlay(EndPlayReason);
}

void AACD_ScalesTool::PlaceItemOnPlatform(AACD_ItemBase* Item)
{
	if (!IsValid(Item) || !InspectionPoint)
	{
		return;
	}

	const FRotator TargetRotation = InspectionPoint->GetComponentRotation();
	Item->SetActorRotation(TargetRotation);

	FVector TargetLocation = InspectionPoint->GetComponentLocation();
	const FBox ItemBounds = Item->GetComponentsBoundingBox(true);
	if (ItemBounds.IsValid)
	{
		// Смещение от pivot до нижней границы предмета в текущей ориентации.
		const float PivotToBottom = Item->GetActorLocation().Z - ItemBounds.Min.Z;
		TargetLocation.Z += PivotToBottom + SurfaceClearance;
	}

	IACD_Interactable::Execute_MoveItemToLocation(Item, TargetLocation, TargetRotation);
}

void AACD_ScalesTool::StartWeighing(AACD_ItemBase* Item)
{
	if (bIsWeighing)
	{
		return;
	}
	if (!IsValid(Item))
	{
		SetStatus(NSLOCTEXT("ACD_Scales", "NoItem", "ПРЕДМЕТ НЕ НАЙДЕН"));
		return;
	}

	ItemToWeigh = Item;
	bIsWeighing = true;
	SetWeight(0.0f, FText::GetEmpty());
	SetStatus(NSLOCTEXT("ACD_Scales", "Measuring", "ВЗВЕШИВАНИЕ..."));

	if (WeighingDuration <= 0.0f)
	{
		CompleteWeighing();
		return;
	}
	GetWorld()->GetTimerManager().SetTimer(
		WeighingTimer,
		this,
		&AACD_ScalesTool::CompleteWeighing,
		WeighingDuration,
		false);
}

void AACD_ScalesTool::CompleteWeighing()
{
	bIsWeighing = false;
	if (!IsValid(ItemToWeigh))
	{
		SetStatus(NSLOCTEXT("ACD_Scales", "MeasurementFailed", "ИЗМЕРЕНИЕ НЕ ВЫПОЛНЕНО"));
		return;
	}

	const float ActualMass = ItemToWeigh->GetItemData().ActualMassGrams;
	const float SafePrecision = FMath::Max(0.01f, PrecisionGrams);
	LastMeasuredMassGrams = FMath::RoundToFloat(ActualMass / SafePrecision) * SafePrecision;

	int32 DecimalCount = 0;
	if (SafePrecision < 0.1f)
	{
		DecimalCount = 2;
	}
	else if (SafePrecision < 1.0f)
	{
		DecimalCount = 1;
	}

	const FString MassString = FString::Printf(TEXT("%.*f г"), DecimalCount, LastMeasuredMassGrams);
	SetWeight(LastMeasuredMassGrams, FText::FromString(MassString));
	SetStatus(NSLOCTEXT("ACD_Scales", "Completed", "ВЗВЕШИВАНИЕ ЗАВЕРШЕНО"));
	ItemToWeigh = nullptr;
}

void AACD_ScalesTool::SetStatus(const FText& StatusText)
{
	if (ScalesWidget && ScalesWidget->Implements<UACD_ScalesWidgetInterface>())
	{
		IACD_ScalesWidgetInterface::Execute_SetScalesStatus(ScalesWidget, StatusText);
	}
}

void AACD_ScalesTool::SetWeight(float MassGrams, const FText& MassText)
{
	if (ScalesWidget && ScalesWidget->Implements<UACD_ScalesWidgetInterface>())
	{
		IACD_ScalesWidgetInterface::Execute_SetScalesWeight(ScalesWidget, MassGrams, MassText);
	}
}
