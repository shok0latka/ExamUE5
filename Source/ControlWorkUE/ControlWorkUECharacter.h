// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Logging/LogMacros.h"
#include "ControlWorkUECharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class AMagicProjectile;
class UNiagaraSystem;
struct FInputActionValue;

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

/**
 *  A simple player-controllable third person character
 *  Implements a controllable orbiting camera
 */
UCLASS(abstract)
class AControlWorkUECharacter : public ACharacter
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

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Magic|Input")
	TObjectPtr<UInputMappingContext> SpellMappingContext;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Magic|Input")
	TObjectPtr<UInputAction> FireballInputAction;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Magic|Input")
	TObjectPtr<UInputAction> StunInputAction;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Magic|Fireball")
	TSubclassOf<AMagicProjectile> FireballClass;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Magic|Fireball", meta=(ClampMin="0.1"))
	float FireballCooldown = 0.75f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Magic|Stun", meta=(ClampMin="0"))
	float StunRadius = 450.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Magic|Stun", meta=(ClampMin="0"))
	float StunDuration = 3.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Magic|Stun")
	TObjectPtr<UNiagaraSystem> StunCastEffect;

public:

	/** Constructor */
	AControlWorkUECharacter();	

protected:

	/** Initialize input action bindings */
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void UnPossessed() override;

protected:

	/** Called for movement input */
	void Move(const FInputActionValue& Value);

	/** Called for looking input */
	void Look(const FInputActionValue& Value);
	void CastFireball(const FInputActionValue& Value);
	void CastStun(const FInputActionValue& Value);
	void CastFireballKey();
	void CastStunKey();
	float NextFireballTime = 0.0f;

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

public:

	/** Returns CameraBoom subobject **/
	FORCEINLINE class USpringArmComponent* GetCameraBoom() const { return CameraBoom; }

	/** Returns FollowCamera subobject **/
	FORCEINLINE class UCameraComponent* GetFollowCamera() const { return FollowCamera; }
};

