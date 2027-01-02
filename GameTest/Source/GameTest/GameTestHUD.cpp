#include "GameTestHUD.h"
#include "GameTestPlayerController.h"
#include "GameTestCharacter.h"
#include "GameTestVehicle.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

void AGameTestHUD::DrawPanel(float X, float Y, float W, float H, const FLinearColor& Color)
{
	DrawRect(Color, X, Y, W, H);
}

void AGameTestHUD::DrawCenteredText(const FString& Text, float X, float Y,
	const FLinearColor& Color, bool bLarge)
{
	if (!GEngine || !Canvas) return;
	UFont* Font = bLarge ? GEngine->GetLargeFont() : GEngine->GetMediumFont();
	float TW = 0.f, TH = 0.f;
	Canvas->TextSize(Font, Text, TW, TH);
	DrawText(Text, Color, X - TW * 0.5f, Y - TH * 0.5f, Font);
}

void AGameTestHUD::DrawRing(const FVector2D& Center, float Radius,
	const FLinearColor& Color, float Thickness)
{
	const int32 Segments = 44;
	FVector2D Prev(Center.X + Radius, Center.Y);
	for (int32 i = 1; i <= Segments; ++i)
	{
		const float Angle = (float)i / Segments * 2.f * PI;
		const FVector2D Next(Center.X + FMath::Cos(Angle) * Radius,
			Center.Y + FMath::Sin(Angle) * Radius);
		DrawLine(Prev.X, Prev.Y, Next.X, Next.Y, Color, Thickness);
		Prev = Next;
	}
}

void AGameTestHUD::DrawCircleButton(const FVector2D& Center, float Radius,
	const FLinearColor& Color, const FString& Label)
{
	// Outline ring + fill capped at 15% alpha (non-overlapping rings).
	FLinearColor Fill = Color;
	Fill.A = FMath::Min(0.15f, Color.A * 0.15f);
	const float Step = FMath::Max(6.f, Radius * 0.22f);
	for (float R = Radius - Step * 0.5f; R > Step * 0.5f; R -= Step)
		DrawRing(Center, R, Fill, Step);
	FLinearColor Outline = Color;
	Outline.A = FMath::Max(0.75f, Color.A);
	DrawRing(Center, Radius, Outline, 3.f);
	if (!Label.IsEmpty())
		DrawCenteredText(Label, Center.X, Center.Y, FLinearColor::White, false);
}

void AGameTestHUD::DrawLobby(float W, float H)
{
	AGameTestPlayerController* PC = Cast<AGameTestPlayerController>(GetOwningPlayerController());
	// Premium dark vignette bands top/bottom over the 3D lobby scene
	DrawPanel(0, 0, W, H * 0.16f, FLinearColor(0.02f, 0.03f, 0.06f, 0.55f));
	DrawPanel(0, H * 0.84f, W, H * 0.16f, FLinearColor(0.02f, 0.03f, 0.06f, 0.65f));

	DrawCenteredText(TEXT("REGISTAN ROYALE"), W * 0.5f, H * 0.07f,
		FLinearColor(1.f, 0.82f, 0.35f), true);
	DrawCenteredText(TEXT("v1.4"), W * 0.5f, H * 0.125f, FLinearColor(1, 1, 1, 0.8f), false);

	// Settings gear top-right
	DrawCircleButton(FVector2D(W * 0.94f, H * 0.10f), H * 0.055f,
		FLinearColor(1, 1, 1, 0.9f), TEXT("SET"));

	// Golden PLAY button
	DrawPanel(W * 0.40f, H * 0.72f, W * 0.20f, H * 0.13f, FLinearColor(0.85f, 0.62f, 0.10f, 0.95f));
	DrawPanel(W * 0.40f, H * 0.72f, W * 0.20f, H * 0.02f, FLinearColor(1.f, 0.85f, 0.35f, 0.95f));
	DrawCenteredText(TEXT("PLAY"), W * 0.50f, H * 0.785f, FLinearColor(0.1f, 0.07f, 0.02f), true);

	// Bottom sections (no open guns in lobby per approved design)
	const TCHAR* Sections[4] = { TEXT("GARAGE"), TEXT("WEAPONS"), TEXT("INVENTORY"), TEXT("SEASON") };
	for (int32 i = 0; i < 4; ++i)
	{
		const float X = W * (0.06f + i * 0.16f);
		const bool bSel = PC && PC->LobbySection == Sections[i];
		DrawPanel(X, H * 0.88f, W * 0.14f, H * 0.09f,
			bSel ? FLinearColor(0.85f, 0.62f, 0.10f, 0.85f) : FLinearColor(0.08f, 0.10f, 0.14f, 0.85f));
		DrawCenteredText(Sections[i], X + W * 0.07f, H * 0.925f, FLinearColor::White, false);
	}
	if (PC && !PC->LobbySection.IsEmpty())
	{
		DrawCenteredText(PC->LobbySection + TEXT(" - COMING IN NEXT UPDATE"),
			W * 0.5f, H * 0.66f, FLinearColor(1, 1, 1, 0.9f), false);
	}
}

