// Ketuoso Games

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ACD_PlayerHUD.generated.h"

/**
 * Нативный родитель для WBP_PlayerHUD.
 * Визуальная часть и ссылки на WBP_InteractionWidget остаются в Blueprint.
 */
UCLASS(Blueprintable)
class STORAGECONDITIONS_API UACD_PlayerHUD : public UUserWidget
{
	GENERATED_BODY()

public:

	// Передать текст в WBP_InteractionWidget. Пустой текст должен скрывать виджет.
	UFUNCTION(BlueprintImplementableEvent, Category = "HUD")
	void OnInteractionTextChanged(const FText& NewInteractionText);

	// Обновить подписи предыдущего/следующего инструмента и видимость контейнера навигации.
	UFUNCTION(BlueprintImplementableEvent, Category = "HUD")
	void OnToolNavigationChanged(
		const FText& PreviousToolName,
		const FText& CurrentToolName,
		const FText& NextToolName,
		bool bCanNavigate);
};
