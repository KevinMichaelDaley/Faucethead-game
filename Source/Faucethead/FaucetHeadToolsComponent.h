#pragma once
#include "CoreMinimal.h"
#include "Components/AudioComponent.h"
#include "Components/ActorComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "NiagaraComponent.h"
#include "Net/UnrealNetwork.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "PhysicsEngine/RadialForceComponent.h" 
#include "Engine/World.h"
#include "FaucetHeadMagnetMinusComponent.h"
#include "FaucetHeadPawn.h"
#include "FaucetHeadToolsComponent.generated.h"
UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent), Blueprintable) 
class FAUCETHEAD_API AParticleActor : public AActor
{
    GENERATED_BODY()
public:
    double StartTime;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Replicated, Category = "Particle", meta = (AllowPrivateAccess = "true"))
    FVector Velocity;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Replicated, Category = "Particle", meta = (AllowPrivateAccess = "true"))
    float Temperature;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Replicated, Category = "Particle", meta = (AllowPrivateAccess = "true"))
    float Pressure;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Replicated, Category = "Particle", meta = (AllowPrivateAccess = "true"))
    float MaxDistance;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Replicated, Category = "Particle", meta = (AllowPrivateAccess = "true"))
    FVector Origin;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Replicated, Category = "Particle", meta = (AllowPrivateAccess = "true"))
    float EvaporationPoint=100.0f; // Example evaporation temperature
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Replicated,  Category = "Particle", meta = (AllowPrivateAccess = "true"))
    float LifeTime=10.0f; // Example lifetime in seconds
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Replicated, Category = "Particle", meta = (AllowPrivateAccess = "true"))
    float AmbientTemperature=20.0f; // Example ambient temperature
    void Stop()
    {
        SetActorHiddenInGame(true);
        SetActorEnableCollision(false);
        Velocity = FVector::ZeroVector;
        Temperature = AmbientTemperature; // Reset to default temperature
        Pressure = 0.0f; // Reset to default pressure
        SetActorTickEnabled(false); // Stop ticking
    }
    void Start(FVector StartLocation, FVector StartVelocity, float StartTemperature, float StartPressure, float NewMaxDistance)
    {
        SetActorLocation(StartLocation);
        Velocity = StartVelocity;
        Temperature = StartTemperature;
        Pressure = StartPressure;
        MaxDistance = NewMaxDistance;
        Origin = StartLocation;
        StartTime = GetWorld()->GetTimeSeconds();
        SetActorHiddenInGame(false);
        SetActorEnableCollision(true);
        SetActorTickEnabled(true); // Enable ticking
    }
