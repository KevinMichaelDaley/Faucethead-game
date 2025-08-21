// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimInstance.h"

#include "Components/AudioComponent.h"
#include "Components/ActorComponent.h"  

#include "FaucetHeadAnimInstanceBase.generated.h"
UENUM(BlueprintType)
enum class EAnimationState : uint8
{
    Idle,
    Running,
    Jumping,
    Falling,
    Stopping 
};
USTRUCT(BlueprintType)
struct FAUCETHEAD_API FFaucetHeadAnimInstanceBaseProxy : public FAnimInstanceProxy
{
    GENERATED_BODY()
public:
    FFaucetHeadAnimInstanceBaseProxy(UAnimInstance* AnimInstance);
    FFaucetHeadAnimInstanceBaseProxy() {
        RightFootRotation = FRotator::ZeroRotator;
        LeftFootRotation = FRotator::ZeroRotator;
        Speed = 0.0f;     
        RunSpeed = 600.0f;
        JumpHeight = 300.0f;
        JumpBlendWeight = 0.0f;
        JumpHeightLeft = 0.0f;
        FallTime = 0.0f;
        RunCurve = nullptr;
        Phase = 0.0f;
        LFoot0 = FVector::ZeroVector;
        RFoot0 = FVector::ZeroVector;
        LKnee0 = FVector::ZeroVector;
        RKnee0 = FVector::ZeroVector;
        Head0 = FVector::ZeroVector;
        LeftFootLocation = FVector::ZeroVector;
        RightFootLocation = FVector::ZeroVector;
        Forward = FVector::ForwardVector;
        Right = FVector::RightVector;
        Up = FVector::UpVector;
        LeftKneeLocation = FVector::ZeroVector;
        RightKneeLocation = FVector::ZeroVector;
        HeadLocation = FVector::ZeroVector;
        HeadRotation = FRotator::ZeroRotator;
        AimRotation = FRotator::ZeroRotator;
        AnimationState = EAnimationState::Idle;
        AimDirection = FVector::ForwardVector;
    }
    static float CalcRunFrequency(float Speed, float TurnAngleY);

