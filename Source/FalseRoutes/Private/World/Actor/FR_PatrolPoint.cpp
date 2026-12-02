


#include "World/Actor/FR_PatrolPoint.h"


AFR_PatrolPoint::AFR_PatrolPoint()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
}


void AFR_PatrolPoint::BeginPlay()
{
	Super::BeginPlay();
	
}



