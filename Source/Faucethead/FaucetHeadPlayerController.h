// Fill out your copyright notice in the Description page of Project Settings.
#pragma once
#include "FaucetHeadPawn.h"
#include "GameFramework/PlayerController.h"
#include "FaucetHeadAnimInstanceBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "FaucetHeadPawnMovementComponent.h"
#include "Engine/World.h"
#include "Kismet/KismetMathLibrary.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "FaucetHeadPlayerController.generated.h"
UCLASS()
class FAUCETHEAD_API AFaucetHeadPlayerController : public APlayerController
{
    GENERATED_BODY()
    public:
    AFaucetHeadPlayerController();
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
    TObjectPtr<UInputMappingContext> DefaultMappingContext;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
    TObjectPtr<UInputAction> IA_Move;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
    TObjectPtr<UInputAction> IA_Look;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
    TObjectPtr<UInputAction> IA_Sprint;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
    TObjectPtr<UInputAction> IA_Jump;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
    TObjectPtr<UInputAction> IA_Fire;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
    TObjectPtr<UInputAction> IA_Lock;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
    TObjectPtr<UInputAction> IA_SwitchTarget;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
    TObjectPtr<UInputAction> IA_SwitchTool;


    // Called when the game starts or when spawned
    virtual void BeginPlay() override;
    // Called every frame
    virtual void Tick(float DeltaTime) override;
// Called to bind functionality to input
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent);
	void Sprint();
    void Look(const FInputActionValue& AxisValue);
    void Move(const FInputActionValue& AxisValue);
	void Jump();
    void StopSprinting();
    void Fire();
    void StopFire();
    void LockTarget();
    void UnlockTarget();
    void SwitchTarget();
    void SwitchTool();
};  