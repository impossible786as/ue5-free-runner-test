#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameTestGameMode.generated.h"

UCLASS()
class GAMETEST_API AGameTestGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AGameTestGameMode();
	virtual void BeginPlay() override;
};