void AGameTestHUD::DrawSettings(float W, float H)
{
	AGameTestPlayerController* PC = Cast<AGameTestPlayerController>(GetOwningPlayerController());
	if (!PC) return;
	DrawPanel(0, 0, W, H, FLinearColor(0.02f, 0.03f, 0.06f, 0.92f));
	DrawCenteredText(TEXT("CONTROLS - DRAG BUTTONS TO YOUR PLACE"), W * 0.5f, H * 0.08f,
		FLinearColor(1.f, 0.82f, 0.35f), true);

	// Joystick preview
	DrawCircleButton(FVector2D(PC->JoystickPos.X * W, PC->JoystickPos.Y * H),
		PC->JoystickRadius * H, FLinearColor(1, 1, 1, 0.8f), TEXT("MOVE"));
	for (const FControlButton& B : PC->Buttons)
	{
		DrawCircleButton(FVector2D(B.Pos.X * W, B.Pos.Y * H), B.Radius * H, B.Color, B.Label);
	}

	DrawPanel(W * 0.04f, H * 0.04f, W * 0.10f, H * 0.09f, FLinearColor(0.08f, 0.10f, 0.14f, 0.9f));
	DrawCenteredText(TEXT("BACK"), W * 0.09f, H * 0.085f, FLinearColor::White, false);
	DrawPanel(W * 0.56f, H * 0.88f, W * 0.12f, H * 0.09f, FLinearColor(0.35f, 0.12f, 0.12f, 0.9f));
	DrawCenteredText(TEXT("RESET"), W * 0.62f, H * 0.925f, FLinearColor::White, false);
	DrawPanel(W * 0.72f, H * 0.88f, W * 0.12f, H * 0.09f, FLinearColor(0.85f, 0.62f, 0.10f, 0.95f));
	DrawCenteredText(TEXT("SAVE"), W * 0.78f, H * 0.925f, FLinearColor(0.1f, 0.07f, 0.02f), false);
}

