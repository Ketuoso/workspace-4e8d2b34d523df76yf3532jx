// Ketuoso Games

#pragma once

#include "CoreMinimal.h"
#include "Components/Button.h"
#include "GameplayTagContainer.h"
#include "ACD_TagButton.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FACD_TagClicked, FGameplayTag);

UCLASS()
class STORAGECONDITIONS_API UACD_TagButton : public UButton
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadOnly, Category = "Report")
	FGameplayTag Tag;

	FACD_TagClicked OnTagClicked;

protected:
	virtual void NativeOnInitialized() override;

private:
	UFUNCTION()
	void HandleNativeClick();
};
