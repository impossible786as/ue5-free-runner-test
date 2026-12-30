#include "GameTestPlayerController.h"
#include "GameTestCharacter.h"
#include "GameTestVehicle.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/Engine.h"
#include "Misc/ConfigCacheIni.h"
#include "Camera/PlayerCameraManager.h"
#include "UnrealClient.h"
#include "Misc/Paths.h"
#include "Misc/DateTime.h"
#include "HAL/FileManager.h"

static const TCHAR* LayoutSection = TEXT("GameTestControls");

AGameTestPlayerController::AGameTestPlayerController()
{
	bShowMouseCursor = false;
	ResetLayout();
	VehicleButtons.Add({ TEXT("LEFT"), TEXT("<"), FVector2D(0.08f, 0.80f), 0.068f, FLinearColor(1,1,1,0.95f) });
	VehicleButtons.Add({ TEXT("RIGHT"), TEXT(">"), FVector2D(0.22f, 0.80f), 0.068f, FLinearColor(1,1,1,0.95f) });
	VehicleButtons.Add({ TEXT("HORN"), TEXT("HORN"), FVector2D(0.15f, 0.60f), 0.052f, FLinearColor(1.f,0.85f,0.3f,0.95f) });
	VehicleButtons.Add({ TEXT("BRAKE"), TEXT("BRAKE"), FVector2D(0.74f, 0.84f), 0.068f, FLinearColor(1.f,0.35f,0.2f,0.95f) });
	VehicleButtons.Add({ TEXT("REV"), TEXT("REV"), FVector2D(0.86f, 0.84f), 0.060f, FLinearColor(0.4f,0.9f,1.f,0.95f) });
	VehicleButtons.Add({ TEXT("GAS"), TEXT("GAS"), FVector2D(0.94f, 0.62f), 0.076f, FLinearColor(0.3f,1.f,0.4f,0.95f) });
	VehicleButtons.Add({ TEXT("EXIT"), TEXT("EXIT"), FVector2D(0.94f, 0.16f), 0.052f, FLinearColor(1,1,1,0.95f) });
}

void AGameTestPlayerController::ResetLayout()
{
	Buttons.Reset();
	Buttons.Add({ TEXT("FIRE"), TEXT("FIRE"), FVector2D(0.88f, 0.72f), 0.085f, FLinearColor(1.f, 0.35f, 0.2f, 0.95f) });
	Buttons.Add({ TEXT("SCOPE"), TEXT("SCOPE"), FVector2D(0.88f, 0.46f), 0.060f, FLinearColor(0.4f, 0.9f, 1.f, 0.95f) });
	Buttons.Add({ TEXT("JUMP"), TEXT("JUMP"), FVector2D(0.75f, 0.86f), 0.064f, FLinearColor(0.3f, 0.8f, 1.f, 0.95f) });
	Buttons.Add({ TEXT("CROUCH"), TEXT("CROUCH"), FVector2D(0.63f, 0.86f), 0.056f, FLinearColor(0.6f, 1.f, 0.6f, 0.95f) });
	Buttons.Add({ TEXT("PRONE"), TEXT("PRONE"), FVector2D(0.52f, 0.86f), 0.056f, FLinearColor(1.f, 0.85f, 0.4f, 0.95f) });
	Buttons.Add({ TEXT("BACKPACK"), TEXT("BAG"), FVector2D(0.94f, 0.16f), 0.052f, FLinearColor(1.f, 1.f, 1.f, 0.95f) });
	JoystickPos = FVector2D(0.14f, 0.78f);
	JoystickRadius = 0.125f;
}

FControlButton* AGameTestPlayerController::FindButton(const FString& Id)
{
	for (FControlButton& B : Buttons)
	{
		if (B.Id == Id) return &B;
	}
	return nullptr;
}

