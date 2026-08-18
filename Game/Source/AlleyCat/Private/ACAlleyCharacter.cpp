#include "ACAlleyCharacter.h"

#include "ACAnchorActor.h"
#include "ACCollarComponent.h"
#include "ACCorneredComponent.h"
#include "ACMomentumComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"

AACAlleyCharacter::AACAlleyCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	// A cat. Small capsule, high speed, high air control.
	GetCapsuleComponent()->InitCapsuleSize(22.f, 34.f);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bOrientRotationToMovement = true;
	Move->RotationRate = FRotator(0.f, 720.f, 0.f);
	Move->MaxWalkSpeed = 780.f;
	Move->MaxAcceleration = 3200.f;
	Move->BrakingDecelerationWalking = 2600.f;
	Move->JumpZVelocity = 620.f;
	Move->AirControl = 0.85f;              // feline precision in the air
	Move->GravityScale = 1.65f;            // snappy, not floaty
	Move->SetWalkableFloorAngle(54.f);     // cats take steeper ground

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = BaseCameraDistance;
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 9.f;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;
	FollowCamera->FieldOfView = BaseFov;

	Momentum = CreateDefaultSubobject<UACMomentumComponent>(TEXT("Momentum"));
	Cornered = CreateDefaultSubobject<UACCorneredComponent>(TEXT("Cornered"));
	Collar   = CreateDefaultSubobject<UACCollarComponent>(TEXT("Collar"));
}

void AACAlleyCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (APlayerController* PC = Cast<APlayerController>(Controller))
	{
		if (auto* Subsystem = ULocalPlayer::GetSubsystem<
			UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			if (DefaultMappingContext)
			{
				Subsystem->AddMappingContext(DefaultMappingContext, 0);
			}
		}
	}

	RefreshAnchorsFromWorld();
	CurrentCameraScale = 1.f;
}

void AACAlleyCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UpdateAnchorQuery();
	UpdateCameraFromMomentum(DeltaTime);

	if (bClinging)
	{
		ClingTime += DeltaTime;
		Momentum->NotifyCling(DeltaTime);
	}
}

void AACAlleyCharacter::RefreshAnchorsFromWorld()
{
	TArray<AActor*> Found;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AACAnchorActor::StaticClass(), Found);

	std::vector<ac::Anchor> Anchors;
	Anchors.reserve(Found.Num());
	for (AActor* A : Found)
	{
		const AACAnchorActor* Anchor = Cast<AACAnchorActor>(A);
		if (!Anchor) continue;

		ac::Anchor Core;
		const FVector Loc = Anchor->GetActorLocation();
		Core.pos = ac::Vec3(Loc.X, Loc.Y, Loc.Z);
		Core.surface = static_cast<ac::ESurface>(FMath::Min<uint8>(
			static_cast<uint8>(Anchor->Surface),
			static_cast<uint8>(ac::ESurface::_Count) - 1));
		Core.squeeze_gap = Anchor->bIsSqueezeGap;
		Core.occluded = Anchor->bOccluded;
		Core.id = TCHAR_TO_UTF8(*Anchor->GetName());
		Anchors.push_back(std::move(Core));
	}
	TraversalCore.SetAnchors(std::move(Anchors));
}

void AACAlleyCharacter::UpdateAnchorQuery()
{
	const FVector Loc = GetActorLocation();
	const FVector Fwd = GetActorForwardVector();

	ac::AnchorQueryParams Params;
	Params.reach = AnchorReach;
	Params.forward_cone_degrees = AnchorConeDegrees;

	const ac::AnchorResult Result = TraversalCore.Query(
		ac::Vec3(Loc.X, Loc.Y, Loc.Z), ac::Vec3(Fwd.X, Fwd.Y, Fwd.Z), Params);

	bAnchorInReach = Result.found;

	// Feed the Cornered evaluator. These four booleans are the entire door to
	// combat in the game.
	if (Cornered)
	{
		Cornered->bAnchorInReach = bAnchorInReach;
		Cornered->bSqueezeExitOpen =
			TraversalCore.SqueezeExitOpen(ac::Vec3(Loc.X, Loc.Y, Loc.Z), Params);
	}
}

void AACAlleyCharacter::UpdateCameraFromMomentum(float DeltaTime)
{
	if (!Momentum || !CameraBoom || !FollowCamera) return;

	// Cornered overrides everything: the camera crowds in until it is
	// uncomfortable to watch.
	float TargetScale = Momentum->GetCameraDistanceScale();
	float TargetFov = BaseFov + Momentum->GetFovBonusDegrees();

	if (Cornered && Cornered->IsCornered())
	{
		const float Crowd = Cornered->GetCameraCrowdIn();
		TargetScale = FMath::Lerp(TargetScale, 0.42f, Crowd);
		TargetFov = FMath::Lerp(TargetFov, BaseFov - 14.f, Crowd);
	}

	CurrentCameraScale = FMath::FInterpTo(CurrentCameraScale, TargetScale,
		DeltaTime, Momentum->CameraInterpSpeed);

	CameraBoom->TargetArmLength = BaseCameraDistance * CurrentCameraScale;
	FollowCamera->FieldOfView = FMath::FInterpTo(FollowCamera->FieldOfView,
		TargetFov, DeltaTime, 4.f);
}

void AACAlleyCharacter::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);
	if (Momentum) Momentum->NotifyGrounded();
}

