

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/Actor/PowerRouting/PowerTileConfig.h"
#include "PR_PowerGrid.generated.h"
 
class APR_PowerTile;
class APP_AirlockDoor;

UCLASS()
class SPHEREIMPULSE_API APR_PowerGrid : public AActor
{
	GENERATED_BODY()
	
public:	

	APR_PowerGrid();

protected:

	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<EPR_TileType> TileLayout;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TSubclassOf<APR_PowerTile> PowerTile;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<APP_AirlockDoor> Door;

	TArray<APR_PowerTile*> PowerTiles;

private:

	UPROPERTY(EditAnywhere, Category = "Storage") int32 Rows = 5;
	UPROPERTY(EditAnywhere, Category = "Storage") int32 Columns = 5;
	UPROPERTY(EditAnywhere, Category = "Storage") int32 Spacing = 100; // Обьект + расстояние между обьектам
	UPROPERTY(EditAnywhere, Category = "Storage") float Offset = 50.f; // Обьек /2 необходимо чтобы точки были по центру ячейки

	void UpdateConnections();

	UFUNCTION() void UpdateTilesState();

	TArray<APR_PowerTile*> TilesToCheck;
};