void AGameTestPlayerController::LoadLayout()
{
	if (!GConfig) return;
	for (FControlButton& B : Buttons)
	{
		float X = B.Pos.X, Y = B.Pos.Y;
		GConfig->GetFloat(LayoutSection, *(B.Id + TEXT("_X")), X, GGameIni);
		GConfig->GetFloat(LayoutSection, *(B.Id + TEXT("_Y")), Y, GGameIni);
		B.Pos = FVector2D(FMath::Clamp(X, 0.03f, 0.97f), FMath::Clamp(Y, 0.05f, 0.95f));
	}
	float JX = JoystickPos.X, JY = JoystickPos.Y;
	GConfig->GetFloat(LayoutSection, TEXT("JOYSTICK_X"), JX, GGameIni);
	GConfig->GetFloat(LayoutSection, TEXT("JOYSTICK_Y"), JY, GGameIni);
	JoystickPos = FVector2D(FMath::Clamp(JX, 0.03f, 0.97f), FMath::Clamp(JY, 0.05f, 0.95f));
}

void AGameTestPlayerController::SaveLayout()
{
	if (!GConfig) return;
	for (const FControlButton& B : Buttons)
	{
		GConfig->SetFloat(LayoutSection, *(B.Id + TEXT("_X")), B.Pos.X, GGameIni);
		GConfig->SetFloat(LayoutSection, *(B.Id + TEXT("_Y")), B.Pos.Y, GGameIni);
	}
	GConfig->SetFloat(LayoutSection, TEXT("JOYSTICK_X"), JoystickPos.X, GGameIni);
	GConfig->SetFloat(LayoutSection, TEXT("JOYSTICK_Y"), JoystickPos.Y, GGameIni);
	GConfig->Flush(false, GGameIni);
}

void AGameTestPlayerController::BeginPlay()
{
	Super::BeginPlay();
	LoadLayout();
	// Kill the default UE virtual joysticks: they overlapped FIRE.
	SetVirtualJoystickVisibility(false);
	ActivateTouchInterface(nullptr);
	ScreenState = 0; // lobby first
	// Face the character for the lobby camera
	SetControlRotation(FRotator(-6.f, 180.f, 0.f));
}

void AGameTestPlayerController::StartGame()
{
	ScreenState = 2;
	bInventoryOpen = false;
	if (AGameTestCharacter* Char = Cast<AGameTestCharacter>(GetPawn()))
		Char->ProtectionTimer = 5.f; // 5s grace after Play
	SetControlRotation(FRotator(-10.f, 0.f, 0.f));
}

