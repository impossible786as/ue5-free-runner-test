#include "GameTestGameMode.h"
#include "GameTestCharacter.h"
#include "GameTestPlayerController.h"
#include "GameTestHUD.h"
#include "GameTestVehicle.h"
#include "Engine/World.h"

AGameTestGameMode::AGameTestGameMode()
{
	DefaultPawnClass = AGameTestCharacter::StaticClass();
	PlayerControllerClass = AGameTestPlayerController::StaticClass();
	HUDClass = AGameTestHUD::StaticClass();
}

void AGameTestGameMode::BeginPlay()
{
	Super::BeginPlay();
	UWorld* World = GetWorld();
	if (!World) return;

	// Female shalwar-kameez character standing in the lobby beside the player
	if (AGameTestCharacter* Female = World->SpawnActor<AGameTestCharacter>(
		FVector(60, -260, 95), FRotator(0, 180, 0)))
	{
		Female->bIsBot = false;
		Female->BuildFemaleLook();
		Female->SetActorTickEnabled(false);
		Female->SetActorEnableCollision(false);
	}

	// Drivable vehicles near spawn (approved designs)
	struct FVehSpawn { int32 Type; FVector Loc; };
	const FVehSpawn VehSpawns[3] = {
		{ 0, FVector(700, -500, 58) },
		{ 1, FVector(500, 350, 36) },
		{ 2, FVector(-650, -550, 58) }
	};
	for (const FVehSpawn& VS : VehSpawns)
	{
		if (AGameTestVehicle* Veh = World->SpawnActor<AGameTestVehicle>(VS.Loc, FRotator::ZeroRotator))
		{
			Veh->SetupVehicle(VS.Type);
		}
	}

	// Trained bots roaming the village, different shirt colors
	const FLinearColor Shirts[7] = {
		FLinearColor(0.55f, 0.12f, 0.12f), FLinearColor(0.12f, 0.25f, 0.55f),
		FLinearColor(0.15f, 0.45f, 0.20f), FLinearColor(0.60f, 0.45f, 0.10f),
		FLinearColor(0.35f, 0.15f, 0.45f), FLinearColor(0.10f, 0.45f, 0.50f),
		FLinearColor(0.45f, 0.25f, 0.10f)
	};
	// All bot spawns >=90m from spawn plaza
	const FVector Spawns[7] = {
		FVector(9500, 3500, 95), FVector(-9800, 4200, 95), FVector(10200, -5200, 95),
		FVector(-4200, -9800, 95), FVector(2800, -10200, 95), FVector(-3200, 10100, 95),
		FVector(10800, 7200, 95)
	};
	for (int32 i = 0; i < 7; ++i)
	{
		if (AGameTestCharacter* Bot = World->SpawnActor<AGameTestCharacter>(
			Spawns[i], FRotator(0, i * 50.f, 0)))
		{
			Bot->bIsBot = true;
			Bot->SetShirtColor(Shirts[i]);
			Bot->SetWeapon(i % 3);
		}
	}
}
