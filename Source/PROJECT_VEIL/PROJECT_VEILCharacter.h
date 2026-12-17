// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Logging/LogMacros.h"
#include "AbilitySystemInterface.h"
#include "GameplayTagContainer.h"
#include "PROJECT_VEILCharacter.generated.h"

class UTargetingComponent;
class USpringArmComponent;
class UCameraComponent;
class UInputAction;
struct FInputActionValue;
class UAbilitySystemComponent;
class UGameplayAbility;
class UTimeDilationComponent;
struct FGameplayTag;
class UExecutionCameraComponent;


DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

/**
 *  A simple player-controllable third person character
 *  Implements a controllable orbiting camera
 */
UCLASS(abstract)
class APROJECT_VEILCharacter : public ACharacter , public IAbilitySystemInterface
{
	GENERATED_BODY()

	/** Camera boom positioning the camera behind the character */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	USpringArmComponent* CameraBoom;

	/** Follow camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FollowCamera;
	
protected:

	/** Jump Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* JumpAction;

	/** Move Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* MoveAction;

	/** Look Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* LookAction;

	/** Mouse Look Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* MouseLookAction;
	
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* FocusAction;
	
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* FocusMarkAction;
	
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* FocusExecuteAction;

public:

	/** Constructor */
	APROJECT_VEILCharacter();	

protected:

	/** Initialize input action bindings */
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	
	/** Called for movement input */
	void Move(const FInputActionValue& Value);

	/** Called for looking input */
	void Look(const FInputActionValue& Value);
	
	void OnFocusInput();
	
	void OnFocusMarkInput();
	
	void OnFocusExecuteInput();

public:

	/** Handles move inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoMove(float Right, float Forward);

	/** Handles look inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoLook(float Yaw, float Pitch);

	/** Handles jump pressed inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpStart();

	/** Handles jump pressed inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpEnd();

	/** Returns CameraBoom subobject **/
	FORCEINLINE class USpringArmComponent* GetCameraBoom() const { return CameraBoom; }

	/** Returns FollowCamera subobject **/
	FORCEINLINE class UCameraComponent* GetFollowCamera() const { return FollowCamera; }
	
	FORCEINLINE UTargetingComponent* GetTargetingComponent() const { return TargetingComponent; }
	
protected:
	UPROPERTY (VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UTargetingComponent> TargetingComponent;
	
	UPROPERTY (VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UTimeDilationComponent> TimeDilationComponent;
	
	/** Free camera that takes over the view during Execution. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UExecutionCameraComponent> ExecutionCamera;
	
	UPROPERTY (VisibleAnywhere, BlueprintReadOnly, Category = "Abilities")
	TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;
	
	UPROPERTY (EditDefaultsOnly, Category = "Abilities")
	TArray <TSubclassOf<UGameplayAbility>> StartupAbilities;
	
	/** Movement and jump input are ignored while the owner has any of these tags. */
	UPROPERTY(EditDefaultsOnly, Category = "Abilities")
	FGameplayTagContainer MovementBlockedTags;
	
	/** While the ASC has any of these tags, look input is ignored. */
	UPROPERTY(EditDefaultsOnly, Category = "Abilities")
	FGameplayTagContainer LookBlockedTags;
	
	/** Hands FollowCamera to ExecutionCamera before any component BeginPlay runs. */
	virtual void PostInitializeComponents() override;

	virtual void PossessedBy(AController* NewController) override;
	
	void GrantStartupAbilities();

public:
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	
private:
	/** Sends a gameplay event with EventTag to this character's ASC. */
	void SendGameplayEventToSelf(FGameplayTag EventTag);
	
	bool bStartupAbilitiesGranted = false; 
	
	/** True if the ASC has any tag from MovementBlockedTags. */
	bool IsMovementBlocked() const;
	
	bool IsLookBlocked() const;
	
	/** True if the ASC owns any of the given tags. Shared by movement and look blocks. */
	bool HasAnyOwnedTag(const FGameplayTagContainer& TagsToCheck) const;};