void AGameTestPlayerController::RequestDebugScreenshot()
{
	// Evidence capture: saved under app Saved/Screenshots (Android external
	// files dir, visible in file manager / gallery scanners).
	const FString Dir = FPaths::ConvertRelativePathToFull(
		FPaths::ProjectSavedDir() / TEXT("Screenshots"));
	IFileManager::Get().MakeDirectory(*Dir, true);
	ScreenshotPath = Dir / FString::Printf(TEXT("GameTest_%s.png"),
		*FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S")));
	FScreenshotRequest::RequestScreenshot(ScreenshotPath, false, false);
	ScreenshotToastTimer = 3.5f;
	UE_LOG(LogTemp, Log, TEXT("SCREENSHOT_SAVED %s"), *ScreenshotPath);
}

void AGameTestPlayerController::UpdateNearVehicle()
{
	NearVehicle = nullptr;
	AGameTestCharacter* Char = Cast<AGameTestCharacter>(GetPawn());
	if (!Char || ScreenState != 2) return;
	TArray<AActor*> Vehs;
	UGameplayStatics::GetAllActorsOfClass(this, AGameTestVehicle::StaticClass(), Vehs);
	float Best = 450.f;
	for (AActor* A : Vehs)
	{
		const float D = FVector::Dist2D(Char->GetActorLocation(), A->GetActorLocation());
		if (D < Best) { Best = D; NearVehicle = Cast<AGameTestVehicle>(A); }
	}
}

void AGameTestPlayerController::EnterVehicle(AGameTestVehicle* Veh)
{
	AGameTestCharacter* Char = Cast<AGameTestCharacter>(GetPawn());
	if (!Veh || !Char || Char->bDead) return;
	DrivingVehicle = Veh;
	Veh->bOccupied = true;
	Veh->ThrottleInput = 0.f; Veh->SteerInput = 0.f; Veh->bBrakeInput = false;
	Char->SetActorHiddenInGame(true);
	Char->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Char->GetCharacterMovement()->SetMovementMode(MOVE_None);
	Char->SetADS(false);
	bInventoryOpen = false;
	MoveFinger = -1; FireFinger = -1; LookFinger = -1;
	bJoystickActive = false;
	SetControlRotation(FRotator(-14.f, Veh->GetActorRotation().Yaw, 0.f));
	SetViewTargetWithBlend(Veh, 0.35f);
	ScreenState = 3;
}

void AGameTestPlayerController::ExitVehicle()
{
	AGameTestCharacter* Char = Cast<AGameTestCharacter>(GetPawn());
	if (!DrivingVehicle || !Char) { ScreenState = 2; return; }
	AGameTestVehicle* Veh = DrivingVehicle;
	Veh->bOccupied = false;
	Veh->ThrottleInput = 0.f; Veh->SteerInput = 0.f; Veh->bBrakeInput = false;
	DrivingVehicle = nullptr;
	HeldVehicleButtons.Reset();
	VehicleFingerButtons.Reset();
	const FVector Side = Veh->GetActorLocation()
		+ Veh->GetActorRightVector() * -260.f + FVector(0, 0, 60.f);
	Char->SetActorLocation(Side, false, nullptr, ETeleportType::TeleportPhysics);
	Char->SetActorRotation(FRotator(0.f, Veh->GetActorRotation().Yaw, 0.f));
	Char->SetActorHiddenInGame(false);
	Char->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Char->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	SetControlRotation(FRotator(-10.f, Veh->GetActorRotation().Yaw, 0.f));
	SetViewTargetWithBlend(Char, 0.35f);
	ScreenState = 2;
}

void AGameTestPlayerController::OnButtonPressed(const FString& Id)
{
	AGameTestCharacter* Char = Cast<AGameTestCharacter>(GetPawn());
	if (!Char) return;
	if (Id == TEXT("JUMP")) Char->StartJump();
	else if (Id == TEXT("SCOPE")) Char->SetADS(!Char->bADS);
	else if (Id == TEXT("CROUCH")) Char->SetStance(Char->Stance == 1 ? 0 : 1);
	else if (Id == TEXT("PRONE")) Char->SetStance(Char->Stance == 2 ? 0 : 2);
	else if (Id == TEXT("BACKPACK")) bInventoryOpen = !bInventoryOpen;
}

static bool InRect(const FVector2D& P, float X, float Y, float W, float H)
{
	return P.X >= X && P.X <= X + W && P.Y >= Y && P.Y <= Y + H;
}

void AGameTestPlayerController::HandleTouch(int32 Finger, const FVector2D& Pos,
	bool bPressed, bool bReleased, float W, float H)
{
	const FVector2D N(Pos.X / W, Pos.Y / H); // normalized
	// Debug screenshot button (all screens, top-center)
	if (bPressed && FVector2D::Distance(Pos, FVector2D(W * 0.5f, H * 0.055f)) < H * 0.045f)
	{
		RequestDebugScreenshot();
		return;
	}

	if (ScreenState == 0) // Lobby
	{
		if (!bPressed) return;
		// Settings gear top-right
		if (FVector2D::Distance(Pos, FVector2D(W * 0.94f, H * 0.10f)) < H * 0.075f)
		{
			SettingsReturnState = 0;
			ScreenState = 1;
			return;
		}
		// PLAY golden button
		if (InRect(Pos, W * 0.40f, H * 0.72f, W * 0.20f, H * 0.13f))
		{
			StartGame();
			return;
		}
		// Bottom sections: Garage / Weapons / Inventory / Season
		const TCHAR* Sections[4] = { TEXT("GARAGE"), TEXT("WEAPONS"), TEXT("INVENTORY"), TEXT("SEASON") };
		for (int32 i = 0; i < 4; ++i)
		{
			if (InRect(Pos, W * (0.06f + i * 0.16f), H * 0.88f, W * 0.14f, H * 0.09f))
			{
				LobbySection = Sections[i];
				return;
			}
		}
		return;
	}

	if (ScreenState == 1) // Settings: drag controls to customize
	{
		if (bPressed)
		{
			// SAVE / RESET / BACK
			if (InRect(Pos, W * 0.72f, H * 0.88f, W * 0.12f, H * 0.09f))
			{
				SaveLayout();
				ScreenState = SettingsReturnState;
				return;
			}
			if (InRect(Pos, W * 0.56f, H * 0.88f, W * 0.12f, H * 0.09f))
			{
				ResetLayout();
				return;
			}
			if (InRect(Pos, W * 0.04f, H * 0.04f, W * 0.10f, H * 0.09f))
			{
				LoadLayout(); // discard unsaved drags
				ScreenState = SettingsReturnState;
				return;
			}
			// Pick a control to drag
			DragButtonIndex = -1;
			for (int32 i = 0; i < Buttons.Num(); ++i)
			{
				const FVector2D C(Buttons[i].Pos.X * W, Buttons[i].Pos.Y * H);
				if (FVector2D::Distance(Pos, C) < Buttons[i].Radius * H * 1.3f)
				{
					DragButtonIndex = i;
					return;
				}
			}
			const FVector2D JC(JoystickPos.X * W, JoystickPos.Y * H);
			if (FVector2D::Distance(Pos, JC) < JoystickRadius * H * 1.2f)
			{
				DragButtonIndex = -2;
			}
			return;
		}
		if (bReleased)
		{
			DragButtonIndex = -1;
			return;
		}
		// Dragging
		const FVector2D Clamped(FMath::Clamp(N.X, 0.03f, 0.97f), FMath::Clamp(N.Y, 0.05f, 0.95f));
		if (DragButtonIndex >= 0 && DragButtonIndex < Buttons.Num())
		{
			Buttons[DragButtonIndex].Pos = Clamped;
		}
		else if (DragButtonIndex == -2)
		{
			JoystickPos = Clamped;
		}
		return;
	}

	if (ScreenState == 3) // Driving: vehicle controls replace player controls
	{
		if (bPressed)
		{
			for (const FControlButton& B : VehicleButtons)
			{
				const FVector2D C(B.Pos.X * W, B.Pos.Y * H);
				if (FVector2D::Distance(Pos, C) < B.Radius * H)
				{
					if (B.Id == TEXT("EXIT")) { ExitVehicle(); return; }
					VehicleFingerButtons.Add(Finger, B.Id);
					HeldVehicleButtons.Add(B.Id);
					if (B.Id == TEXT("HORN"))
					{
						HornFlashTimer = 0.6f;
						UE_LOG(LogTemp, Log, TEXT("HORN"));
					}
					return;
				}
			}
			if (LookFinger == -1) { LookFinger = Finger; PrevTouchPos[Finger] = Pos; }
			return;
		}
		if (bReleased)
		{
			if (FString* Id = VehicleFingerButtons.Find(Finger))
			{
				HeldVehicleButtons.Remove(*Id);
				VehicleFingerButtons.Remove(Finger);
			}
			if (Finger == LookFinger) LookFinger = -1;
			return;
		}
		if (Finger == LookFinger)
		{
			const FVector2D Delta = Pos - PrevTouchPos[Finger];
			PrevTouchPos[Finger] = Pos;
			AddYawInput(Delta.X * 0.32f);
			AddPitchInput(-Delta.Y * 0.32f);
		}
		return;
	}

	// Gameplay
	if (bPressed)
	{
		// Settings gear (small, top-right corner above backpack zone edge)
		if (FVector2D::Distance(Pos, FVector2D(W * 0.975f, H * 0.05f)) < H * 0.05f)
		{
			SettingsReturnState = 2;
			ScreenState = 1;
			MoveFinger = -1; FireFinger = -1; LookFinger = -1;
			bJoystickActive = false;
			return;
		}
		if (bInventoryOpen)
		{
			// Weapon rows
			AGameTestCharacter* Char = Cast<AGameTestCharacter>(GetPawn());
			for (int32 i = 0; i < 3; ++i)
			{
				if (InRect(Pos, W * 0.36f, H * (0.34f + i * 0.13f), W * 0.28f, H * 0.11f))
				{
					if (Char) Char->SetWeapon(i);
					bInventoryOpen = false;
					return;
				}
			}
			if (InRect(Pos, W * 0.60f, H * 0.20f, W * 0.06f, H * 0.08f))
			{
				bInventoryOpen = false;
				return;
			}
			return;
		}
		// Steering-wheel DRIVE button when near a vehicle
		if (NearVehicle && FVector2D::Distance(Pos, FVector2D(W * 0.80f, H * 0.55f)) < H * 0.085f)
		{
			EnterVehicle(NearVehicle);
			return;
		}
		// Buttons first: they always win over look/joystick drags.
		for (const FControlButton& B : Buttons)
		{
			const FVector2D C(B.Pos.X * W, B.Pos.Y * H);
			if (FVector2D::Distance(Pos, C) < B.Radius * H)
			{
				if (B.Id == TEXT("FIRE"))
				{
					FireFinger = Finger;
					FireCooldown = 0.f;
				}
				else
				{
					OnButtonPressed(B.Id);
				}
				return;
			}
		}
		// Joystick: fixed base, generous grab area around it
		const FVector2D JC(JoystickPos.X * W, JoystickPos.Y * H);
		if (MoveFinger == -1 && FVector2D::Distance(Pos, JC) < JoystickRadius * H * 1.6f)
		{
			MoveFinger = Finger;
			bJoystickActive = true;
			JoystickKnob = JoystickPos;
			MoveVector = FVector2D::ZeroVector;
			return;
		}
		// Look drag: anywhere else
		if (LookFinger == -1)
		{
			LookFinger = Finger;
			PrevTouchPos[Finger] = Pos;
		}
		return;
	}

	if (bReleased)
	{
		if (Finger == MoveFinger)
		{
			MoveFinger = -1;
			bJoystickActive = false;
			MoveVector = FVector2D::ZeroVector;
		}
		if (Finger == LookFinger) LookFinger = -1;
		if (Finger == FireFinger) FireFinger = -1;
		return;
	}

	// Moved / held
	if (Finger == MoveFinger)
	{
		const FVector2D JC(JoystickPos.X * W, JoystickPos.Y * H);
		const float Radius = JoystickRadius * H;
		FVector2D Delta = Pos - JC;
		if (Delta.Size() > Radius) Delta = Delta.GetSafeNormal() * Radius;
		JoystickKnob = FVector2D((JC.X + Delta.X) / W, (JC.Y + Delta.Y) / H);
		MoveVector = FVector2D(Delta.X / Radius, -Delta.Y / Radius);
		if (MoveVector.Size() < 0.12f) MoveVector = FVector2D::ZeroVector;
	}
	else if (Finger == LookFinger)
	{
		const FVector2D Delta = Pos - PrevTouchPos[Finger];
		PrevTouchPos[Finger] = Pos;
		AddYawInput(Delta.X * 0.32f);
		AddPitchInput(-Delta.Y * 0.32f);
	}
}

void AGameTestPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);

	int32 VX = 1920, VY = 1080;
	GetViewportSize(VX, VY);
	const float W = FMath::Max(1, VX);
	const float H = FMath::Max(1, VY);

	// Poll all touches; derive press/release transitions ourselves.
	for (int32 Finger = 0; Finger < 10; ++Finger)
	{
		float TX = 0.f, TY = 0.f;
		bool bDown = false;
		GetInputTouchState((ETouchIndex::Type)Finger, TX, TY, bDown);
		const FVector2D Pos(TX, TY);
		if (bDown && !bPrevTouch[Finger])
		{
			HandleTouch(Finger, Pos, true, false, W, H);
		}
		else if (!bDown && bPrevTouch[Finger])
		{
			HandleTouch(Finger, Pos, false, true, W, H);
		}
		else if (bDown)
		{
			HandleTouch(Finger, Pos, false, false, W, H);
		}
		bPrevTouch[Finger] = bDown;
		if (Finger != LookFinger) PrevTouchPos[Finger] = Pos;
	}

	// Camera pitch clamp: never flip under ground
	if (PlayerCameraManager)
	{
		PlayerCameraManager->ViewPitchMin = -60.f;
		PlayerCameraManager->ViewPitchMax = 60.f;
	}
	{
		FRotator Rot = GetControlRotation();
		const float Clamped = FMath::Clamp(FRotator::NormalizeAxis(Rot.Pitch), -60.f, 60.f);
		if (!FMath::IsNearlyEqual(Clamped, Rot.Pitch))
		{
			Rot.Pitch = Clamped;
			SetControlRotation(Rot);
		}
	}

	HornFlashTimer = FMath::Max(0.f, HornFlashTimer - DeltaTime);
	ScreenshotToastTimer = FMath::Max(0.f, ScreenshotToastTimer - DeltaTime);
	if (ScreenState == 3 && DrivingVehicle)
	{
		DrivingVehicle->ThrottleInput =
			(HeldVehicleButtons.Contains(TEXT("GAS")) ? 1.f : 0.f)
			- (HeldVehicleButtons.Contains(TEXT("REV")) ? 1.f : 0.f);
		DrivingVehicle->SteerInput =
			(HeldVehicleButtons.Contains(TEXT("RIGHT")) ? 1.f : 0.f)
			- (HeldVehicleButtons.Contains(TEXT("LEFT")) ? 1.f : 0.f);
		DrivingVehicle->bBrakeInput = HeldVehicleButtons.Contains(TEXT("BRAKE"));
		// Keep hidden character with vehicle (bots/damage stay consistent)
		if (AGameTestCharacter* Char = Cast<AGameTestCharacter>(GetPawn()))
		{
			Char->SetActorLocation(DrivingVehicle->GetActorLocation() + FVector(0, 0, 40.f),
				false, nullptr, ETeleportType::TeleportPhysics);
			if (Char->bDead) { ExitVehicle(); }
		}
		return;
	}
	if (ScreenState != 2) return;
	UpdateNearVehicle();

	AGameTestCharacter* Char = Cast<AGameTestCharacter>(GetPawn());
	if (!Char) return;

	if (Char->bDead)
	{
		RespawnTimer += DeltaTime;
		if (RespawnTimer > 3.f)
		{
			RespawnTimer = 0.f;
			// Safe respawn: candidate farthest from any bot (+5s protection in RespawnAt)
			const FVector Cands[5] = { FVector::ZeroVector, FVector(1800,1800,0),
				FVector(-1800,1800,0), FVector(1800,-1800,0), FVector(-1800,-1800,0) };
			TArray<AActor*> All;
			UGameplayStatics::GetAllActorsOfClass(this, AGameTestCharacter::StaticClass(), All);
			FVector Best = FVector::ZeroVector; float BestScore = -1.f;
			for (const FVector& Cand : Cands)
			{
				float MinD = 1e9f;
				for (AActor* A : All)
				{
					AGameTestCharacter* C = Cast<AGameTestCharacter>(A);
					if (C && C->bIsBot && !C->bDead)
						MinD = FMath::Min(MinD, (float)FVector::Dist2D(Cand, C->GetActorLocation()));
				}
				if (MinD > BestScore) { BestScore = MinD; Best = Cand; }
			}
			Char->RespawnAt(Best);
		}
		return;
	}

	if (MoveFinger != -1 && !bInventoryOpen)
	{
		Char->MoveForward(MoveVector.Y);
		Char->MoveRight(MoveVector.X);
	}

	// Hold-to-fire with per-weapon rate
	if (FireFinger != -1 && !bInventoryOpen)
	{
		FireCooldown -= DeltaTime;
		if (FireCooldown <= 0.f)
		{
			Char->Fire();
			FireCooldown = (Char->WeaponIndex == 2) ? 1.1f : 0.13f;
		}
	}
}
