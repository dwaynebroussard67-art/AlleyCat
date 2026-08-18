// Alley -- the player character (GDD H).
//
// "Fast, funny, watchful, and entirely certain that he is nobody's victim."
//
// Note what this class does NOT have: an attack input, a health bar, an XP
// value, or an inventory. Those absences are the design (GDD C, D).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Traversal.h"
#include "ACAlleyCharacter.generated.h"

class UACMomentumComponent;
class UACCorneredComponent;
class UACCollarComponent;
class USpringArmComponent;
class UCameraComponent;
class UInputAction;
class UInputMappingContext;
struct FInputActionValue;

UCLASS()
class ALLEYCAT_API AACAlleyCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AACAlleyCharacter();

	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	virtual void Landed(const FHitResult& Hit) override;

	/** GDD B: cats do not take fall damage. They take time. */
	virtual float TakeDamage(float Damage, struct FDamageEvent const& DamageEvent,
		AController* EventInstigator, AActor* DamageCauser) override;

protected:
	virtual void BeginPlay() override;

	// --- the verbs (GDD B). There is no Attack. ---------------------------
	void InputMove(const FInputActionValue& Value);
	void InputLook(const FInputActionValue& Value);

	/**
	 * The single context-sensitive traversal button. While Cornered this
	 * remaps to the defensive verb -- that remap IS the game telling you
	 * something has gone wrong.
	 */
	void InputTraverse();
	void InputTraverseReleased();

	/** Hold a vertical surface to re-solve a route. The "think" button. */
	void InputCling();
	void InputClingReleased();

	/** Stop and observe. Costs ALL Momentum. */
	void InputRead();

	void InputSqueeze();
	void InputDrop();

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Alley Cat")
	TObjectPtr<UACMomentumComponent> Momentum;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Alley Cat")
	TObjectPtr<UACCorneredComponent> Cornered;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Alley Cat")
	TObjectPtr<UACCollarComponent> Collar;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Alley Cat")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Alley Cat")
	TObjectPtr<UCameraComponent> FollowCamera;

	// --- input assets -----------------------------------------------------
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alley Cat|Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alley Cat|Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alley Cat|Input")
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alley Cat|Input")
	TObjectPtr<UInputAction> TraverseAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alley Cat|Input")
	TObjectPtr<UInputAction> ClingAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alley Cat|Input")
	TObjectPtr<UInputAction> ReadAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alley Cat|Input")
	TObjectPtr<UInputAction> SqueezeAction;

	// --- tuning -----------------------------------------------------------
	/** Generous by design: the fantasy is feline precision, not player aim. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alley Cat|Traversal")
	float AnchorReach = 650.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alley Cat|Traversal")
	float AnchorConeDegrees = 155.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alley Cat|Camera")
	float BaseCameraDistance = 340.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alley Cat|Camera")
	float BaseFov = 90.f;

	/** Rebuilt each frame from the level's anchor actors. */
	UFUNCTION(BlueprintCallable, Category = "Alley Cat|Traversal")
	void RefreshAnchorsFromWorld();

	UFUNCTION(BlueprintPure, Category = "Alley Cat|Traversal")
	bool HasAnchorInReach() const { return bAnchorInReach; }

private:
	void UpdateAnchorQuery();
	void UpdateCameraFromMomentum(float DeltaTime);

	ac::Traversal TraversalCore;
	bool bAnchorInReach = false;
	bool bClinging = false;
	float ClingTime = 0.f;
	float CurrentCameraScale = 1.f;
};
