// Ketuoso Games

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ACD_StorageRack.generated.h"

class AACD_ItemBase;
class USceneComponent;
class UStaticMeshComponent;

UCLASS(Blueprintable)
class STORAGECONDITIONS_API AACD_StorageRack : public AActor
{
	GENERATED_BODY()

public:

	AACD_StorageRack();

	UFUNCTION(BlueprintPure, Category = "Storage")
	int32 GetSlotCount() const { return FMath::Max(0, Rows) * FMath::Max(0, Columns); }

	UFUNCTION(BlueprintPure, Category = "Storage")
	bool IsSlotAvailable(int32 SlotIndex) const;

	UFUNCTION(BlueprintPure, Category = "Storage")
	TArray<int32> GetAvailableSlotIndices() const;

	UFUNCTION(BlueprintPure, Category = "Storage")
	FTransform GetSlotTransform(int32 SlotIndex) const;

	UFUNCTION(BlueprintCallable, Category = "Storage")
	bool PlaceItem(AACD_ItemBase* Item, int32 SlotIndex);

	UFUNCTION(BlueprintPure, Category = "Storage")
	FText GetRackDisplayName() const;

	UFUNCTION(BlueprintPure, Category = "Storage")
	TArray<AACD_ItemBase*> GetStoredItems() const;

	AACD_ItemBase* GetStoredItemInSlot(int32 SlotIndex) const;

	// Используется только после финального перерасчёта пятисменного цикла.
	UFUNCTION(BlueprintCallable, Category = "Storage")
	void ClearStoredItems();

protected:

	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components") TObjectPtr<USceneComponent> SceneRoot = nullptr;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components") TObjectPtr<UStaticMeshComponent> RackMesh = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Storage") FText RackDisplayName;
	UPROPERTY(EditAnywhere, Category = "Storage|Slots", meta = (ClampMin = "1")) int32 Rows = 2;
	UPROPERTY(EditAnywhere, Category = "Storage|Slots", meta = (ClampMin = "1")) int32 Columns = 3;

	// Слоты располагаются по локальной сетке X/Z на передней грани куба.
	UPROPERTY(EditAnywhere, Category = "Storage|Slots") FVector FirstSlotOffset = FVector(-65.0, -35.0, -45.0);
	UPROPERTY(EditAnywhere, Category = "Storage|Slots") FVector SlotSpacing = FVector(65.0, 0.0, 80.0);
	UPROPERTY(EditAnywhere, Category = "Storage|Slots") FRotator ItemRotation = FRotator::ZeroRotator;

private:

	UPROPERTY(Transient)
	TArray<TObjectPtr<AACD_ItemBase>> SlotOccupants;
};
