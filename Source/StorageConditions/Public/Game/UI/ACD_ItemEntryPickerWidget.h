// Ketuoso Games

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameplayTagContainer.h"
#include "ACD_ItemEntryPickerWidget.generated.h"

class UTexture2D;

USTRUCT()
struct FACD_PickerEntry
{
	GENERATED_BODY()

	UPROPERTY() FGameplayTag Tag;
	UPROPERTY() FText DisplayName;
	UPROPERTY() FText Description;
	UPROPERTY() TObjectPtr<UTexture2D> PreviewImage = nullptr;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FACD_PickerTagChosen, FGameplayTag);

UCLASS()
class STORAGECONDITIONS_API UACD_ItemEntryPickerWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void Configure(const FText& InTitle, const TArray<FACD_PickerEntry>& InEntries);
	FACD_PickerTagChosen OnTagChosen;

protected:
	virtual void NativeConstruct() override;

private:
	UPROPERTY(Transient) TArray<FACD_PickerEntry> Entries;
	FText PickerTitle;
	void BuildContent();
	UFUNCTION() void ClosePicker();
};