public:
    AParticleActor()
    {
        PrimaryActorTick.bCanEverTick = true;
        SetActorHiddenInGame(true);
        SetActorEnableCollision(true);
        Velocity = FVector::ZeroVector;
        Temperature = 20.0f; // Default temperature
        Pressure = 1.0f; // Default pressure
        bReplicates = true;
        SetReplicateMovement(true);
    }
    void SetTemperature(float NewTemperature) {Temperature = NewTemperature;}
    void SetPressure(float NewPressure) {Pressure = NewPressure;}
    void SetMaxDistance(float NewMaxDistance, FVector NewOrigin) {MaxDistance = NewMaxDistance; this->Origin=NewOrigin;}
    void SetVelocity(const FVector& NewVelocity) {Velocity = NewVelocity;}
    virtual void Tick(float DeltaTime) override
    {
        Super::Tick(DeltaTime);
        FVector NewLocation = GetActorLocation() + Velocity * DeltaTime;
        SetActorLocation(NewLocation);
        if (FVector::Dist(NewLocation, Origin) > MaxDistance)
        {
            Stop();
        }
        if(Temperature > EvaporationPoint) // Example condition for evaporation
        {
            Stop();
        }
        if(Pressure < 0.1f) // Example condition for dissipation
        {
            Stop();
        }
        Pressure *= 0.99f; // Simulate pressure drop over time
        Temperature = Temperature*0.95f + AmbientTemperature*0.05f; // Simulate temperature equalization
        float t=GetWorld()->GetTimeSeconds()-StartTime;
        if(t>LifeTime) {
            Stop();
        }
    }
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
};
UCLASS(Blueprintable, ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class UToolEffect : public UActorComponent
{
    GENERATED_BODY()
public:
    UToolEffect()
    {
        PrimaryComponentTick.bCanEverTick = true;
        bIsActivated = false;
        Component = nullptr;
        SetComponentTickEnabled(false);
    }
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Replicated,Category = "Tool")
    bool bIsActivated;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tool")
    TObjectPtr<UMaterialInstance> MaterialInstance;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tool/Sound")
    TObjectPtr<USoundBase> StartSound;
      UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tool/Sound")
    TObjectPtr<USoundBase> StopSound;
      UPROPERTY(EditAnywhere, BlueprintReadWrite, Replicated, Category="Tool/Sound")
      TArray<TObjectPtr<UPrimitiveComponent>> AffectedComponents;
public:
    virtual void SetSound(){
        if(Component == nullptr || Component->GetOwner() == nullptr){
            UE_LOG(LogTemp, Warning, TEXT("Tool: Component or Owner is null"));
            return;
        }
         UAudioComponent* AudioComp = Component->GetOwner()->FindComponentByClass<UAudioComponent>();
        if(AudioComp)
        {
            if(StartSound)
            {
                AudioComp->SetSound(StartSound);
                AudioComp->Play();
            }
            else
            {
                UE_LOG(LogTemp, Warning, TEXT("MagnetMinusTool: Pawn or MagnetSound is null"));
            }
        }
    }
    void UnsetSound(){

        if(Component == nullptr || Component->GetOwner() == nullptr){
            UE_LOG(LogTemp, Warning, TEXT("Tool: Component or Owner is null"));
            return;
        }
        UAudioComponent* AudioComp = Component->GetOwner()->FindComponentByClass<UAudioComponent>();
        if(AudioComp)
        {
            AudioComp->Stop();
            if(StopSound){
                AudioComp->SetSound(StopSound);
                AudioComp->Play();
            }
            else {   
                UE_LOG(LogTemp, Warning, TEXT("Tool: StopSound is null, setting sound to nullptr"));
                AudioComp->Stop();
                AudioComp->SetSound(nullptr);
            }   
        }
    }
    UFUNCTION(NetMulticast,Reliable)
    virtual void StartRPC(USceneComponent* comp);
    virtual void Start(USceneComponent* comp) 
    {
        bIsActivated=true; 
        Component=comp; 
        SetSound();
        SetComponentTickEnabled(true);
        if(GetOwner())
        {
            if(AFaucetHeadPawn* Pawn=Cast<AFaucetHeadPawn>(GetOwner()))
            {
                UFaucetHeadPawnMovementComponent* PawnMovement=Cast<UFaucetHeadPawnMovementComponent>(Pawn->GetMovementComponent());
                if(PawnMovement)
                {
                    Component->AddLocalRotation(PawnMovement->AimDirection.Rotation());
                }
            }
        }
    }
    UFUNCTION(NetMulticast,Reliable)
    virtual void StopRPC();
    virtual void Stop() {
        if(!Component)
        {
            UE_LOG(LogTemp,Verbose, TEXT("Tool: Component is null"));
            return;
		}
        UnsetSound();
        bIsActivated=false; 
        SetComponentTickEnabled(false);
    }
    virtual UMaterialInstance* GetMaterialInstance() { return MaterialInstance; }
    USceneComponent* Component;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
};
UCLASS(Blueprintable, ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class UWaterFaucetTool : public UToolEffect
{
    GENERATED_BODY() 
public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tool")
    float WaterTemperature;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tool")
    TArray<AActor*> WaterParticles;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tool")
    int MaxWaterParticles;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tool")
    float WaterParticleSpawnInterval;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tool")
    float TimeSinceLastSpawn;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tool")
    float WaterFlowRate;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tool")
    float WaterPressure;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tool")
    float WaterDistance;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tool")
    TObjectPtr<UNiagaraSystem> WaterEffectTemplate;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tool")
    TObjectPtr<UNiagaraComponent> WaterEffect;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tool")
    TObjectPtr<AParticleActor> EmitParticleTemplate;

    UWaterFaucetTool()
    {

        PrimaryComponentTick.bCanEverTick = true;
        bIsActivated = false;
        WaterTemperature = 20.0f; // Default temperature
        MaxWaterParticles = 50; // Default max particles
        WaterParticleSpawnInterval = 0.2f; // Spawn a particle every few fractions of a second
        WaterFlowRate = 100.0f; // Default flow rate
        WaterPressure = 50.0f; // Default pressure
        WaterDistance = 3000.0f; // Default distance
    }
    virtual void Start(USceneComponent* SceneComponent) override{
        Super::Start(SceneComponent);
        if (WaterEffectTemplate && !bIsActivated)
        {
         
            FVector Location = Component->GetComponentLocation();
            FVector AimDirection = Component->GetForwardVector();
            WaterEffect = UNiagaraFunctionLibrary::SpawnSystemAttached(WaterEffectTemplate, Component, "Water", Location, Component->GetComponentRotation(), EAttachLocation::KeepRelativeOffset, false, true,ENCPoolMethod::AutoRelease, true);
            if (WaterEffect)
            {
                WaterEffect->SetFloatParameter("FlowRate", WaterFlowRate);
                WaterEffect->SetFloatParameter("Pressure", WaterPressure);
                WaterEffect->SetFloatParameter("Distance", WaterDistance/WaterPressure);
                WaterEffect->SetFloatParameter("Temperature", WaterTemperature);
            }   
            TimeSinceLastSpawn = 0.0f;
        }
       
    }
    AActor* GetNextWaterParticle(){
        AParticleActor* NewParticle=nullptr;
        if(WaterParticles.Num() < MaxWaterParticles){
            // Create a new water particle
             FActorSpawnParameters SpawnParams;
            SpawnParams.Template = EmitParticleTemplate;
            SpawnParams.Instigator = Component->GetOwner()->GetInstigator();
            SpawnParams.Owner = Component->GetOwner();
            NewParticle = GetWorld()->SpawnActor<AParticleActor>(EmitParticleTemplate->StaticClass(), Component->GetComponentLocation(), Component->GetComponentRotation(), SpawnParams);
            if(!NewParticle)
            {
                UE_LOG(LogTemp, Warning, TEXT("Failed to spawn water particle"));
                return nullptr;
            }
            WaterParticles.Add(NewParticle);
        }
        else{
            // Reuse the oldest water particle
            AActor* OldestParticle = WaterParticles[0];
            WaterParticles.RemoveAt(0);
            WaterParticles.Add(OldestParticle);
            NewParticle=Cast<AParticleActor>(OldestParticle);
        }
        if(!NewParticle)
        {
            UE_LOG(LogTemp, Warning, TEXT("Failed to cast to AParticleActor"));
            return nullptr;
        }
        NewParticle->SetActorLocation(Component->GetComponentLocation());
        NewParticle->SetActorRotation(Component->GetComponentRotation());
        NewParticle->SetLifeSpan(5.0f); // Set lifespan to 5 seconds
        NewParticle->Start(Component->GetComponentLocation(), Component->GetForwardVector()*WaterFlowRate, WaterTemperature, WaterPressure, WaterDistance);
        return NewParticle;
    }
    virtual void Stop() override{
        Super::Stop();
        if (WaterEffect)
        {
            WaterEffect->DestroyComponent();
            WaterEffect = nullptr;
        }
    }
    virtual void TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override {
        if (bIsActivated)
        {
            // Update the water effect parameters over time
            if (WaterEffect)
            {
                WaterEffect->SetFloatParameter("FlowRate", WaterFlowRate);
                WaterEffect->SetFloatParameter("Pressure", WaterPressure);
                WaterEffect->SetFloatParameter("Distance", WaterDistance);
                WaterEffect->SetFloatParameter("Temperature", WaterTemperature);
            }
            TimeSinceLastSpawn += DeltaTime;
            if(TimeSinceLastSpawn >= WaterParticleSpawnInterval)
            {
                GetNextWaterParticle();
                TimeSinceLastSpawn = 0.0f;
            }
        }
    }
};
UCLASS(Blueprintable, ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class UMagnetMinusTool : public UToolEffect
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tool"
    , meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UFaucetHeadMagnetMinusComponent> MagnetComponent;
    void Start(USceneComponent* SceneComponent) override {
        if(!MagnetComponent)
            for(auto& Comp : SceneComponent->GetOwner()->GetInstigator()->GetComponents())
                {
                    MagnetComponent=Cast<UFaucetHeadMagnetMinusComponent>(Comp);
                    if(MagnetComponent && MagnetComponent->bGetRepelsMinus())
                        break;
                }
        if(!MagnetComponent){
            UE_LOG(LogTemp, Warning, TEXT("MagnetMinusTool: No MagnetMinusComponent found on owner"));
            return;
        }
        MagnetComponent->bIsTool=true;
        Super::Start(SceneComponent);
        MagnetComponent->Start();
    }
    void Stop() override {
        Super::Stop();
        if(!MagnetComponent)
            return;
        MagnetComponent->Stop();
    }   
};
UCLASS(Blueprintable, ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class UMagnetPlusTool : public UToolEffect
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tool"
    , meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UFaucetHeadMagnetMinusComponent> MagnetComponent;
    void Start(USceneComponent* SceneComponent) override {
        if(!MagnetComponent)
            for(auto& Comp : SceneComponent->GetOwner()->GetInstigator()->GetComponents())
                {
                    MagnetComponent=Cast<UFaucetHeadMagnetPlusComponent>(Comp);
                    if(MagnetComponent && !MagnetComponent->bGetRepelsMinus())
                        break;
                }
        if(!MagnetComponent){
            UE_LOG(LogTemp, Warning, TEXT("MagnetPlusTool: No MagnetPlusComponent found on owner"));
            return;
        }
        MagnetComponent->bIsTool=true;
        Super::Start(SceneComponent);
        MagnetComponent->Start();
    }
    void Stop() override {
        Super::Stop();
        if(!MagnetComponent)
            return;
        MagnetComponent->Stop();
    }   
};
UCLASS(Blueprintable, ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class UJetEngineTool : public UToolEffect, public IFerroMagnet
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tool"
    , meta = (AllowPrivateAccess = "true"))
    float Thrust;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tool"
    , meta = (AllowPrivateAccess = "true"))
    float SecondsToActivate;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tool"
    , meta = (AllowPrivateAccess = "true"))
    float TimeSinceLastActivation;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tool"
    , meta = (AllowPrivateAccess = "true"))
    float FuelConsumptionRate;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tool"
    , meta = (AllowPrivateAccess = "true"))
    float MaxFuel;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tool"
    , meta = (AllowPrivateAccess = "true"))
    float CurrentFuel;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tool"
    , meta = (AllowPrivateAccess = "true"))
    URadialForceComponent* Force;
    UJetEngineTool()
    {
        PrimaryComponentTick.bCanEverTick = true;
        FuelConsumptionRate = 10.0f; // Default fuel consumption rate
        MaxFuel = 100.0f; // Default max fuel
        CurrentFuel = MaxFuel; // Start wit h full fuel
        bIsActivated = false;
    }
    virtual void Start(USceneComponent* SceneComponent) override{
        bIsActivated = true;
        Super::Start(SceneComponent);
        TimeSinceLastActivation = 0.0f;
        this->Force=SceneComponent->GetOwner()->FindComponentByClass<URadialForceComponent>();
        if(this->Force){
            Force->Radius = 500.0f; // Set the radius of the force
            Force->ForceStrength=Thrust;
            Force->bImpulseVelChange = false; // Apply the impulse as a velocity change, ignoring mass
            Force->Falloff = ERadialImpulseFalloff::RIF_Linear; // Force falloff type (e.g., constant or linear)
            //this->Component->GetOwner()->AddInstanceComponent(Force);
            Force->RegisterComponent();
            Force->AttachToComponent(this->Component, FAttachmentTransformRules::KeepWorldTransform);
            Force->SetWorldLocation(this->Component->GetComponentLocation());
            Force->Activate();
        }
        TimeSinceLastActivation = 0.0f;
        AActor* Owner = Component->GetOwner();
        if(!Owner) return;
            AFaucetHeadPawn* Character = Cast<AFaucetHeadPawn>(Owner);
            if(Character){
                UFaucetHeadPawnMovementComponent* Movement=Cast<UFaucetHeadPawnMovementComponent>(Character->GetMovementComponent());
                if(!Movement){ return; }
                FVector ThrustDirection = Movement->AimDirection;
                Character->LaunchCharacterOnce(-ThrustDirection.GetSafeNormal() * Thrust*100.0f * 100.0f/ Character->GetMesh()->GetMass(), true);
                UE_LOG(LogTemp, VeryVerbose, TEXT("JetEngineTool: Activated for %s with thrust %f"), *Owner->GetName(), Thrust);
            }
        }
    
    virtual void Stop() override{
        if(Force){
            Force->Deactivate();
        }
        AActor* Owner = Component->GetOwner();
        ACharacter* Character = Cast<ACharacter>(Owner);
        AFaucetHeadPawn* Pawn=Cast<AFaucetHeadPawn>(Character);
        if(Pawn){
            if(Pawn->GetMovementComponent()->IsMovingOnGround()){
                Pawn->ServerSetAnimationState(EAnimationState::Falling);
                Pawn->AnimationState=EAnimationState::Falling;
            }
        }
        else if(Character){
            UCharacterMovementComponent* Movement=Character->GetCharacterMovement();
            if(!Movement->IsMovingOnGround())
            Movement->SetMovementMode(EMovementMode::MOVE_Falling);
        }
        if(Force){
            Force->DestroyComponent();
            Force=nullptr;
        }
        Super::Stop();
       

    }
    virtual void TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override {
        if (bIsActivated && CurrentFuel > 0.0f)
        {
            // Apply thrust force to the player character
            AActor* Owner = Component->GetOwner();
         
            if (Owner)
            {
                AFaucetHeadPawn* Character = Cast<AFaucetHeadPawn>(Owner);
                if (Character)
                {
                    
                    UFaucetHeadPawnMovementComponent* Movement=Cast<UFaucetHeadPawnMovementComponent>(Character->GetMovementComponent());
                    if(!Movement){ return; }
                    FVector ThrustDirection = Movement->AimDirection;
                    ThrustDirection.Normalize();
                    float ThrustCurrent = FMath::Clamp(Thrust * TimeSinceLastActivation / SecondsToActivate, 0.0f, Thrust);
                    TimeSinceLastActivation +=DeltaTime;
                    CurrentFuel-= FuelConsumptionRate * DeltaTime;
                    CurrentFuel = FMath::Max(CurrentFuel, 0.0f);
                    if(CurrentFuel <= 0.0f){
                        Stop(); 
                        return;
                    }
                    FVector Vel=Character->GetVelocity();
                    Character->SetImpulseCharacterNetworked(-ThrustDirection * ThrustCurrent * 100.0f *100.0f / Character->GetMesh()->GetMass(), Vel,  true);
                }
            }
        }
    }
    void Refuel(float Amount) {
        CurrentFuel += Amount;
        CurrentFuel = FMath::Min(CurrentFuel, MaxFuel);
    }
    bool IsOutOfFuel() const {
        return CurrentFuel <= 0.0f;
    }
    USceneComponent* GetComponent() const { return Component; }
};


UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class FAUCETHEAD_API UFaucetHeadToolsComponent : public USceneComponent
{
    GENERATED_BODY()

public:
    UFaucetHeadToolsComponent();
    void FireCurrentTool();
    void StopCurrentTool();
    void SwitchTool();

protected:
    virtual void BeginPlay() override;
public:
    UPROPERTY(EditAnywhere, Replicated, BlueprintReadWrite)
    TArray<UToolEffect*> Tools;

    UPROPERTY(EditAnywhere, Replicated, BlueprintReadWrite)
    int32 CurrentToolIndex;

    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    virtual void TickComponent(float DeltaTime, enum ELevelTick TickType, 
        FActorComponentTickFunction* ThisTickFunction) override;
};  