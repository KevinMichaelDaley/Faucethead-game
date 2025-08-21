// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Net/UnrealNetwork.h"
#include "FaucetHeadPawnMovementComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Character.h"
#include "FaucetHeadAnimInstanceBase.h"
#include "GameplayTagAssetInterface.h"
#include "FaucetHeadPawn.generated.h"
UCLASS()
class FAUCETHEAD_API AFaucetHeadPawn : public ACharacter, public IGameplayTagAssetInterface
{
	GENERATED_BODY()

public:
	// Sets default values for this pawn's properties
	AFaucetHeadPawn();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	UPROPERTY(VisibleAnywhere, Replicated, BlueprintReadOnly, Category = "Movement")
	float WallRunningTime;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Components")
	bool bDebugNetworkSync;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Movement")
	float TimeSinceLastSprintSound;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Movement")
	FVector Velocity;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GameplayTags")
	FGameplayTagContainer GameplayTags;
	virtual void GetOwnedGameplayTags(FGameplayTagContainer& TagContainer) const override { TagContainer = GameplayTags; return; }
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float PowerSlideDistance;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float TurnSpeed;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float AimSpeed;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float MovementSpeed;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	EAnimationState AnimationState;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Replicated, Category = "Movement")
	EAnimationState NetAnimationState;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	TObjectPtr<UCurveFloat> RunCurve;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float JumpHeight;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	bool bIsDashing;
	UPROPERTY(EditAnywhere, Replicated, BlueprintReadWrite, Category = "Movement")
	bool bNetIsDashing;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	bool bHasAirControl;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float PowerSlideWeight;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float PowerSlideAngle;
	UPROPERTY(EditAnywhere,  BlueprintReadWrite, Category="Movement")
	FVector SnapshotPos;
	UPROPERTY(EditAnywhere,  BlueprintReadWrite, Category="Movement")
	float SnapshotPosTime;
	UPROPERTY(EditAnywhere,  BlueprintReadWrite, Category="Movement")
	FVector PreviousPos;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement")
	float PreviousPosTime;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement")
	FVector PreviousPos2;
	UPROPERTY(EditAnywhere,  BlueprintReadWrite, Category="Movement")
	float PreviousPosTime2;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sounds/Movement")
	TObjectPtr<USoundBase> FootstepSound;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sounds/Movement")
	TObjectPtr<USoundBase> JumpSound;
	UPROPERTY(EditAnywhere,  BlueprintReadWrite, Category="Sounds/Movement")
	TObjectPtr<USoundBase> LandSound;
	UPROPERTY(EditAnywhere,  BlueprintReadWrite, Category="Sounds/Movement")
	TObjectPtr<USoundBase> DashSound;
	UPROPERTY(EditAnywhere,  BlueprintReadWrite, Category="Sounds/Movement")
	TObjectPtr<USoundBase> PowerSlideSound;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sounds/Movement")
	TObjectPtr<USoundBase> HitSound;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sounds/Movement")
	TObjectPtr<USoundBase> AimLockSound;
	UPROPERTY(EditAnywhere,  BlueprintReadWrite, Category="Sounds/Movement")
	TObjectPtr<USoundBase> AimUnlockSound;
	UPROPERTY(EditAnywhere,  BlueprintReadWrite, Category="Effects/Movement")
	TObjectPtr<UNiagaraSystem> FootstepEffect;
	UPROPERTY(EditAnywhere,  BlueprintReadWrite, Category="Effects/Movement")
	TObjectPtr<UNiagaraSystem> JumpEffect;
	UPROPERTY(EditAnywhere,  BlueprintReadWrite, Category="Effects/Movement")
	TObjectPtr<UNiagaraSystem> LandEffect;
	UPROPERTY(VisibleAnywhere,  BlueprintReadOnly, Category="Effects/Movement")
	float TimeSinceLastForcedVelocityUpdate;
	UPROPERTY(EditAnywhere,  BlueprintReadWrite, Category="Effects/Movement")
	bool bReplicateMovementManually;

	float GetTimeSinceLastForcedVelocityUpdate() const { return TimeSinceLastForcedVelocityUpdate; }
	void LaunchCharacterOnce(const FVector& LaunchVelocity, bool bOverride);
	float GetAverageForwardSpeed();
	FVector GetTurnAngle();
	void AddForce(const FVector& Force);
	UFUNCTION(Server,Unreliable)
	void ServerSetAimDirection(const FVector& NewDirection, float OverrideTime=0.0f);
	UFUNCTION(Server,Reliable)
	void ServerSetIsDashing(bool NewDashing);
	UFUNCTION(Server,Reliable)
	void ServerSetAnimationState(EAnimationState NewState);
	UFUNCTION(Server,Reliable)
	void ServerSetAimTarget(USceneComponent* NewTarget, FName NewTargetSocket);
	UFUNCTION(Server,Reliable)
	void ServerPossess();
	UFUNCTION(Server,Reliable)
	void ServerLaunchCharacterOnce(const FVector& LaunchVelocity, bool bOverride);
	UFUNCTION(Server,Unreliable)
	void ServerAddImpulse( const FVector_NetQuantize10& NewVelocity, const FVector_NetQuantize10& OldVelocity, bool bOverride);
	UFUNCTION(Server,Unreliable)
	void ServerCharacterAddForce(const FVector& Force);
	UFUNCTION(Server,Reliable)
	void ServerJump();
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	FVector DownVelocity;
	UFUNCTION(Server,Reliable)
	void ServerStopJumping();	
	void SetImpulseCharacterNetworked(const FVector& LaunchVelocity, const FVector& CurrentVelocity, bool bOverride);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Effects/Movement")
	float TimeSinceLastReplicateUpdate;
	// Called every few ms
	UFUNCTION(NetMulticast, Reliable)
	virtual void UpdateCharacterPositionVelocityRotation(const FVector_NetQuantize10& NewPosition, const FVector_NetQuantize10& NewVelocity, const FVector_NetQuantizeNormal& NewForward, const FVector_NetQuantizeNormal& NewUp, const FVector_NetQuantizeNormal& NewAimDirection);
	// Called every frame
	virtual void Tick(float DeltaTime) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	void PowerSlide(const FVector& Delta, float Distance, FVector other);
	bool HasAirControl() const;
	void FindNextTarget(float TargetRange=5000.0f,float DotProductMin=0.9);
	void LockAimToTarget();
	void UnlockAim();
	void SwitchTarget();
	UFUNCTION(Server,Reliable)
	void ServerSetActorRotation(const FRotator& NewRotation);
};

