#include "GameTestHUD.h"
#include "GameTestPlayerController.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"

void AGameTestHUD::DrawCircleButton(const FVector2D& Center, float Radius,
	const FLinearColor& Color, const FString& Label)
{
	const int32 Segments = 40;
	FVector2D Prev(Center.X + Radius, Center.Y);
	for (int32 i = 1; i <= Segments; ++i)
	{
		const float Angle = (float)i / Segments * 2.f * PI;
		const FVector2D Next(Center.X + FMath::Cos(Angle) * Radius,
			Center.Y + FMath::Sin(Angle) * Radius);
		DrawLine(Prev.X, Prev.Y, Next.X, Next.Y, Color, 3.f);
		Prev = Next;
	}
	if (GEngine && Canvas)
	{
		UFont* Font = GEngine->GetMediumFont();
		float TW = 0.f, TH = 0.f;
		Canvas->TextSize(Font, Label, TW, TH);
		DrawText(Label, FLinearColor::White, Center.X - TW * 0.5f, Center.Y - TH * 0.5f, Font);
	}
}

void AGameTestHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas) return;
	const float W = Canvas->SizeX;
	const float H = Canvas->SizeY;

	// Crosshair
	const float CX = W * 0.5f, CY = H * 0.5f;
	const FLinearColor White(1.f, 1.f, 1.f, 0.9f);
	DrawLine(CX - 22, CY, CX - 8, CY, White, 2.5f);
	DrawLine(CX + 8, CY, CX + 22, CY, White, 2.5f);
	DrawLine(CX, CY - 22, CX, CY - 8, White, 2.5f);
	DrawLine(CX, CY + 8, CX, CY + 22, White, 2.5f);

	// Buttons (must match PlayerController touch zones)
	DrawCircleButton(FVector2D(W * 0.88f, H * 0.74f), H * 0.11f,
		FLinearColor(1.f, 0.35f, 0.2f, 0.9f), TEXT("FIRE"));
	DrawCircleButton(FVector2D(W * 0.76f, H * 0.86f), H * 0.09f,
		FLinearColor(0.3f, 0.8f, 1.f, 0.9f), TEXT("JUMP"));

	// Joystick
	AGameTestPlayerController* PC = Cast<AGameTestPlayerController>(GetOwningPlayerController());
	if (PC && PC->bJoystickActive)
	{
		DrawCircleButton(PC->JoystickOrigin, H * 0.16f,
			FLinearColor(1.f, 1.f, 1.f, 0.45f), TEXT(""));
		DrawCircleButton(PC->JoystickKnob, H * 0.07f,
			FLinearColor(1.f, 1.f, 1.f, 0.85f), TEXT(""));
	}
	else
	{
		DrawCircleButton(FVector2D(W * 0.14f, H * 0.78f), H * 0.16f,
			FLinearColor(1.f, 1.f, 1.f, 0.35f), TEXT("MOVE"));
	}
}