void AGameTestHUD::DrawGameplay(float W, float H)
{
	AGameTestPlayerController* PC = Cast<AGameTestPlayerController>(GetOwningPlayerController());
	AGameTestCharacter* Char = PC ? Cast<AGameTestCharacter>(PC->GetPawn()) : nullptr;
	if (!PC || !Char) return;

	// Crosshair
	const float CX = W * 0.5f, CY = H * 0.5f;
	const FLinearColor White(1, 1, 1, 0.9f);
	if (Char->bADS && Char->WeaponIndex == 2)
	{
		// Sniper scope only: black outside circle, transparent center.
		const float R = H * 0.36f;
		const FLinearColor Black(0, 0, 0, 1.f);
		DrawPanel(0, 0, W, FMath::Max(0.f, CY - R), Black);
		DrawPanel(0, CY + R, W, FMath::Max(0.f, H - (CY + R)), Black);
		const float Strip = 6.f;
		for (float Y = CY - R; Y < CY + R; Y += Strip)
		{
			const float DY = (Y + Strip * 0.5f) - CY;
			const float Half = FMath::Sqrt(FMath::Max(0.f, R * R - DY * DY));
			DrawPanel(0, Y, FMath::Max(0.f, CX - Half), Strip, Black);
			DrawPanel(CX + Half, Y, FMath::Max(0.f, W - (CX + Half)), Strip, Black);
		}
		DrawRing(FVector2D(CX, CY), R, Black, 4.f);
		DrawLine(CX - R, CY, CX + R, CY, FLinearColor(0, 0, 0, 0.85f), 1.5f);
		DrawLine(CX, CY - R, CX, CY + R, FLinearColor(0, 0, 0, 0.85f), 1.5f);
	}
	else if (Char->bADS)
	{
		// Red dot / holo: no overlay, just a small reticle dot.
		DrawPanel(CX - 3, CY - 3, 6, 6, FLinearColor(1.f, 0.15f, 0.1f, 0.95f));
		DrawRing(FVector2D(CX, CY), 16.f, FLinearColor(1, 1, 1, 0.55f), 2.f);
	}
	DrawLine(CX - 22, CY, CX - 8, CY, White, 2.5f);
	DrawLine(CX + 8, CY, CX + 22, CY, White, 2.5f);
	DrawLine(CX, CY - 22, CX, CY - 8, White, 2.5f);
	DrawLine(CX, CY + 8, CX, CY + 22, White, 2.5f);

	// Minimap top-left with bot dots
	const float MapSize = H * 0.24f;
	DrawPanel(W * 0.02f, H * 0.03f, MapSize, MapSize, FLinearColor(0.05f, 0.10f, 0.06f, 0.75f));
	DrawCenteredText(TEXT("MAP"), W * 0.02f + MapSize * 0.5f, H * 0.03f + 14.f, White, false);
	TArray<AActor*> AllChars;
	UGameplayStatics::GetAllActorsOfClass(this, AGameTestCharacter::StaticClass(), AllChars);
	for (AActor* A : AllChars)
	{
		AGameTestCharacter* C = Cast<AGameTestCharacter>(A);
		if (!C || C->bDead || (C != Char && !C->bIsBot)) continue;
		const FVector Rel = C->GetActorLocation() - Char->GetActorLocation();
		const float MX = W * 0.02f + MapSize * 0.5f + FMath::Clamp(Rel.Y / 12000.f, -0.5f, 0.5f) * MapSize;
		const float MY = H * 0.03f + MapSize * 0.5f - FMath::Clamp(Rel.X / 12000.f, -0.5f, 0.5f) * MapSize;
		const FLinearColor Dot = (C == Char) ? FLinearColor(0.3f, 1.f, 0.3f) : FLinearColor(1.f, 0.3f, 0.3f);
		DrawPanel(MX - 3, MY - 3, 6, 6, Dot);
	}

	// Hit-direction indicator: red arc toward shooter
	if (Char->HitDirTimer > 0.f)
	{
		const float A = FMath::DegreesToRadians(Char->HitDirAngle - 90.f);
		const FVector2D P(CX + FMath::Cos(A) * H * 0.16f, CY + FMath::Sin(A) * H * 0.16f);
		const FLinearColor Red(1.f, 0.15f, 0.1f, FMath::Clamp(Char->HitDirTimer, 0.f, 1.f));
		for (int32 i = -3; i <= 3; ++i)
		{
			const float AA = A + i * 0.10f;
			DrawLine(CX + FMath::Cos(AA) * H * 0.145f, CY + FMath::Sin(AA) * H * 0.145f,
				CX + FMath::Cos(AA) * H * 0.175f, CY + FMath::Sin(AA) * H * 0.175f, Red, 5.f);
		}
		(void)P;
	}
	if (Char->ProtectionTimer > 0.f)
		DrawCenteredText(FString::Printf(TEXT("PROTECTED %.0f"), FMath::CeilToFloat(Char->ProtectionTimer)),
			CX, H * 0.16f, FLinearColor(0.4f, 1.f, 0.6f, 0.95f), false);

	// Health + ammo bottom-center
	const float BarW = W * 0.26f;
	DrawPanel(W * 0.37f, H * 0.93f, BarW, H * 0.025f, FLinearColor(0, 0, 0, 0.6f));
	const float HPFrac = FMath::Clamp(Char->Health / Char->MaxHealth, 0.f, 1.f);
	DrawPanel(W * 0.37f, H * 0.93f, BarW * HPFrac, H * 0.025f,
		HPFrac > 0.35f ? FLinearColor(0.25f, 0.9f, 0.35f, 0.95f) : FLinearColor(0.95f, 0.25f, 0.2f, 0.95f));
	const TCHAR* GunNames[3] = { TEXT("SHIKARI-X4"), TEXT("TOOFAN-47"), TEXT("BAAZ-98") };
	DrawCenteredText(FString::Printf(TEXT("%s   %d / 30%s"), GunNames[Char->WeaponIndex],
		Char->Ammo, Char->ReloadTimer > 0.f ? TEXT("  RELOADING") : TEXT("")),
		W * 0.5f, H * 0.895f, White, false);

	// Settings gear tiny top-right
	DrawCircleButton(FVector2D(W * 0.975f, H * 0.05f), H * 0.035f,
		FLinearColor(1, 1, 1, 0.7f), TEXT(""));

	// Custom buttons + joystick at saved layout positions
	for (const FControlButton& B : PC->Buttons)
	{
		FLinearColor C = B.Color;
		if (B.Id == TEXT("SCOPE") && Char->bADS) C = FLinearColor(1.f, 0.85f, 0.3f, 1.f);
		if (B.Id == TEXT("CROUCH") && Char->Stance == 1) C = FLinearColor(1.f, 0.85f, 0.3f, 1.f);
		if (B.Id == TEXT("PRONE") && Char->Stance == 2) C = FLinearColor(1.f, 0.85f, 0.3f, 1.f);
		DrawCircleButton(FVector2D(B.Pos.X * W, B.Pos.Y * H), B.Radius * H, C, B.Label);
	}
	const FVector2D JC(PC->JoystickPos.X * W, PC->JoystickPos.Y * H);
	DrawCircleButton(JC, PC->JoystickRadius * H, FLinearColor(1, 1, 1, 0.45f), TEXT(""));
	const FVector2D Knob = PC->bJoystickActive
		? FVector2D(PC->JoystickKnob.X * W, PC->JoystickKnob.Y * H) : JC;
	DrawCircleButton(Knob, PC->JoystickRadius * H * 0.45f, FLinearColor(1, 1, 1, 0.85f), TEXT("MOVE"));

	if (Char->bDead)
	{
		DrawPanel(0, 0, W, H, FLinearColor(0.4f, 0.02f, 0.02f, 0.45f));
		DrawCenteredText(TEXT("YOU DIED - RESPAWNING"), W * 0.5f, H * 0.45f,
			FLinearColor::White, true);
	}

	// Steering-wheel DRIVE prompt near vehicle
	if (PC->NearVehicle)
	{
		const FVector2D DC(W * 0.80f, H * 0.55f);
		DrawCircleButton(DC, H * 0.085f, FLinearColor(0.85f, 0.62f, 0.10f, 0.95f), TEXT(""));
		DrawSteeringWheel(DC, H * 0.055f, FLinearColor::White);
		DrawCenteredText(TEXT("DRIVE"), DC.X, DC.Y + H * 0.115f,
			FLinearColor(1.f, 0.82f, 0.35f), false);
		DrawCenteredText(PC->NearVehicle->VehicleName, DC.X, DC.Y - H * 0.115f,
			FLinearColor::White, false);
	}

	// Backpack / inventory panel
	if (PC->bInventoryOpen)
	{
		DrawPanel(W * 0.34f, H * 0.16f, W * 0.32f, H * 0.62f, FLinearColor(0.04f, 0.05f, 0.08f, 0.92f));
		DrawCenteredText(TEXT("BACKPACK"), W * 0.5f, H * 0.22f, FLinearColor(1.f, 0.82f, 0.35f), true);
		DrawCenteredText(TEXT("X"), W * 0.63f, H * 0.24f, White, true);
		for (int32 i = 0; i < 3; ++i)
		{
			const float Y = H * (0.34f + i * 0.13f);
			DrawPanel(W * 0.36f, Y, W * 0.28f, H * 0.11f,
				i == Char->WeaponIndex ? FLinearColor(0.85f, 0.62f, 0.10f, 0.9f)
					: FLinearColor(0.12f, 0.14f, 0.18f, 0.9f));
			DrawCenteredText(GunNames[i], W * 0.5f, Y + H * 0.055f, White, false);
		}
		DrawCenteredText(TEXT("TAP GUN TO EQUIP"), W * 0.5f, H * 0.74f, White, false);
	}
}

