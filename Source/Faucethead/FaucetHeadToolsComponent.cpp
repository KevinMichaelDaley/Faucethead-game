#include "FaucetHeadToolsComponent.h"
#include "FaucetHeadPawn.h"
#include "FaucetHeadGameplayInterfaces.h"
UFaucetHeadToolsComponent::UFaucetHeadToolsComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
}

/*
void UMagnetMinusTool::TickComponent(float DeltaSeconds, enum ELevelTick TickType, FActorComponentTickFunction *ThisTickFunction)
{
    if (bIsActivated)
    {
        if(!Component)
        {
            UE_LOG(LogTemp, Warning, TEXT("MagnetMinusTool: Component is null"));
            return;
        }
        // Apply magnetic force to nearby metallic objects
        FVector ComponentLocation = Component->GetComponentLocation();
        TArray<FOverlapResult> Overlaps;
        FCollisionShape Sphere = FCollisionShape::MakeSphere(MagnetRange);
        bool bHasOverlaps = GetWorld()->OverlapMultiByChannel(Overlaps, ComponentLocation, FQuat::Identity, ECC_PhysicsBody, Sphere);
        if (bHasOverlaps)
        {
            for (auto &Overlap : Overlaps)
            {
                UPrimitiveComponent *PrimComp = Overlap.GetComponent();
                if (PrimComp && PrimComp->IsSimulatingPhysics())
                {
                    FVector Direction = ComponentLocation - PrimComp->GetComponentLocation();
                    if (Direction.IsNearlyZero())
                        continue;

                    if (PrimComp->GetOwner() == Component->GetOwner())
                    {
                        continue;
                    }
                    for (auto &ActorComp : PrimComp->GetOwner()->GetComponents())
                    {
                        USceneComponent *Comp = Cast<USceneComponent>(ActorComp);
                        if (!Comp)
                            continue;
                        FVector CompLocation = Comp->GetComponentLocation();
                        if ((CompLocation - ComponentLocation).Size() > MagnetRange + Comp->Bounds.SphereRadius)
                        {
                            continue;
                        }
                        bool MagnetPlus = Comp->Implements<UMagnetPlus>() || Comp->ComponentTags.Contains(FName(TEXT("MagnetPlus")));
                        bool MagnetMinus = Comp->Implements<UMagnetMinus>() || Comp->ComponentTags.Contains(FName(TEXT("MagnetMinus")));
                        bool Ferromagnetic = Comp->Implements<UFerroMagnet>() || Comp->ComponentTags.Contains(FName(TEXT("FerroMagnet")));
                        if (!Ferromagnetic && !MagnetPlus && !MagnetMinus)
                        {
                            UE_LOG(LogTemp, VeryVerbose, TEXT("MagnetMinusTool: Overlapped component %s is not magnetic"), *Comp->GetName());
                            continue;
                        }
                        else
                        {
                            UE_LOG(LogTemp, VeryVerbose, TEXT("MagnetMinusTool: Overlapped component %s IS magnetic"), *Comp->GetName());
                        }
                        float Distance = (Comp->GetComponentLocation() - ComponentLocation).Size();

                        FVector Direction2 = (Comp->GetComponentLocation() - ComponentLocation).GetSafeNormal();

                        AFaucetHeadPawn *Pawn = Cast<AFaucetHeadPawn>(Component->GetOwner());
                        if(Pawn){
                            if(Direction2.Dot(Pawn->AimDirection)<0.1f){
                                if(!PrimComp->ComponentTags.Contains(FName(TEXT("MagnetForceApplied")))){
                                    UE_LOG(LogTemp, VeryVerbose, TEXT("MagnetMinusTool: Component %s is not in front of the pawn, skipping"), *Comp->GetName());
                                    continue;
                                }
                            }
                        }
                        if (this->bGetRepelsMinus() && MagnetMinus)
                        {
                            Direction2 *= -1;
                        }
                        else if (!this->bGetRepelsMinus() && MagnetPlus)
                        {
                            Direction2 *= -1;
                        }
                        float DistanceMeters= Distance / 100.0f; // Convert to meters
                        float ForceMagnitude = MagnetStrength / (DistanceMeters * DistanceMeters); // Inverse square law
                        ForceMagnitude = FMath::Clamp(ForceMagnitude, 0.0f, MagnetStrength /0.001f/0.001f);
                        PrimComp->WakeAllRigidBodies();
                        if(DistanceMeters>2.0f){
                            PrimComp->AddForce(-Direction2 * ForceMagnitude  * 100.0f * 100.0f); 
                       }
                       else{
                            PrimComp->AddImpulse(-Direction2 * DistanceMeters  * 100.0f * 10.0f * DeltaSeconds); 
                       }
                        PrimComp->ComponentTags.Add(FName(TEXT("MagnetForceApplied")));
                        UE_LOG(LogTemp, VeryVerbose, TEXT("MagnetMinusTool: Applied force %f to component %s by magnet of strength %f"), ForceMagnitude, *Comp->GetName(), MagnetStrength);
                        if(PrimComp->IsSimulatingPhysics()==false)
                        {
                            UE_LOG(LogTemp, VeryVerbose, TEXT("MagnetMinusTool: Component %s is static, cannot apply force"), *Comp->GetName());
                        }
                        ACharacter* Character=Cast<ACharacter>(Component->GetOwner()->GetInstigator());
                        if (Character)
                        {
                                UE_LOG(LogTemp, VeryVerbose, TEXT("MagnetMinusTool: Applying launching force to character %s"), *Character->GetName());
                                UE_LOG(LogTemp, VeryVerbose, TEXT("MagnetMinusTool: Force = %f"), ForceMagnitude/Character->GetMesh()->GetMass());
                                Character->SetActorLocation(Character->GetActorLocation()+Direction2*1.0f,true);
                                Character->LaunchCharacter(Direction2 * MagnetStrength/DistanceMeters * 100.0f * 100.0f/Character->GetMesh()->GetMass()*DeltaSeconds, true, true);
                                AFaucetHeadPawn* Pawn=Cast<AFaucetHeadPawn>(Character);
                                if(Pawn){
                                    Pawn->AnimationState=EAnimationState::Jumping;
                                }
                        }
                        else{
                            UE_LOG(LogTemp, VeryVerbose, TEXT("MagnetMinusTool: Owner %s is not a character"), *Component->GetOwner()->GetInstigator()->GetName());
                            // Handle non-character owners
                            if(MagnetPlus || MagnetMinus){
                                Component->AddImpulse(Direction2 * MagnetStrength/DistanceMeters * 100.0f * 10.0f * DeltaSeconds); 
                            }
                        }
                        // TODO: Spawn an effect at the location of the magnetic interaction
                        // TODO: Play a sound at the location of the magnetic interaction
                    }
                }
            }
        }
    }
}*/
void UFaucetHeadToolsComponent::BeginPlay()
{
    Super::BeginPlay();
    Tools.Empty();
    AActor *Owner = GetOwner();
    TArray<UActorComponent *> Components = Owner->GetComponents().Array();
    for (UActorComponent *Comp : Components)
    {
        UToolEffect *Tool = Cast<UToolEffect>(Comp);
        if (Tool)
        {
            Tools.Add(Tool);
        }
    }
    CurrentToolIndex = 0;
    if (Tools.IsValidIndex(CurrentToolIndex))
    {
        USkeletalMeshComponent *Mesh = GetOwner()->GetComponentByClass<USkeletalMeshComponent>();
        UMaterialInstance *Material = Tools[CurrentToolIndex]->GetMaterialInstance();
        if (Material)
            Mesh->SetMaterial(0, Material);
    }
}

