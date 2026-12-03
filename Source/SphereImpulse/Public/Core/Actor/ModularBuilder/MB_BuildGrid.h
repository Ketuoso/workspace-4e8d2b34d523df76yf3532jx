// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MB_BuildGrid.generated.h"

UCLASS()
class SPHEREIMPULSE_API AMB_BuildGrid : public AActor
{
	GENERATED_BODY()
	
public:	

	AMB_BuildGrid();

protected:

	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, Category = "Grid") int32 Rows = 10;
	UPROPERTY(EditAnywhere, Category = "Grid") int32 Columns = 10;
	UPROPERTY(EditAnywhere, Category = "Grid") int32 CellSize = 100; 
	UPROPERTY(EditAnywhere, Category = "Grid") int32 GridHeight = 0;

public:	

	virtual void Tick(float DeltaTime) override;

};
