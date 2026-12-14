// Copyright Epic Games, Inc. All Rights Reserved.

#include "ControlWorkUECharacter.h"
#include "Engine/LocalPlayer.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/Controller.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputCoreTypes.h"
#include "MagicProjectile.h"
#include "ZombieCharacter.h"
#include "EnhancedInputSubsystems.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "CollisionShape.h"
#include "Engine/OverlapResult.h"
#include "ControlWorkUE.h"

AControlWorkUECharacter::AControlWorkUECharacter()
{
	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);
		
	// Don't rotate when the controller rotates. Let that just affect the camera.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// Configure character movement
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f);

	// Note: For faster iteration times these variables, and many more, can be tweaked in the Character Blueprint
	// instead of recompiling to adjust them
	GetCharacterMovement()->JumpZVelocity = 500.f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = 500.f;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;

	// Create a camera boom (pulls in towards the player if there is a collision)
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 400.0f;
	CameraBoom->bUsePawnControlRotation = true;

	// Create a follow camera
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	// Note: The skeletal mesh and anim blueprint references on the Mesh component (inherited from Character) 
	// are set in the derived blueprint asset named ThirdPersonCharacter (to avoid direct content references in C++)
}

void AControlWorkUECharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent)) {
		
		// Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);

		// Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AControlWorkUECharacter::Move);
		EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &AControlWorkUECharacter::Look);

		// Looking
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AControlWorkUECharacter::Look);
		if (FireballInputAction)
		{
			EnhancedInputComponent->BindAction(FireballInputAction, ETriggerEvent::Started, this, &AControlWorkUECharacter::CastFireball);
		}
		if (StunInputAction)
		{
			EnhancedInputComponent->BindAction(StunInputAction, ETriggerEvent::Started, this, &AControlWorkUECharacter::CastStun);
		}
	}
	PlayerInputComponent->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &AControlWorkUECharacter::CastFireballKey);
	PlayerInputComponent->BindKey(EKeys::RightMouseButton, IE_Pressed, this, &AControlWorkUECharacter::CastStunKey);
}

void AControlWorkUECharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	if (APlayerController* PC = Cast<APlayerController>(NewController))
	{
		if (ULocalPlayer* LocalPlayer = PC->GetLocalPlayer())
		{
			if (UEnhancedInputLocalPlayerSubsystem* Subsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
			{
				if (SpellMappingContext)
				{
					Subsystem->AddMappingContext(SpellMappingContext, 1);
				}
			}
		}
	}
}

void AControlWorkUECharacter::UnPossessed()
{
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (ULocalPlayer* LocalPlayer = PC->GetLocalPlayer())
		{
			if (UEnhancedInputLocalPlayerSubsystem* Subsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
			{
				if (SpellMappingContext)
				{
					Subsystem->RemoveMappingContext(SpellMappingContext);
				}
			}
		}
	}
	Super::UnPossessed();
}

void AControlWorkUECharacter::CastFireball(const FInputActionValue&)
{
	if (!GetController() || GetWorld()->GetTimeSeconds() < NextFireballTime)
	{
		return;
	}
	const FVector AimDirection = GetController()->GetControlRotation().Vector();
	const FVector SpawnLocation = GetActorLocation() + FVector(0, 0, 55.0f) + AimDirection * 125.0f;
	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.Instigator = this;
	UClass* ProjectileClass = FireballClass.Get();
	if (!ProjectileClass) ProjectileClass = AMagicProjectile::StaticClass();
	if (GetWorld()->SpawnActor<AMagicProjectile>(ProjectileClass, SpawnLocation, AimDirection.Rotation(), Params))
	{
		NextFireballTime = GetWorld()->GetTimeSeconds() + FireballCooldown;
	}
}

void AControlWorkUECharacter::CastFireballKey()
{
	CastFireball(FInputActionValue());
}

void AControlWorkUECharacter::CastStun(const FInputActionValue&)
{
	if (StunCastEffect)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, StunCastEffect, GetActorLocation());
	}
	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Query;
	Query.AddIgnoredActor(this);
	GetWorld()->OverlapMultiByObjectType(Overlaps, GetActorLocation(), FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(StunRadius), Query);
	TSet<AZombieCharacter*> Stunned;
	for (const FOverlapResult& Result : Overlaps)
	{
		if (AZombieCharacter* Zombie = Cast<AZombieCharacter>(Result.GetActor()))
		{
			if (!Stunned.Contains(Zombie))
			{
				Stunned.Add(Zombie);
				Zombie->Stun(StunDuration);
			}
		}
	}
}

void AControlWorkUECharacter::CastStunKey()
{
	CastStun(FInputActionValue());
}

void AControlWorkUECharacter::Move(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D MovementVector = Value.Get<FVector2D>();

	// route the input
	DoMove(MovementVector.X, MovementVector.Y);
}

void AControlWorkUECharacter::Look(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	// route the input
	DoLook(LookAxisVector.X, LookAxisVector.Y);
}

void AControlWorkUECharacter::DoMove(float Right, float Forward)
{
	if (GetController() != nullptr)
	{
		// find out which way is forward
		const FRotator Rotation = GetController()->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);

		// get forward vector
		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);

		// get right vector 
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		// add movement 
		AddMovementInput(ForwardDirection, Forward);
		AddMovementInput(RightDirection, Right);
	}
}

void AControlWorkUECharacter::DoLook(float Yaw, float Pitch)
{
	if (GetController() != nullptr)
	{
		// add yaw and pitch input to controller
		AddControllerYawInput(Yaw);
		AddControllerPitchInput(Pitch);
	}
}

void AControlWorkUECharacter::DoJumpStart()
{
	// signal the character to jump
	Jump();
}

void AControlWorkUECharacter::DoJumpEnd()
{
	// signal the character to stop jumping
	StopJumping();
}