    UPROPERTY(Transient, EditAnywhere, BlueprintReadWrite, Category = "Animation")
    float ZVel; // Vertical velocity for jump calculations
    UPROPERTY(Transient, EditAnywhere, BlueprintReadWrite, Category = "Animation")
    float Speed;
    UPROPERTY(Transient, EditAnywhere, BlueprintReadWrite, Category = "Animation")
    float RunSpeed;
    UPROPERTY(Transient, EditAnywhere, BlueprintReadWrite, Category = "Animation")
    float JumpHeight;
    UPROPERTY(Transient, EditAnywhere, BlueprintReadWrite, Category = "Animation")
    float JumpBlendWeight;
    UPROPERTY(Transient, EditAnywhere, BlueprintReadWrite, Category = "Animation")
    float JumpHeightLeft;
    UPROPERTY(Transient, EditAnywhere, BlueprintReadWrite, Category = "Animation")
    float FallTime;
    UPROPERTY(Transient, EditAnywhere, BlueprintReadWrite, Category = "Animation")
    TObjectPtr<UCurveFloat> RunCurve;
    UPROPERTY(Transient, EditAnywhere, BlueprintReadWrite, Category = "Animation")
    double Phase;
    UPROPERTY(Transient, EditAnywhere, BlueprintReadWrite, Category = "Animation")
    FVector TurnAngle;
    UPROPERTY(Transient, EditAnywhere, BlueprintReadWrite, Category = "Animation")
    FVector LFoot0;
    UPROPERTY(Transient, EditAnywhere, BlueprintReadWrite, Category = "Animation")
    FVector RFoot0;
    UPROPERTY(Transient, EditAnywhere, BlueprintReadWrite, Category = "Animation")
    FVector LKnee0;
    UPROPERTY(Transient, EditAnywhere, BlueprintReadWrite, Category = "Animation")
    FVector RKnee0; 
    UPROPERTY(Transient, EditAnywhere, BlueprintReadWrite, Category = "Animation")
    FVector Head0;
    UPROPERTY(Transient, EditAnywhere, BlueprintReadWrite, Category = "Animation")
    FVector LeftFootLocationWorld;
    UPROPERTY(Transient, EditAnywhere, BlueprintReadWrite, Category = "Animation")
    FVector RightFootLocationWorld;
    UPROPERTY(Transient, EditAnywhere, BlueprintReadWrite, Category = "Animation")
    FVector LeftFootLocation;
    UPROPERTY(Transient, EditAnywhere, BlueprintReadWrite, Category = "Animation")
    FVector RightFootLocation;
	UPROPERTY(Transient, EditAnywhere, BlueprintReadWrite, Category = "Animation")
    FTransform OwningMeshTransform;
    UPROPERTY(Transient, EditAnywhere, BlueprintReadWrite, Category = "Animation")
    FVector Forward;
    UPROPERTY(Transient, EditAnywhere, BlueprintReadWrite, Category = "Animation")
    FVector Right;
    UPROPERTY(Transient, EditAnywhere, BlueprintReadWrite, Category = "Animation")
    FVector Up;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation")
    FRotator LeftFootRotation;
    UPROPERTY(Transient, EditAnywhere, BlueprintReadWrite, Category = "Animation")
    FRotator RightFootRotation;
    UPROPERTY(Transient, EditAnywhere, BlueprintReadWrite, Category = "Animation")
    FVector LeftKneeLocation;
    UPROPERTY(Transient, EditAnywhere, BlueprintReadWrite, Category = "Animation")
    FVector RightKneeLocation;
    UPROPERTY(Transient, EditAnywhere, BlueprintReadWrite, Category = "Animation")
    FRotator GlobalRotation;
    UPROPERTY(Transient, EditAnywhere, BlueprintReadWrite, Category = "Animation")
    FVector HeadLocation;
    UPROPERTY(Transient, EditAnywhere, BlueprintReadWrite, Category = "Animation")
    FRotator HeadRotation;
    UPROPERTY(Transient, EditAnywhere, BlueprintReadWrite, Category = "Animation")
    FRotator AimRotation;
    UPROPERTY(Transient, EditAnywhere, BlueprintReadWrite, Category = "Animation")
    EAnimationState AnimationState;
    UPROPERTY(Transient, EditAnywhere, BlueprintReadWrite, Category = "Animation")
    FVector AimDirection;
    UPROPERTY(Transient, EditAnywhere, BlueprintReadWrite, Category = "Animation")
    double GlobalTime=0.0f;
    virtual void Update(float DeltaSeconds) override;
    void RunCycle(float DeltaSeconds);
    void Jump(float DeltaSeconds);
    void Fall(float DeltaSeconds);
    void Stop(float DeltaSeconds);
    void Aim(float DeltaSeconds);
    void SetAnimationState(EAnimationState NewState);
    void SetAimDirection(const FVector& NewAimDirection);
    void SetVariables(AActor* OwningActor, float DeltaSeconds);
    static float DefaultRunZCurve(float Phase);
    static float DefaultRunXCurve(float Phase);
    static float DefaultRunYCurve(float Phase);
};

UCLASS(Transient,Blueprintable)
	 
		class UFaucetHeadAnimInstanceBase : public UAnimInstance
	 
		{
	 
			 GENERATED_UCLASS_BODY()
		private:
	 
		    // The AllowPrivateAccess meta flag will allow this to be exposed to Blueprint,
	 
		    // but only to graphs internal to this class.
	 
		    UPROPERTY(BlueprintReadOnly, Category = "Example", meta = (AllowPrivateAccess = "true"))
            
		    FFaucetHeadAnimInstanceBaseProxy Proxy;
            float TimeSinceLastFootfallEffect;
        public:
            TObjectPtr<APawn> OwnerPawn;
            UFUNCTION(BlueprintCallable, Category = "Animation")
            virtual APawn* TryGetPawn() const;
		    virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
			virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override;
            virtual void PreUpdateAnimation(float DeltaSeconds) override;
            virtual void NativeUpdateAnimation(float DeltaSeconds) override;
			friend struct FFaucetHeadAnimInstanceBaseProxy;
            float GetFootfallPhase(){
                return FMath::Abs(0.5f-FMath::Fmod(Proxy.Phase, 0.5f));
            }
		};