// Copyright Epic Games, Inc. All Rights Reserved.

#include "PROJECT_VEILCharacter.h"
#include "Engine/LocalPlayer.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/Controller.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "PROJECT_VEIL.h"
#include "TargetingComponent.h"
#include "AbilitySystemComponent.h"
#include "Abilities/GameplayAbility.h"
#include "VeilGameplayTags.h"
#include "TimeDilationComponent.h"
#include "ExecutionCameraComponent.h"

APROJECT_VEILCharacter::APROJECT_VEILCharacter()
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
	
	TargetingComponent = CreateDefaultSubobject<UTargetingComponent>(TEXT("TargetingComponent"));
	
	AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	
	TimeDilationComponent = CreateDefaultSubobject<UTimeDilationComponent>(TEXT("TimeDilationComponent"));
	
	ExecutionCamera = CreateDefaultSubobject<UExecutionCameraComponent>(TEXT("ExecutionCamera"));
	ExecutionCamera->SetupAttachment(RootComponent);
	
	MovementBlockedTags.AddTag(VeilTags::State_Executing);
	LookBlockedTags.AddTag(VeilTags::State_Executing);
	
	// Note: The skeletal mesh and anim blueprint references on the Mesh component (inherited from Character) 
	// are set in the derived blueprint asset named ThirdPersonCharacter (to avoid direct content references in C++)
}

void APROJECT_VEILCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent)) {
		
		// FocusMarkAction
		EnhancedInputComponent->BindAction(FocusMarkAction, ETriggerEvent::Started, this, &APROJECT_VEILCharacter::OnFocusMarkInput);
		
		EnhancedInputComponent->BindAction(FocusExecuteAction, ETriggerEvent::Started, this, &APROJECT_VEILCharacter::OnFocusExecuteInput);
		
		// Focus
		EnhancedInputComponent->BindAction(FocusAction, ETriggerEvent::Started, this, &APROJECT_VEILCharacter::OnFocusInput);
	
		// Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &APROJECT_VEILCharacter::DoJumpStart);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this,&APROJECT_VEILCharacter::DoJumpEnd);

		// Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &APROJECT_VEILCharacter::Move);
		EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &APROJECT_VEILCharacter::Look);

		// Looking
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &APROJECT_VEILCharacter::Look);
		


	}
	else
	{
		UE_LOG(LogPROJECT_VEIL, Error, TEXT("'%s' Failed to find an Enhanced Input component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}

void APROJECT_VEILCharacter::Move(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D MovementVector = Value.Get<FVector2D>();

	// route the input
	DoMove(MovementVector.X, MovementVector.Y);
}

void APROJECT_VEILCharacter::Look(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	// route the input
	DoLook(LookAxisVector.X, LookAxisVector.Y);
}

void APROJECT_VEILCharacter::DoMove(float Right, float Forward)
{
	if (IsMovementBlocked())
	{
		return;
	}
		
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

void APROJECT_VEILCharacter::DoLook(float Yaw, float Pitch)
{
	if (IsLookBlocked())
	{
		return;
	}
	if (GetController() != nullptr)
	{
		// add yaw and pitch input to controller
		AddControllerYawInput(Yaw);
		AddControllerPitchInput(Pitch);
	}
}

void APROJECT_VEILCharacter::DoJumpStart()
{
	if (IsMovementBlocked())
	{
		return;
	}
	// signal the character to jump
	Jump();
}

void APROJECT_VEILCharacter::DoJumpEnd()
{
	// signal the character to stop jumping
	StopJumping();
}

void APROJECT_VEILCharacter::OnFocusInput()
{
	if (!AbilitySystemComponent)
	{
		return;
	}
	FGameplayTagContainer FocusAbilityTags;
	FocusAbilityTags.AddTag(VeilTags::Ability_Focus);
	
	if (AbilitySystemComponent->HasMatchingGameplayTag(VeilTags::State_Focus))
	{
		AbilitySystemComponent->CancelAbilities(&FocusAbilityTags);
	}
	else
	{
		const bool bActivated = AbilitySystemComponent->TryActivateAbilitiesByTag(FocusAbilityTags);
		if (!bActivated)
		{
			UE_LOG(LogPROJECT_VEIL, Log, TEXT("Focus activation failed"));
		}
	}
	
}

void APROJECT_VEILCharacter::OnFocusMarkInput()
{
	SendGameplayEventToSelf(VeilTags::Event_Focus_Mark);
}

void APROJECT_VEILCharacter::OnFocusExecuteInput()
{
	SendGameplayEventToSelf(VeilTags::Event_Focus_Execute);
}

void APROJECT_VEILCharacter::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	// Before BeginPlay: ExecutionCamera's initial sync in its BeginPlay needs this reference
	if (ExecutionCamera)
	{
		ExecutionCamera->SetGameplayCamera(FollowCamera);
	}
}

void APROJECT_VEILCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->InitAbilityActorInfo(this ,this);
		GrantStartupAbilities();
	}
}

UAbilitySystemComponent* APROJECT_VEILCharacter::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void APROJECT_VEILCharacter::SendGameplayEventToSelf(FGameplayTag EventTag)
{
	if (!AbilitySystemComponent)
	{
		return;
	}
	FGameplayEventData Payload;
	Payload.EventTag = EventTag;
	Payload.Instigator = this;
	AbilitySystemComponent->HandleGameplayEvent(Payload.EventTag, &Payload);
}

bool APROJECT_VEILCharacter::IsMovementBlocked() const
{
	return HasAnyOwnedTag(MovementBlockedTags);
}

bool APROJECT_VEILCharacter::IsLookBlocked() const
{
	return HasAnyOwnedTag(LookBlockedTags);
}

bool APROJECT_VEILCharacter::HasAnyOwnedTag(const FGameplayTagContainer& TagsToCheck) const
{
	return AbilitySystemComponent && AbilitySystemComponent->HasAnyMatchingGameplayTags(TagsToCheck);
}

void APROJECT_VEILCharacter::GrantStartupAbilities()
{
	if (!AbilitySystemComponent || !HasAuthority() || bStartupAbilitiesGranted)
	{
		return;
	}
	
	for (const TSubclassOf<UGameplayAbility>& AbilityClass : StartupAbilities)
	{
		if (!AbilityClass)
		{
			continue;
		}
		FGameplayAbilitySpec Spec(AbilityClass, 1, INDEX_NONE, this);
		
		AbilitySystemComponent->GiveAbility(Spec);
		UE_LOG(LogPROJECT_VEIL, Log, TEXT("Granted: %s"), *GetNameSafe(AbilityClass.Get()));
	}
	bStartupAbilitiesGranted = true;
}
