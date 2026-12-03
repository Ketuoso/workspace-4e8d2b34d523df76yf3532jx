


#include "Core/Actor/PowerRouting/PR_PowerGrid.h"
#include "Core/Actor/PowerRouting/PR_PowerTile.h"
#include "Core/Actor/PressureProtocol/PP_AirlockDoor.h"


APR_PowerGrid::APR_PowerGrid()
{

	PrimaryActorTick.bCanEverTick = false;

}


void APR_PowerGrid::BeginPlay()
{
	Super::BeginPlay();
	
	if (!TileLayout.IsEmpty())
	{
		if (TileLayout.Num() == Rows * Columns)
		{
			for (int32 Row = 0; Row < Rows; Row++)
			{
				for (int32 Column = 0; Column < Columns; Column++)
				{
					FTransform ActorTransorm = FTransform::Identity;
					FVector SpawnLocation;
					SpawnLocation.Y = GetActorLocation().Y + (Row * Spacing) - (((Rows - 1) * Spacing) / 2);
					SpawnLocation.X = GetActorLocation().X + (Column * Spacing) - (((Columns - 1) * Spacing) / 2);
					SpawnLocation.Z = GetActorLocation().Z;
					ActorTransorm.SetLocation(SpawnLocation);
					APR_PowerTile* Tile = GetWorld()->SpawnActor<APR_PowerTile>(PowerTile, ActorTransorm);
					if (IsValid(Tile))
					{
						int32 Index = Column + (Row * Columns);
						PowerTiles.Add(Tile);
						Tile->SetSettingsTile(TileLayout[Index]);
						Tile->OnUpdateTilesStateDelegate.AddDynamic(this, &APR_PowerGrid::UpdateTilesState);

					}
				}
			}
		}
	}
	UpdateTilesState();

}

void APR_PowerGrid::UpdateConnections()
{

	int32 CurrentIndex = 0;
	
	APR_PowerTile* RightTile = nullptr;
	APR_PowerTile* LeftTile = nullptr;

	while (CurrentIndex < TilesToCheck.Num())
	{
		APR_PowerTile* CurrentTile = TilesToCheck[CurrentIndex];

		//Поиск тайла в основном массиве

		int32 TileIndex = PowerTiles.Find(CurrentTile);
		int32 TileRow = TileIndex / Columns;
		int32 TileColumn = TileIndex - (TileRow * Columns);

		if (CurrentTile->GetUpConnection()) // Проверка есть ли коннект у проверяемой плитки вверх
		{
			int32 UpRow = TileRow - 1;
			// Коннект есть
			if (UpRow >= 0) // Проверка есть ли в массиве еще строчка
			{
				// Строчка есть
				int32 Index = TileColumn + (UpRow * Columns); // Получить индекс этого тайла
				if (IsValid(PowerTiles[Index])) // Проверка на nullptr 
				{
					APR_PowerTile* Tile = PowerTiles[Index];
					// Тайл не nulptr 

					if (Tile->GetDownConnection()) // Проверка есть ли этого тайла коннект вниз
					{
						// Коннект вниз есть
						if (Tile->GetPowerState() != EPowerTileState::Powered)
						{
							Tile->SetPowerTile(EPowerTileState::Powered);
							if (Tile->GetTileType() == EPR_TileType::Receiver)
							{
								Door->SetDoorState(EDoorState::Opening);
							}
							TilesToCheck.Add(Tile);
						}
					}
				}
			}
		}

		if (CurrentTile->GetDownConnection()) // Проверка есть ли коннект у проверяемой плитки вниз
		{
			int32 DownRow = TileRow + 1;
			// Коннект есть
			if (DownRow < Rows) // Проверка есть ли в массиве еще строчка
			{
				// Строчка есть
				int32 Index = TileColumn + (DownRow * Columns); // Получить индекс этого тайла
				if (IsValid(PowerTiles[Index])) // Проверка на nullptr 
				{
					APR_PowerTile* Tile = PowerTiles[Index];
					// Тайл не nulptr 

					if (Tile->GetUpConnection()) // Проверка есть ли этого тайла коннект вверх
					{
						// Коннект верх есть
						if (Tile->GetPowerState() != EPowerTileState::Powered)
						{
							Tile->SetPowerTile(EPowerTileState::Powered);
							if (Tile->GetTileType() == EPR_TileType::Receiver)
							{
								Door->SetDoorState(EDoorState::Opening);
							}
							TilesToCheck.Add(Tile);
						}
					}
				}
			}
		}

		if (CurrentTile->GetLeftConnection()) // Проверка есть ли коннект у проверяемой плитки влево
		{
			int32 LeftColumn = TileColumn - 1;
			// Коннект есть
			if (LeftColumn >= 0) // Проверка есть ли в массиве еще строчка
			{
				// Строчка есть
				int32 Index = LeftColumn + (TileRow * Columns); // Получить индекс этого тайла
				if (IsValid(PowerTiles[Index])) // Проверка на nullptr 
				{
					APR_PowerTile* Tile = PowerTiles[Index];
					// Тайл не nulptr 

					if (Tile->GetRightConnection()) // Проверка есть ли этого тайла коннект вправо
					{
						// Коннект вправо есть
						if (Tile->GetPowerState() != EPowerTileState::Powered)
						{
							Tile->SetPowerTile(EPowerTileState::Powered);
							if (Tile->GetTileType() == EPR_TileType::Receiver)
							{
								Door->SetDoorState(EDoorState::Opening);
							}
							TilesToCheck.Add(Tile);
						}
					}
				}
			}
		}

		if (CurrentTile->GetRightConnection()) // Проверка есть ли коннект у проверяемой плитки вправо
		{
			int32 RightColumn = TileColumn + 1;
			// Коннект есть
			if (RightColumn < Columns) // Проверка есть ли в массиве еще строчка
			{
				// Строчка есть
				int32 Index = RightColumn + (TileRow * Columns); // Получить индекс этого тайла
				if (IsValid(PowerTiles[Index])) // Проверка на nullptr 
				{
					APR_PowerTile* Tile = PowerTiles[Index];
					// Тайл не nulptr 

					if (Tile->GetLeftConnection()) // Проверка есть ли этого тайла коннект влево
					{
						// Коннект влево есть
						if (Tile->GetPowerState() != EPowerTileState::Powered)
						{
							Tile->SetPowerTile(EPowerTileState::Powered);
							if (Tile->GetTileType() == EPR_TileType::Receiver)
							{
								Door->SetDoorState(EDoorState::Opening);
							}
							TilesToCheck.Add(Tile);
						}
					}
				}
			}
		}



		// Здесь проверяем соседей CurrentTile.
		// Новых подключённых соседей добавляем в TilesToCheck.

		CurrentIndex++;
	}
}

void APR_PowerGrid::UpdateTilesState()
{
	if (PowerTiles.Num() == Rows * Columns)
	{
		TilesToCheck.Empty();
		for (auto& Tile : PowerTiles)
		{
			Tile->SetPowerTile(EPowerTileState::Unpowered);
			if (Tile->GetTileType() == EPR_TileType::Emitter)
			{
				Tile->SetPowerTile(EPowerTileState::Powered);
				TilesToCheck.Add(Tile);
			}
			if (Tile->GetTileType() == EPR_TileType::Receiver)
			{
				Door->SetDoorState(EDoorState::Closing);
			}

		}
		UpdateConnections();
	}

}


