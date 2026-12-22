// Fill out your copyright notice in the Description page of Project Settings.


#include "Game/Player/ACD_PlayerController.h"
#include "Game/Core/Interface/ACD_Interactable.h"
#include "Game/Player/ACD_PlayerCharacter.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedInputComponent.h"
#include "Game/Core/ACD_LevelGameMode.h"
#include "Game/Managers/ACD_ShiftManager.h"
#include "Game/Managers/ACD_ToolManager.h"
#include "Game/Items/ACD_ItemBase.h"

AACD_PlayerController::AACD_PlayerController()
{
}

void AACD_PlayerController::BeginPlay()
{
	Super::BeginPlay();

	OwnerCharacter = Cast<AACD_PlayerCharacter>(GetPawn());
	if (!OwnerCharacter) return;

	check(ACD_InputContext);
	UEnhancedInputLocalPlayerSubsystem* InputSubsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
	if (!InputSubsystem) return;
	InputSubsystem->AddMappingContext(ACD_InputContext, 0);

	SetShowMouseCursor(false);
	FInputModeGameOnly InputMode;
	SetInputMode(InputMode);

	Inizialization();
	RequestToolChange(EACD_ToolType::Workbanch);
}

void AACD_PlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
}

void AACD_PlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	UEnhancedInputComponent* EnhancedComponent = CastChecked<UEnhancedInputComponent>(InputComponent);

	EnhancedComponent->BindAction(ACD_Interact, ETriggerEvent::Completed,this, &AACD_PlayerController::Interact);
	EnhancedComponent->BindAction(ACD_NextTool, ETriggerEvent::Completed, this, &AACD_PlayerController::NextTool);
	EnhancedComponent->BindAction(ACD_PreviousTool, ETriggerEvent::Completed, this, &AACD_PlayerController::PreviousTool);

	EnhancedComponent->BindAction(ACD_MouseMove, ETriggerEvent::Triggered, this, &AACD_PlayerController::MoveMouse);
}

void AACD_PlayerController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	Trace();
}

void AACD_PlayerController::Inizialization()
{
	AACD_LevelGameMode* GameMode = Cast<AACD_LevelGameMode>(GetWorld()->GetAuthGameMode()); //получаем GameMode
	ShiftManager = GameMode->GetShiftManager();
	if (ShiftManager == nullptr)
	{
		//Вывод сообщение о том что не найдено
		return;
	}
	ToolManager = GameMode->GetToolManager();
	if (ToolManager == nullptr)
	{
		return;
	}
	Workbanch = ToolManager->GetToolByIndex(0);
}

void AACD_PlayerController::Trace()
{
	FVector WorldLocation;
	FVector WorldDirection;
	int32 SizeX;
	int32 SizeY;
	float TraceDistance = 10000.f;

	GetViewportSize(SizeX, SizeY);
	DeprojectScreenPositionToWorld(SizeX * 0.5f, SizeY * 0.5f, WorldLocation, WorldDirection);

	FVector StartLocation = WorldLocation;
	FVector EndLocation = StartLocation + (WorldDirection * TraceDistance);

	FHitResult HitResult;

	if (!GetWorld()->LineTraceSingleByChannel(HitResult, StartLocation, EndLocation, ECC_Visibility, FCollisionQueryParams::DefaultQueryParam, FCollisionResponseParams::DefaultResponseParam)) return;
	if (HitResult.GetActor()->Implements<UACD_Interactable>() && IACD_Interactable::Execute_CanInteract(HitResult.GetActor(), this))
	{
		
		if (CurrentTraceActor == HitResult.GetActor()) return;
		if (IsValid(CurrentTraceActor))
		{
			LastTraceActor = CurrentTraceActor;
		}
		CurrentTraceActor = HitResult.GetActor();
		FText InteractionPrompt = IACD_Interactable::Execute_GetInteractionText(CurrentTraceActor, this);
		// вызов и вывод текстового промпта
		return;
	}
	if (IsValid(CurrentTraceActor))
	{
		LastTraceActor = CurrentTraceActor;
		CurrentTraceActor = nullptr;
		// вызов и очистка текстового промпта
	}

}

void AACD_PlayerController::RequestToolChange(EACD_ToolType NewToolType)
{
	if (NewToolType == EACD_ToolType::None)
	{
		IACD_Interactable::Execute_Interact(CurrentTraceActor, this);
	}
	else
	{
		if (CurrentToolType == NewToolType) return;

		LastToolType = CurrentToolType; // Текущий инструмент сделать предыдущим
		LastTraceActor = CurrentTraceActor; // Текущего актера сделать предыдущим
		CurrentInteractActor = CurrentTraceActor; // Новый актер становится текущим
		CurrentToolType = NewToolType; // Новый инструмент становится текущим

		switch (CurrentToolType)
		{
		case EACD_ToolType::Workbanch:
		{
			CurrentInteractActor = Workbanch;
			IACD_Interactable::Execute_Deactivated(CurrentInteractActor, this);
			MoveToTool();
			MoveItemToInspectionPoint();
			ShowMouseAndInputMode(false);
			IndexCurrentTool = 0;
			// Обновлние HUD игрока для показана Next, Previous Tool.
			break;
		}
		case EACD_ToolType::Screen:
		{
			IACD_Interactable::Execute_Activated(CurrentInteractActor, this);
			MoveToTool();
			ShowMouseAndInputMode(true);
			// вызов подписки у интструмента
			break;
		}
		case EACD_ToolType::IncomingReport:
		{
			IACD_Interactable::Execute_Activated(CurrentInteractActor, this);
			break;
		}
		case EACD_ToolType::Lamp:
		{
			MoveToTool();
			MoveItemToInspectionPoint();
			IndexCurrentTool = ToolManager->GetIndexByTool(CurrentInteractActor);
			// Обновлние HUD игрока для показана Next, Previous Tool.
			break;
		}
		case EACD_ToolType::Scales:
		{
			MoveToTool();
			MoveItemToInspectionPoint();
			IndexCurrentTool = ToolManager->GetIndexByTool(CurrentInteractActor);
			// Обновлние HUD игрока для показана Next, Previous Tool.
			break;
		}
		default:
			break;
		}


	}
}


