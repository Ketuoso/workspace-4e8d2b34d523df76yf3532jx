// Ketuoso Games

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ACD_ShiftSummaryWidget.generated.h"

class AACD_PlayerController;
class UButton;
class UTextBlock;

UCLASS()
class STORAGECONDITIONS_API UACD_ShiftSummaryWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeConstruct() override;

private:
	UPROPERTY(Transient) TObjectPtr<AACD_PlayerController> PC = nullptr;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> TitleText = nullptr;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> SubtitleText = nullptr;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> HeadlineText = nullptr;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> HeadlineValue = nullptr;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> DetailsText = nullptr;
	UPROPERTY(Transient) TObjectPtr<UButton> ContinueButton = nullptr;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> ContinueButtonText = nullptr;

	void BuildLayout();
	void PopulateSummary();
	UFUNCTION() void ContinueToNextShift();
};
