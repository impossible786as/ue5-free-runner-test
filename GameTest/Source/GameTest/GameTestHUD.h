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
	void DrawRing(const FVector2D& Center, float Radius, const FLinearColor& Color, float Thickness);
	void DrawCircleButton(const FVector2D& Center, float Radius, const FLinearColor& Color, const FString& Label);
	void DrawPanel(float X, float Y, float W, float H, const FLinearColor& Color);
	void DrawCenteredText(const FString& Text, float X, float Y, const FLinearColor& Color, bool bLarge);
	void DrawLobby(float W, float H);
	void DrawSettings(float W, float H);
	void DrawGameplay(float W, float H);
	void DrawDriving(float W, float H);
	void DrawSteeringWheel(const FVector2D& Center, float Radius, const FLinearColor& Color);
};
