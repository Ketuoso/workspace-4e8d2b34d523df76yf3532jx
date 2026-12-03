// Fill out your copyright notice in the Description page of Project Settings.


#include "Core/Actor/PowerRouting/PowerTileConfig.h"

UStaticMesh* UPowerTileConfig::FindMeshByType(EPR_TileType InTileType)
{
    FPR_TileVisualData* TileVisual = TileVisuals.Find(InTileType);
    if (!TileVisual) return nullptr;
    if (!IsValid(TileVisual->Mesh)) return nullptr;
    return TileVisual->Mesh;

}