void UFaucetHeadToolsComponent::FireCurrentTool()
{
    if (Tools.IsValidIndex(CurrentToolIndex))
    {
        Tools[CurrentToolIndex]->Start(this);
        UE_LOG(LogTemp, VeryVerbose, TEXT("FaucetHeadToolsComponent: Fired tool %d"), CurrentToolIndex);
    }
}

void UFaucetHeadToolsComponent::StopCurrentTool()
{
    if (Tools.IsValidIndex(CurrentToolIndex))
    {
        Tools[CurrentToolIndex]->Stop();
        UE_LOG(LogTemp, VeryVerbose, TEXT("FaucetHeadToolsComponent: Stopped tool %d"), CurrentToolIndex);
    }
}

void UFaucetHeadToolsComponent::SwitchTool()
{
    if (Tools.Num() > 0)
    {
        bool bWasActivatedBeforeSwitch=false;
        if (Tools.IsValidIndex(CurrentToolIndex))
        {
            if(Tools[CurrentToolIndex])
            {
                if (Tools[CurrentToolIndex]->bIsActivated)
                {
                    Tools[CurrentToolIndex]->StopRPC();
                    bWasActivatedBeforeSwitch=true;
                }
            }
        }
        CurrentToolIndex = (CurrentToolIndex + 1) % Tools.Num();
        UE_LOG(LogTemp, VeryVerbose, TEXT("FaucetHeadToolsComponent: Switched to %s"), *Tools[CurrentToolIndex]->GetClass()->GetName());
        if (Tools.IsValidIndex(CurrentToolIndex))
        {
            if(!Tools[CurrentToolIndex])
            {
                UE_LOG(LogTemp, VeryVerbose, TEXT("FaucetHeadToolsComponent: Tool at index %d is null"), CurrentToolIndex);
                return;
            }
            USkeletalMeshComponent *Mesh = GetOwner()->GetComponentByClass<USkeletalMeshComponent>();
            UMaterialInstance *Material = Tools[CurrentToolIndex]->GetMaterialInstance();
            if (Material){
                Mesh->SetMaterial(0, Material);
            }
            if (bWasActivatedBeforeSwitch){
                Tools[CurrentToolIndex]->StartRPC(this);
            }
            else
            {
                UE_LOG(LogTemp, VeryVerbose, TEXT("FaucetHeadToolsComponent: No tools available to switch to"));
            }
        }
    }
}
void UFaucetHeadToolsComponent::TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
    if(!Tools.IsValidIndex(CurrentToolIndex))
        return;
    if(!Tools[CurrentToolIndex])
        return;
    if(Tools[CurrentToolIndex]->MaterialInstance)
    {
        USkeletalMeshComponent* Mesh=GetOwner()->GetComponentByClass<USkeletalMeshComponent>();
        if(Mesh)
        {
            if(Mesh->GetMaterial(0)!=Tools[CurrentToolIndex]->MaterialInstance)
            {
                Mesh->SetMaterial(0, Tools[CurrentToolIndex]->MaterialInstance);
            }
        }
    }

}
void UFaucetHeadToolsComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(UFaucetHeadToolsComponent, Tools);
    DOREPLIFETIME(UFaucetHeadToolsComponent, CurrentToolIndex);
}
void UToolEffect::StartRPC_Implementation(USceneComponent* comp) {
    this->Start(comp);
}
void UToolEffect::StopRPC_Implementation() {
    this->Stop();
}
     void UToolEffect::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
    {
        Super::GetLifetimeReplicatedProps(OutLifetimeProps);
        DOREPLIFETIME(UToolEffect, bIsActivated);
        DOREPLIFETIME(UToolEffect, AffectedComponents);
    }
     void AParticleActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
    {
        Super::GetLifetimeReplicatedProps(OutLifetimeProps);
        DOREPLIFETIME(AParticleActor, Velocity);
        DOREPLIFETIME(AParticleActor, Temperature);
        DOREPLIFETIME(AParticleActor, Pressure);
        DOREPLIFETIME(AParticleActor, MaxDistance);
        DOREPLIFETIME(AParticleActor, Origin);
    }