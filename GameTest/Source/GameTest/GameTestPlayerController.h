#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "GameTestPlayerController.generated.h"

class AGameTestVehicle;

// One customizable on-screen control. Pos is normalized (0..1 of screen),
// Radius is a fraction of screen height.
struct FControlButton
{
	FString Id;
	FString Label;
	FVector2D Pos;
	float Radius;
	FLinearColor Color;
};

UCLASS()
class GAMETEST_API AGameTestPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AGameTestPlayerController();

	virtual void BeginPlay() override;
	virtual void PlayerTick(float DeltaTime) override;

	// Screen state: 0 lobby, 1 settings/controls, 2 gameplay, 3 driving
	int32 ScreenState = 0;
	int32 SettingsReturnState = 0; // screen to return to after settings
	float ScreenshotToastTimer = 0.f;
	FString ScreenshotPath;
	bool bInventoryOpen = false;
	FString LobbySection; // last tapped lobby section, shown by HUD

	// Customizable layout (shared with HUD)
	TArray<FControlButton> Buttons; // FIRE SCOPE JUMP CROUCH PRONE BACKPACK
	FVector2D JoystickPos = FVector2D(0.14f, 0.78f);
	float JoystickRadius = 0.16f;

	// Live joystick visual state for HUD
	bool bJoystickActive = false;
	FVector2D JoystickKnob = FVector2D::ZeroVector; // normalized

	// Driving state (shared with HUD)
	AGameTestVehicle* NearVehicle = nullptr;
	AGameTestVehicle* DrivingVehicle = nullptr;
	TArray<FControlButton> VehicleButtons; // GAS REV LEFT RIGHT BRAKE HORN EXIT
	TSet<FString> HeldVehicleButtons;
	float HornFlashTimer = 0.f;

	void LoadLayout();
	void SaveLayout();
	void ResetLayout();
	FControlButton* FindButton(const FString& Id);

private:
	void HandleTouch(int32 Finger, const FVector2D& Pos, bool bPressed, bool bReleased, float W, float H);
	void OnButtonPressed(const FString& Id);
	void StartGame();
	void RequestDebugScreenshot();
	void EnterVehicle(AGameTestVehicle* Veh);
	void ExitVehicle();
	void UpdateNearVehicle();

	bool bPrevTouch[10] = {};
	FVector2D PrevTouchPos[10];
	int32 MoveFinger = -1;
	int32 LookFinger = -1;
	int32 FireFinger = -1;
	TMap<int32, FString> VehicleFingerButtons;
	int32 DragButtonIndex = -1; // settings drag: index into Buttons, -2 = joystick
	FVector2D MoveVector = FVector2D::ZeroVector;
	float FireCooldown = 0.f;
	float RespawnTimer = 0.f;
};
