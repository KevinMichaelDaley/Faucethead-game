// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PawnMovementComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "FaucetHeadPawnMovementComponent.generated.h"

/**
 * 
 */
UCLASS(Blueprintable, ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class FAUCETHEAD_API UFaucetHeadPawnMovementComponent : public UCharacterMovementComponent
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Debug")
	bool bDebugRaycast;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Replicated, Category = "Movement")
	float AimOverrideTime;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Debug")
	bool bDebugAimDirectionSync;
	UPROPERTY(EditAnywhere, BlueprintReadWrite,  Category = "Movement")
	FVector AimDirection;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Replicated, Category = "Movement")
	FVector OldAimDirection;
	UPROPERTY(EditAnywhere, BlueprintReadWrite,  Category = "Movement")
	TObjectPtr<USceneComponent> AimTarget;
	UPROPERTY(EditAnywhere, BlueprintReadWrite,  Category = "Movement")
	FName AimTargetSocket;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Replicated, Category = "Movement")
	FVector NetAimDirection;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Replicated, Category = "Movement")
	TObjectPtr<USceneComponent> NetAimTarget;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Replicated, Category = "Movement")
	FName NetAimTargetSocket;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Replicated, Category = "Movement")
	FVector OldVelocity;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Replicated, Category = "Movement")
	FVector NewVelocity;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Replicated, Category = "Movement")
	float AimSwitchTime;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Replicated, Category = "Movement")
	float TurnTime;
	UPROPERTY(VisibleAnywhere, Replicated,BlueprintReadOnly, Category = "Movement")
	bool bIsTouchingWall;
	UPROPERTY(VisibleAnywhere, Replicated,BlueprintReadOnly, Category = "Movement")
	bool bIsOnGround;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Replicated, Category = "Movement")
	float WallRunningTime;
	UPROPERTY(VisibleAnywhere, Replicated,BlueprintReadOnly, Category = "Movement")
	FVector WallNormal;
	UPROPERTY(VisibleAnywhere, Replicated,BlueprintReadOnly, Category = "Movement")
	FVector BaseGroundNormal;
	UPROPERTY(VisibleAnywhere, Replicated,BlueprintReadOnly, Category = "Movement")
	TObjectPtr<AActor> GroundObject;
	UPROPERTY(VisibleAnywhere, Replicated,BlueprintReadOnly, Category = "Movement")
	bool bIsWalkableTerrain;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float MaxWalkableFloorAngle;
	bool CheckIsOnGround();
	bool CheckIsTouchingWall();
	bool CheckIsWalkableTerrain();
	virtual bool IsMovingOnGround() const override { return bIsOnGround || Super::IsMovingOnGround(); }
	bool IsWalkableTerrain() const { return (bIsWalkableTerrain) && IsOnGround(); }
	bool IsOnGround() const { return IsMovingOnGround(); }
	bool IsTouchingWall() const { return bIsTouchingWall; }
	UFaucetHeadPawnMovementComponent(): Super()
	{
		// Set default values for the movement component
		NetAimDirection = FVector(0,0,1);
		AimDirection = FVector(0,0,1);
		OldAimDirection = FVector::ZeroVector;
		OldVelocity = FVector::ZeroVector;
		NewVelocity = FVector::ZeroVector;
		AimSwitchTime = 0.0f;
		TurnTime = 0.0f;
		MaxWalkSpeed=8000.0f;
		MaxAcceleration=1000.0f;
		BrakingDecelerationWalking=7000.0f;
	}
	virtual FVector SetAimDirection(const FVector& NewDirection, float OverrideTime=0.0f);
	virtual void TickComponent(float DeltaTime, enum ELevelTick TickType, 
		FActorComponentTickFunction* ThisTickFunction) override;
	void PowerSlide(const FVector& Delta, float Distance);
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
};

