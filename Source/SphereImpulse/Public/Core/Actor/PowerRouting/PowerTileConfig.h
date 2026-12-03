

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "PowerTileConfig.generated.h"

UENUM()
enum class EPR_TileType
{
    None,
    Straight,
    Corner,
    Cross,
    TJunction,
    Emitter,
    Receiver
};

USTRUCT(BlueprintType)
struct FPR_TileVisualData
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    TObjectPtr<UStaticMesh> Mesh = nullptr;
};

/**
 * 
 */
UCLASS()
class SPHEREIMPULSE_API UPowerTileConfig : public UDataAsset
{
	GENERATED_BODY()

public:

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly) TMap<EPR_TileType, FPR_TileVisualData> TileVisuals;

    UStaticMesh* FindMeshByType(EPR_TileType InTileType);
};
