// Ketuoso Games


#include "Game/UI/ACD_PlayerHUD.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/PlayerController.h"
#include "Game/UI/ACD_PlayerHUDInterface.h"

void AACD_PlayerHUD::BeginPlay()
{
	Super::BeginPlay();

	if (!PlayerHUDWidgetClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("AACD_PlayerHUD: PlayerHUDWidgetClass is not assigned."));
		return;
	}

	APlayerController* OwnerController = GetOwningPlayerController();
	if (!OwnerController)
	{
		UE_LOG(LogTemp, Error, TEXT("AACD_PlayerHUD: owning PlayerController was not found."));
		return;
	}

	PlayerHUDWidget = CreateWidget<UUserWidget>(OwnerController, PlayerHUDWidgetClass);
	if (!PlayerHUDWidget)
	{
		return;
	}

	PlayerHUDWidget->AddToViewport(0);

	if (!PlayerHUDWidget->Implements<UACD_PlayerHUDInterface>())
	{
		UE_LOG(LogTemp, Warning, TEXT("AACD_PlayerHUD: WBP_PlayerHUD should implement ACD_PlayerHUDInterface."));
	}

	// Контроллер мог передать значения до создания виджета.
	ApplyInteractionText();
	ApplyToolNavigation();
}

void AACD_PlayerHUD::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (PlayerHUDWidget)
	{
		PlayerHUDWidget->RemoveFromParent();
		PlayerHUDWidget = nullptr;
	}

	Super::EndPlay(EndPlayReason);
}

void AACD_PlayerHUD::SetInteractionText(const FText& NewInteractionText)
{
	CachedInteractionText = NewInteractionText;
	ApplyInteractionText();
}

void AACD_PlayerHUD::SetToolNavigation(
	const FText& PreviousToolName,
	const FText& CurrentToolName,
	const FText& NextToolName,
	bool bCanNavigate)
{
	CachedPreviousToolName = PreviousToolName;
	CachedCurrentToolName = CurrentToolName;
	CachedNextToolName = NextToolName;
	bCachedCanNavigate = bCanNavigate;
	ApplyToolNavigation();
}

void AACD_PlayerHUD::ApplyInteractionText()
{
	if (PlayerHUDWidget && PlayerHUDWidget->Implements<UACD_PlayerHUDInterface>())
	{
		IACD_PlayerHUDInterface::Execute_SetInteractionText(PlayerHUDWidget, CachedInteractionText);
	}
}

void AACD_PlayerHUD::ApplyToolNavigation()
{
	if (PlayerHUDWidget && PlayerHUDWidget->Implements<UACD_PlayerHUDInterface>())
	{
		IACD_PlayerHUDInterface::Execute_SetToolNavigation(
			PlayerHUDWidget,
			CachedPreviousToolName,
			CachedCurrentToolName,
			CachedNextToolName,
			bCachedCanNavigate);
	}
}

