#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Components/AudioComponent.h"
#include "FaucetHeadGameplayInterfaces.h"
#include "FaucetHeadPawn.h"
#include "Net/UnrealNetwork.h"
#include "FaucetHeadMagnetMinusComponent.generated.h"
UCLASS(Blueprintable, ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class FAUCETHEAD_API UFaucetHeadMagnetMinusComponent: public USceneComponent, public IMagnetMinus
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite,  Category = "Magnet"
    , meta = (AllowPrivateAccess = "true"))
    float MagnetStrength;
    UPROPERTY(EditAnywhere, BlueprintReadWrite,  Category = "Magnet"
    , meta = (AllowPrivateAccess = "true"))
    float MagnetRange;
    UPROPERTY(EditAnywhere, BlueprintReadWrite,  Category="Magnet")
    bool bIsTool;
    UPROPERTY(EditAnywhere, BlueprintReadWrite,  Replicated, Category="Magnet")
    bool bIsActivated;
    UPROPERTY(EditAnywhere, BlueprintReadWrite,   Category="Magnet")
    bool bShouldStartActivated;
    UPROPERTY(EditAnywhere, Replicated, BlueprintReadWrite,  Category="Magnet")
    TArray<TObjectPtr<UPrimitiveComponent>> AffectedComponents;
    UFaucetHeadMagnetMinusComponent()
    {   
        PrimaryComponentTick.bCanEverTick = true;
    }
    virtual bool bGetRepelsMinus() { return true; }
    virtual void BeginPlay() override
    {
        Super::BeginPlay();
        if(bShouldStartActivated){
            Start();
        }
    }
    UFUNCTION(NetMulticast, Reliable)
    virtual void StartRPC();
    UFUNCTION(NetMulticast, Reliable)
    virtual void StopRPC();
    virtual void Start() {
        bIsActivated=true; 
        SetComponentTickEnabled(true);
    }
    virtual void Stop() {
        bIsActivated=false; 
        SetComponentTickEnabled(false);
        for(auto& Comp : AffectedComponents){
            if(Comp){
                Comp->ComponentTags.Remove(FName(TEXT("MagnetForceApplied")));
            }
        }
        AffectedComponents.Empty();
        ACharacter* Character=Cast<ACharacter>(this->GetOwner()->GetInstigator());
        if(Character){
            UPrimitiveComponent* Mesh=Character->GetComponentByClass<UPrimitiveComponent>();
            if(Mesh)
            {
                Mesh->ComponentTags.Remove(FName(TEXT("MagnetForceApplied")));
            }
            Character->StopJumping();
            FVector OldVelocity=Character->GetVelocity();
            AFaucetHeadPawn* Pawn=Cast<AFaucetHeadPawn>(Character);
            if(Pawn){
                Pawn->ServerStopJumping();
                if(Pawn->AnimationState==EAnimationState::Jumping){
                    Pawn->AnimationState=EAnimationState::Falling;
                    Pawn->ServerSetAnimationState(EAnimationState::Falling);
                    Pawn->LaunchCharacterOnce(FVector::ZeroVector,true);
                    OldVelocity=FMath:: Clamp(OldVelocity.Size(),0,2000.0f)*OldVelocity.GetSafeNormal();
                    Pawn->LaunchCharacterOnce(OldVelocity,true); 
                    UFaucetHeadPawnMovementComponent* MoveComp=Cast<UFaucetHeadPawnMovementComponent>(Pawn->GetMovementComponent());
                    if(MoveComp){
                        MoveComp->GravityScale=1.0f;
                    }
                }
            }
            else{
                Character->LaunchCharacter(FVector::ZeroVector,true,true);
                Character->LaunchCharacter(OldVelocity,true,true);
            }
        }
    }
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const;
    virtual void TickComponent(float DeltaSeconds, enum ELevelTick TickType, FActorComponentTickFunction *ThisTickFunction) override;
};
UCLASS(Blueprintable, ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class FAUCETHEAD_API UFaucetHeadMagnetPlusComponent: public UFaucetHeadMagnetMinusComponent, public IMagnetPlus
{
    GENERATED_BODY()
public:
    UFaucetHeadMagnetPlusComponent() : UFaucetHeadMagnetMinusComponent()
    {
    }
    virtual bool bGetRepelsMinus() override { return false; }
};