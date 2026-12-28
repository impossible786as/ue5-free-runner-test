#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "GameTestHUD.generated.h"

UCLASS()
class GAMETEST_API AGameTestHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	void DrawCircleButton(const FVector2D& Center, float Radius, const FLinearColor& Color, const FString& Label);
};