void AGameTestHUD::DrawSteeringWheel(const FVector2D& Center, float Radius,
	const FLinearColor& Color)
{
	DrawCircleButton(Center, Radius, Color, TEXT(""));
	DrawCircleButton(Center, Radius * 0.30f, Color, TEXT(""));
	// Spokes: left, right, down
	DrawLine(Center.X - Radius, Center.Y, Center.X - Radius * 0.3f, Center.Y, Color, 5.f);
	DrawLine(Center.X + Radius * 0.3f, Center.Y, Center.X + Radius, Center.Y, Color, 5.f);
	DrawLine(Center.X, Center.Y + Radius * 0.3f, Center.X, Center.Y + Radius, Color, 5.f);
}

void AGameTestHUD::DrawDriving(float W, float H)
{
	AGameTestPlayerController* PC = Cast<AGameTestPlayerController>(GetOwningPlayerController());
	if (!PC || !PC->DrivingVehicle) return;
	AGameTestVehicle* Veh = PC->DrivingVehicle;

	// Vehicle name + speed top-center
	DrawPanel(W * 0.38f, H * 0.03f, W * 0.24f, H * 0.11f, FLinearColor(0.02f, 0.03f, 0.06f, 0.65f));
	DrawCenteredText(Veh->VehicleName, W * 0.5f, H * 0.065f, FLinearColor(1.f, 0.82f, 0.35f), false);
	DrawCenteredText(FString::Printf(TEXT("%d KM/H"), FMath::RoundToInt(Veh->GetSpeedKmh())),
		W * 0.5f, H * 0.11f, FLinearColor::White, true);

	// Minimap stays
	const float MapSize = H * 0.24f;
	DrawPanel(W * 0.02f, H * 0.03f, MapSize, MapSize, FLinearColor(0.05f, 0.10f, 0.06f, 0.75f));
	DrawCenteredText(TEXT("MAP"), W * 0.02f + MapSize * 0.5f, H * 0.03f + 14.f, FLinearColor::White, false);

	// Vehicle buttons only (player controls fully replaced)
	for (const FControlButton& B : PC->VehicleButtons)
	{
		FLinearColor C = B.Color;
		if (PC->HeldVehicleButtons.Contains(B.Id)) C = FLinearColor(1.f, 0.85f, 0.3f, 1.f);
		if (B.Id == TEXT("HORN") && PC->HornFlashTimer > 0.f)
		{
			C = FLinearColor(1.f, 0.85f, 0.3f, 1.f);
			DrawCenteredText(TEXT("HORN!"), W * 0.5f, H * 0.30f,
				FLinearColor(1.f, 0.85f, 0.3f), true);
		}
		DrawCircleButton(FVector2D(B.Pos.X * W, B.Pos.Y * H), B.Radius * H, C, B.Label);
	}
	// Health stays visible while driving; bots can still damage the player.
	if (AGameTestCharacter* Char = Cast<AGameTestCharacter>(PC->GetPawn()))
	{
		const float BarW = W * 0.26f;
		DrawPanel(W * 0.37f, H * 0.93f, BarW, H * 0.025f, FLinearColor(0, 0, 0, 0.6f));
		const float HPFrac = FMath::Clamp(Char->Health / Char->MaxHealth, 0.f, 1.f);
		DrawPanel(W * 0.37f, H * 0.93f, BarW * HPFrac, H * 0.025f,
			HPFrac > 0.35f ? FLinearColor(0.25f, 0.9f, 0.35f, 0.95f) : FLinearColor(0.95f, 0.25f, 0.2f, 0.95f));
		if (Char->ProtectionTimer > 0.f)
			DrawCenteredText(FString::Printf(TEXT("PROTECTED %.0f"), FMath::CeilToFloat(Char->ProtectionTimer)),
				W * 0.5f, H * 0.16f, FLinearColor(0.4f, 1.f, 0.6f, 0.95f), false);
	}
	// Steering wheel visual between steer buttons, tilts with input
	const float Tilt = Veh->SteerInput * 0.5f;
	DrawSteeringWheel(FVector2D(W * 0.15f + Tilt * H * 0.02f, H * 0.80f),
		H * 0.055f, FLinearColor(1, 1, 1, 0.55f));
}

void AGameTestHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas) return;
	AGameTestPlayerController* PC = Cast<AGameTestPlayerController>(GetOwningPlayerController());
	if (!PC) return;
	const float W = Canvas->SizeX;
	const float H = Canvas->SizeY;
	if (PC->ScreenState == 0) DrawLobby(W, H);
	else if (PC->ScreenState == 1) DrawSettings(W, H);
	else if (PC->ScreenState == 3) DrawDriving(W, H);
	else DrawGameplay(W, H);
	// Debug screenshot button + toast (all screens)
	DrawCircleButton(FVector2D(W * 0.5f, H * 0.055f), H * 0.038f,
		FLinearColor(1.f, 0.85f, 0.3f, 0.95f), TEXT("CAM"));
	if (PC->ScreenshotToastTimer > 0.f)
		DrawCenteredText(TEXT("SCREENSHOT SAVED"), W * 0.5f, H * 0.13f,
			FLinearColor(0.4f, 1.f, 0.6f, 0.95f), false);
}