float AACAlleyCharacter::TakeDamage(float Damage, FDamageEvent const& DamageEvent,
	AController* EventInstigator, AActor* DamageCauser)
{
	// GDD B: "Cats do not take fall damage; they take time, which in a chase
	// is the same currency." Falling is never a health event.
	if (DamageEvent.DamageTypeClass &&
		DamageEvent.DamageTypeClass->IsChildOf(UDamageType_Fall::StaticClass()))
	{
		return 0.f;
	}
	return Super::TakeDamage(Damage, DamageEvent, EventInstigator, DamageCauser);
}

// ---------------------------------------------------------------- input

void AACAlleyCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!Input) return;

	if (MoveAction)
		Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AACAlleyCharacter::InputMove);
	if (LookAction)
		Input->BindAction(LookAction, ETriggerEvent::Triggered, this, &AACAlleyCharacter::InputLook);
	if (TraverseAction)
	{
		Input->BindAction(TraverseAction, ETriggerEvent::Started, this, &AACAlleyCharacter::InputTraverse);
		Input->BindAction(TraverseAction, ETriggerEvent::Completed, this, &AACAlleyCharacter::InputTraverseReleased);
	}
	if (ClingAction)
	{
		Input->BindAction(ClingAction, ETriggerEvent::Started, this, &AACAlleyCharacter::InputCling);
		Input->BindAction(ClingAction, ETriggerEvent::Completed, this, &AACAlleyCharacter::InputClingReleased);
	}
	if (ReadAction)
		Input->BindAction(ReadAction, ETriggerEvent::Started, this, &AACAlleyCharacter::InputRead);
	if (SqueezeAction)
		Input->BindAction(SqueezeAction, ETriggerEvent::Started, this, &AACAlleyCharacter::InputSqueeze);

	// NOTE: there is deliberately no attack binding here. Violence is reached
	// only through TraverseAction while Cornered is active. See GDD C.
}

void AACAlleyCharacter::InputMove(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	if (!Controller) return;

	const FRotator Yaw(0, Controller->GetControlRotation().Yaw, 0);
	const FVector Forward = FRotationMatrix(Yaw).GetUnitAxis(EAxis::X);
	const FVector Right = FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y);

	AddMovementInput(Forward, Axis.Y);
	AddMovementInput(Right, Axis.X);
}

void AACAlleyCharacter::InputLook(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	AddControllerYawInput(Axis.X);
	AddControllerPitchInput(Axis.Y);
}

void AACAlleyCharacter::InputTraverse()
{
	// THE REMAP. This one button is the whole moveset, and while Cornered it
	// becomes the defensive verb. The player is never given a separate attack.
	if (Cornered && Cornered->IsCornered())
	{
		Cornered->TryDefensiveAction(EACDefensiveAction::Strike);
		return;
	}

	const FVector Loc = GetActorLocation();
	const FVector Fwd = GetActorForwardVector();

	ac::AnchorQueryParams Params;
	Params.reach = AnchorReach;
	Params.forward_cone_degrees = AnchorConeDegrees;

	const ac::AnchorResult Result = TraversalCore.Query(
		ac::Vec3(Loc.X, Loc.Y, Loc.Z), ac::Vec3(Fwd.X, Fwd.Y, Fwd.Z), Params);

	if (Result.found)
	{
		// Anchor Leap: generous assist toward the solved anchor.
		const FVector Target(Result.anchor.pos.x, Result.anchor.pos.y, Result.anchor.pos.z);
		const FVector Delta = Target - Loc;
		const float Time = FMath::Max(0.28f, Delta.Size() / 1400.f);
		const float Gravity = GetCharacterMovement()->GetGravityZ();

		FVector Launch = Delta / Time;
		Launch.Z = (Delta.Z - 0.5f * Gravity * Time * Time) / Time;

		LaunchCharacter(Launch, true, true);
		Momentum->NotifyAirborne();
		Momentum->NotifyAnchorTaken(static_cast<uint8>(Result.anchor.surface));
	}
	else
	{
		// No anchor in reach. A plain jump -- and the Cornered check is armed.
		Jump();
		Momentum->NotifyAirborne();
	}
}

void AACAlleyCharacter::InputTraverseReleased()
{
	StopJumping();
}

void AACAlleyCharacter::InputCling()
{
	bClinging = true;
	ClingTime = 0.f;
	GetCharacterMovement()->StopMovementImmediately();
}

void AACAlleyCharacter::InputClingReleased()
{
	bClinging = false;
	ClingTime = 0.f;
}

void AACAlleyCharacter::InputRead()
{
	// The investigation verb. Costs all Momentum: knowing requires standing
	// still, and standing still is how you get caught.
	if (Momentum) Momentum->NotifyRead();
}

void AACAlleyCharacter::InputSqueeze()
{
	// Traversal through gaps no dog can follow -- the core asymmetry between
	// Alley and every threat in the game.
	const FVector Loc = GetActorLocation();
	ac::AnchorQueryParams Params;
	Params.reach = AnchorReach;
	if (TraversalCore.SqueezeExitOpen(ac::Vec3(Loc.X, Loc.Y, Loc.Z), Params))
	{
		Momentum->NotifyAnchorTaken(static_cast<uint8>(ac::ESurface::Brick));
	}
}

void AACAlleyCharacter::InputDrop()
{
	Momentum->NotifyAirborne();
}