void AACD_PlayerController::MoveToTool()
{
	FVector TargetLocation;
	FRotator TargetRotation;
	IACD_Interactable::Execute_GetInspectorPoint(CurrentInteractActor, TargetLocation, TargetRotation);
	OwnerCharacter->MoveToTool(TargetLocation, TargetRotation);
}

void AACD_PlayerController::MoveItemToInspectionPoint()
{
	FVector TargetLocation = FVector::ZeroVector;
	FRotator TargetRotation = FRotator::ZeroRotator;
	if (CurrentToolType == EACD_ToolType::Workbanch)
	{
		IACD_Interactable::Execute_GetInspectorPoint(CurrentInteractActor, TargetLocation, TargetRotation);
		CurrentItem = ShiftManager->GetCurrentItem();
		IACD_Interactable::Execute_MoveItemToLocation(CurrentItem, TargetLocation, TargetRotation);
	}
	else
	{
		CurrentItem = ShiftManager->GetCurrentItem();
		FVector SpawnPoint = FVector::ZeroVector; // Получаем ShiftManager->GetSpawnPoint
		IACD_Interactable::Execute_MoveItemToLocation(CurrentItem, SpawnPoint, TargetRotation);
	}
}

void AACD_PlayerController::ShowMouseAndInputMode(bool NewValue)
{
	SetShowMouseCursor(NewValue);
	if (NewValue)
	{
		int32 SizeX;
		int32 SizeY;
		GetViewportSize(SizeX, SizeY);
		SetMouseLocation(SizeX / 2, SizeY / 2);
		FInputModeGameAndUI InputMode;
		SetInputMode(InputMode);
	}
	else
	{
		FInputModeGameOnly InputMode;
		SetInputMode(InputMode);
	}
}

bool AACD_PlayerController::CanSwitchTool()
{
	if (ShiftManager->GetShiftState() == EACD_ShiftState::NotStarted) return false;
	if (CurrentToolType == EACD_ToolType::IncomingReport || CurrentToolType == EACD_ToolType::Screen) return false;
	return true;
}

void AACD_PlayerController::Interact()
{
	if (IsValid(CurrentTraceActor))
	{
		RequestToolChange(IACD_Interactable::Execute_GetToolType(CurrentTraceActor));
	}
	else
	{
		RequestToolChange(EACD_ToolType::Workbanch);
	}
}

void AACD_PlayerController::MoveMouse(const FInputActionValue& InputActionValue)
{
	FVector2D ActionValue = InputActionValue.Get<FVector2D>();
	if (Inspecting)
	{
		if (!ShiftManager->GetCurrentItem()) return;
		
		ShiftManager->GetCurrentItem()->RotateItem(ActionValue);
	}
	else
	{
		if (CurrentToolType != EACD_ToolType::Workbanch) return;
		if (!OwnerCharacter) return;
		OwnerCharacter->LookAtRotation(ActionValue);
	}
}

void AACD_PlayerController::NextTool()
{
	if (!CanSwitchTool()) return;
	CurrentInteractActor = ToolManager->GetNextTool(IndexCurrentTool);
	CurrentToolType = IACD_Interactable::Execute_GetToolType(CurrentInteractActor);
	FVector TargetLocation;
	FRotator TargetRotation;
	IACD_Interactable::Execute_GetInspectorPoint(CurrentInteractActor, TargetLocation, TargetRotation);
	OwnerCharacter->MoveToTool(TargetLocation, TargetRotation);
	IndexCurrentTool = ToolManager->GetIndexByTool(CurrentInteractActor);
	MoveItemToInspectionPoint();
	// Обновлние HUD игрока для показана Next, Previous Tool.
}

void AACD_PlayerController::PreviousTool()
{
	if (!CanSwitchTool()) return;
	CurrentInteractActor = ToolManager->GetPreviuosTool(IndexCurrentTool);
	CurrentToolType = IACD_Interactable::Execute_GetToolType(CurrentInteractActor);
	FVector TargetLocation;
	FRotator TargetRotation;
	IACD_Interactable::Execute_GetInspectorPoint(CurrentInteractActor, TargetLocation, TargetRotation);
	OwnerCharacter->MoveToTool(TargetLocation, TargetRotation);
	IndexCurrentTool = ToolManager->GetIndexByTool(CurrentInteractActor);
	MoveItemToInspectionPoint();
	// Обновлние HUD игрока для показана Next, Previous Tool.
}

void AACD_PlayerController::CompletedLMB()
{
	Inspecting = false;
}

void AACD_PlayerController::StartLMB()
{
	if (CurrentToolType == EACD_ToolType::Lamp)
	{
		Inspecting = true;
	}
	else
	{
		Inspecting = false;
	}
}

