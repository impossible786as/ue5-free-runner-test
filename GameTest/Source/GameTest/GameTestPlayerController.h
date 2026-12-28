#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "GameTestPlayerController.generated.h"

UCLASS()
class GAMETEST_API AGameTestPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AGameTestPlayerController();

	virtual void SetupInputComponent() override;
	virtual void PlayerTick(float DeltaTime) override;

	// HUD state
	bool bJoystickActive = false;
	FVector2D JoystickOrigin = FVector2D::ZeroVector;
	FVector2D JoystickKnob = FVector2D::ZeroVector;

private:
	void TouchPressed(ETouchIndex::Type FingerIndex, FVector Location);
	void TouchMoved(ETouchIndex::Type FingerIndex, FVector Location);
	void TouchReleased(ETouchIndex::Type FingerIndex, FVector Location);

	int32 MoveFinger = -1;
	int32 LookFinger = -1;
	FVector2D LastLookPos = FVector2D::ZeroVector;
	FVector2D MoveVector = FVector2D::ZeroVector;
};
