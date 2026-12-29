#include "GameTestPlayerController.h"
#include "GameTestCharacter.h"
#include "Engine/Engine.h"
#include "GameFramework/Pawn.h"
#include "Camera/PlayerCameraManager.h"

AGameTestPlayerController::AGameTestPlayerController()
{
	bShowMouseCursor = false;
}

void AGameTestPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	InputComponent->BindTouch(IE_Pressed, this, &AGameTestPlayerController::TouchPressed);
	InputComponent->BindTouch(IE_Repeat, this, &AGameTestPlayerController::TouchMoved);
	InputComponent->BindTouch(IE_Released, this, &AGameTestPlayerController::TouchReleased);
}

static void ScreenSize(const APlayerController* PC, float& W, float& H)
{
	int32 X = 1920, Y = 1080;
	PC->GetViewportSize(X, Y);
	W = FMath::Max(1, X);
	H = FMath::Max(1, Y);
}

void AGameTestPlayerController::TouchPressed(ETouchIndex::Type FingerIndex, FVector Location)
{
	float W, H;
	ScreenSize(this, W, H);
	const FVector2D Pos(Location.X, Location.Y);
	const int32 Finger = (int32)FingerIndex;

	// Buttons bottom-right: FIRE (big) and JUMP
	const FVector2D FireCenter(W * 0.88f, H * 0.74f);
	const FVector2D JumpCenter(W * 0.76f, H * 0.86f);
	if (FVector2D::Distance(Pos, FireCenter) < H * 0.11f)
	{
		if (AGameTestCharacter* Char = Cast<AGameTestCharacter>(GetPawn())) Char->Fire();
		return;
	}
	if (FVector2D::Distance(Pos, JumpCenter) < H * 0.09f)
	{
		if (AGameTestCharacter* Char = Cast<AGameTestCharacter>(GetPawn())) Char->StartJump();
		return;
	}

	if (Pos.X < W * 0.45f && MoveFinger == -1)
	{
		MoveFinger = Finger;
		bJoystickActive = true;
		JoystickOrigin = Pos;
		JoystickKnob = Pos;
		MoveVector = FVector2D::ZeroVector;
	}
	else if (LookFinger == -1)
	{
		LookFinger = Finger;
		LastLookPos = Pos;
	}
}

void AGameTestPlayerController::TouchMoved(ETouchIndex::Type FingerIndex, FVector Location)
{
	float W, H;
	ScreenSize(this, W, H);
	const FVector2D Pos(Location.X, Location.Y);
	const int32 Finger = (int32)FingerIndex;

	if (Finger == MoveFinger)
	{
		const float Radius = H * 0.16f;
		FVector2D Delta = Pos - JoystickOrigin;
		if (Delta.Size() > Radius) Delta = Delta.GetSafeNormal() * Radius;
		JoystickKnob = JoystickOrigin + Delta;
		MoveVector = FVector2D(Delta.X / Radius, -Delta.Y / Radius); // x=right, y=forward
	}
	else if (Finger == LookFinger)
	{
		const FVector2D Delta = Pos - LastLookPos;
		LastLookPos = Pos;
		AddYawInput(Delta.X * 0.35f);
		AddPitchInput(-Delta.Y * 0.35f);
	}
}

void AGameTestPlayerController::TouchReleased(ETouchIndex::Type FingerIndex, FVector Location)
{
	const int32 Finger = (int32)FingerIndex;
	if (Finger == MoveFinger)
	{
		MoveFinger = -1;
		bJoystickActive = false;
		MoveVector = FVector2D::ZeroVector;
	}
	if (Finger == LookFinger)
	{
		LookFinger = -1;
	}
}

void AGameTestPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	// Clamp camera pitch so dragging cannot flip the camera under the ground.
	if (PlayerCameraManager)
	{
		PlayerCameraManager->ViewPitchMin = -60.0f;
		PlayerCameraManager->ViewPitchMax = 60.0f;
	}
	{
		FRotator Rot = GetControlRotation();
		const float ClampedPitch = FMath::Clamp(FRotator::NormalizeAxis(Rot.Pitch), -60.0f, 60.0f);
		if (!FMath::IsNearlyEqual(ClampedPitch, Rot.Pitch))
		{
			Rot.Pitch = ClampedPitch;
			SetControlRotation(Rot);
		}
	}
	if (MoveFinger != -1)
	{
		if (AGameTestCharacter* Char = Cast<AGameTestCharacter>(GetPawn()))
		{
			Char->MoveForward(MoveVector.Y);
			Char->MoveRight(MoveVector.X);
		}
	}
}
