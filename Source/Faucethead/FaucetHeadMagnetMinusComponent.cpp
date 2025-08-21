 #include "FaucetHeadMagnetMinusComponent.h"
 #include "FaucetHeadGameplayInterfaces.h"
#include "GameFramework/Character.h"
#include "FaucetHeadPawn.h"
#include "Net/UnrealNetwork.h"
#include "FaucetHeadToolsComponent.h"
void UFaucetHeadMagnetMinusComponent::StartRPC_Implementation(){
    Start();
}
void UFaucetHeadMagnetMinusComponent::StopRPC_Implementation(){
    Stop();
}
  void UFaucetHeadMagnetMinusComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
    {
        Super::GetLifetimeReplicatedProps(OutLifetimeProps);
        DOREPLIFETIME(UFaucetHeadMagnetMinusComponent, bIsActivated);
        DOREPLIFETIME(UFaucetHeadMagnetMinusComponent, AffectedComponents);
    }
 void UFaucetHeadMagnetMinusComponent::TickComponent(float DeltaSeconds, enum ELevelTick TickType, FActorComponentTickFunction *ThisTickFunction){

            UE_LOG(LogTemp, VeryVerbose, TEXT("MagnetMinusTool: TickComponent"));
        if (bIsActivated && GetWorld() && GetOwner() && GetOwner()->GetInstigator())
        {
            // Apply magnetic force to nearby metallic objects
            FVector ComponentLocation = GetComponentLocation();
            TArray<FOverlapResult> Overlaps;
            FCollisionShape Sphere = FCollisionShape::MakeSphere(MagnetRange);
            bool bHasOverlaps = GetWorld()->OverlapMultiByChannel(Overlaps, ComponentLocation, FQuat::Identity, ECC_PhysicsBody, Sphere);
            FVector NewAimLocation=FVector::ZeroVector;
            FVector NetForce=FVector::ZeroVector;
            float NumAimLocations=0;
            FVector NetImpulseRepulsion=FVector::ZeroVector;
            FVector NetImpulseAttraction=FVector::ZeroVector;
            ACharacter* Character=Cast<ACharacter>(this->GetOwner()->GetInstigator());
            AFaucetHeadPawn* Pawn=Cast<AFaucetHeadPawn>(Character);
            bool bApplyImpulse=false;
            UE_LOG(LogTemp, VeryVerbose, TEXT("MagnetMinusTool: TickComponent found %d overlaps"), Overlaps.Num());
            if (bHasOverlaps)
            {
                for (auto &Overlap : Overlaps)
                {
                    UPrimitiveComponent *PrimComp = Overlap.GetComponent();
                    if (PrimComp)
                    {
                        FVector Direction = ComponentLocation - PrimComp->GetComponentLocation();
                        if (Direction.IsNearlyZero())
                            continue;

                        if (PrimComp->GetOwner() == GetOwner())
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
                            bool MagnetPlus = Comp->Implements<UMagnetPlus>() || Comp->ComponentTags.Contains(FName(TEXT("MagnetPlus"))) || Comp->IsA<UFaucetHeadMagnetPlusComponent>();
                            bool MagnetMinus = (Comp->Implements<UMagnetMinus>() && !Comp->Implements<UMagnetPlus>()) || Comp->ComponentTags.Contains(FName(TEXT("MagnetMinus"))) || (Comp->IsA<UFaucetHeadMagnetMinusComponent>() && !Comp->IsA<UFaucetHeadMagnetPlusComponent>());
                            bool Ferromagnetic = Comp->Implements<UFerroMagnet>() || Comp->ComponentTags.Contains(FName(TEXT("FerroMagnet")));
                            if(UToolEffect* Tool=Cast<UToolEffect>(Comp)){
                                if(!Tool->bIsActivated)
                                continue;//don't affect inactive tools
                            }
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
                            FVector
                            Direction2 = -(Comp->GetComponentLocation() - ComponentLocation).GetSafeNormal();//direction from target to source
                            float RepulsionFactor=1.0f;
                            if (this->bGetRepelsMinus() && MagnetMinus)
                            {       
                                RepulsionFactor=-1.0f;  //for gameplay reasons, we make same-polarity magnets repel less strongly than opposite-polarity magnets attract
                            }
                            else if (!this->bGetRepelsMinus() && MagnetPlus)
                            {
                                RepulsionFactor=-1.0f;
                            }
                            float Strength=MagnetStrength;
                            if(Cast<UFaucetHeadMagnetMinusComponent>(Comp)){
                                Strength*=Cast<UFaucetHeadMagnetMinusComponent>(Comp)->MagnetStrength;
                            }
                            else if(Cast<UFaucetHeadMagnetPlusComponent>(Comp)){
                                Strength*=Cast<UFaucetHeadMagnetPlusComponent>(Comp)->MagnetStrength;
                            }
                            float DistanceMeters= Distance / 100.0f; // Convert to meters
                            float ForceMagnitude = Strength / (DistanceMeters * DistanceMeters); // Inverse square law
                            ForceMagnitude = FMath::Clamp(ForceMagnitude, 0.0f, MagnetStrength /0.001f/0.001f);
                            float ImpulseMagnitude = MagnetStrength * (0.5f+DistanceMeters); //Use an impulse for very close objects to avoid instability and promote sticking
                            //we interpolate somewhat smoothly between the force and imoulse, otherwise it would be jarring
                            float T = FMath::Clamp((1.0f - DistanceMeters) / 1.0f, 0.5f, 1.0f)*2.0f-1.0f;
                            ForceMagnitude = ForceMagnitude* (1.0f - T);
                            ImpulseMagnitude = ImpulseMagnitude*T;
                           UFaucetHeadMagnetMinusComponent* MagnetComp=Cast<UFaucetHeadMagnetMinusComponent>(Comp);
                           if(MagnetComp){
                                ForceMagnitude*=MagnetComp->MagnetStrength;
                                ImpulseMagnitude*=MagnetComp->MagnetStrength;
                           }

                            FVector Forward=GetComponentRotation().Vector();
                            if(Pawn){
                                UFaucetHeadPawnMovementComponent* MoveComp=Cast<UFaucetHeadPawnMovementComponent>(Pawn->GetMovementComponent());
                                if(MoveComp){
                                    Forward=MoveComp->AimDirection; 
                                }
                            }
                            /*if(-Direction2.Dot(Forward)<0.0f){
                                if(!PrimComp->ComponentTags.Contains(FName(TEXT("MagnetForceApplied"))) && !this->AffectedComponents.Contains(PrimComp)){
                                    FVector Forward2=Comp->GetComponentRotation().Vector();
                                    if(MagnetComp && Forward2.Dot(Direction2)>0.0f){
                                        
                                    }
                                    else{
                                        UE_LOG(LogTemp, VeryVerbose, TEXT("MagnetMinusTool: Skipping application of force to component %s due to relative orientation"), *Comp->GetName());
                                        continue;
                                    }
                                }
                            }*/
                            PrimComp->WakeAllRigidBodies();
                            
                            if(T>1.0f){
                                PrimComp->AddForce(RepulsionFactor * Direction2 * ForceMagnitude  * 100.0f * 100.0f); 
                           }
                           else if(T>0.5f){
                                PrimComp->AddForce(RepulsionFactor * Direction2 * ForceMagnitude  * 100.0f * 100.0f-(1.0f-T)*100.0f*PrimComp->GetComponentVelocity()); 
                                PrimComp->AddImpulse(RepulsionFactor * Direction2 * ImpulseMagnitude*100.0f-1.0f*T*PrimComp->GetComponentVelocity(), NAME_None, true); 
                           }
                           else{
                                PrimComp->AddImpulse(RepulsionFactor * Direction2 * ImpulseMagnitude*100.0f-1.0f*PrimComp->GetComponentVelocity(), NAME_None, true); 
                           }
                            PrimComp->ComponentTags.Add(FName(TEXT("MagnetForceApplied")));
                            UE_LOG(LogTemp, VeryVerbose, TEXT("MagnetMinusTool: Applied force %f to component %s by magnet of strength %f"), ForceMagnitude, *Comp->GetName(), MagnetStrength);
                            if(PrimComp->IsSimulatingPhysics()==false)
                            {
                                UE_LOG(LogTemp, VeryVerbose, TEXT("MagnetMinusTool: Component %s is not simulating physics after applying force"), *Comp->GetName());
                            }
                            if(!this->AffectedComponents.Contains(PrimComp)){
                                AffectedComponents.Add(PrimComp);  
                            }
                            if(!bIsTool || !Character){
                                UPrimitiveComponent* Mesh=this->GetOwner()->GetComponentByClass<UPrimitiveComponent>();
                                if(Mesh)
                                {
                                    Mesh->ComponentTags.Add(FName(TEXT("MagnetForceApplied")));
                                    Mesh->WakeAllRigidBodies();
                                    Mesh->AddForce(RepulsionFactor * -Direction2 * ForceMagnitude  * 100.0f * 100.0f-1.0f*Mesh->GetComponentVelocity());
                                }
                            }
                             
                                else if (Character)
                                {
                                        FVector OldVelocity=Character->GetVelocity();
                                        if(Comp->IsSimulatingPhysics() || PrimComp->IsSimulatingPhysics()){
                                           if(PrimComp->GetMass()<0.5f*Character->GetMesh()->GetMass()){
                                                UE_LOG(LogTemp, Verbose, TEXT("MagnetMinusTool: Affected component %s is lighter than character %s, skipping launching"), *Comp->GetName(), *Character->GetName());
                                                continue; //don't let very light dynamic objects affect the player much
                                           }
                                        }
                                        FVector Force = RepulsionFactor * -Direction2 * ForceMagnitude * 100.0f * 100.0f;
                                        FVector Impulse = 100.0*100.0 * -Direction2 * RepulsionFactor * (100.0f+DistanceMeters)/FMath::Clamp(0.001f,1.0f,DistanceMeters*DistanceMeters) * Strength;

                                        if(Impulse.Size()<1.0f){
                                            Impulse=FVector::ZeroVector;//don't let small changes affect the player
                                            //they will jerk around the aim.
                                            continue;
                                        }
                                        if(MagnetComp){

                                            if(MagnetComp->bIsTool && !MagnetComp->bIsActivated){
                                                continue;
                                            }
                                        }
                                        
                                            UFaucetHeadPawnMovementComponent* MoveComp=Cast<UFaucetHeadPawnMovementComponent>(Pawn->GetMovementComponent());
                                            if(MoveComp){
                                                //float T2=FMath::Clamp((2.0f-DistanceMeters)/2.0f,0.5f,1.0f)*2.0f-1.0f;
                                                float T2=1.0f;
                                                NetForce+=Force*(1.0f-T2);
                                                if(RepulsionFactor<0.0f){
                                                    NetImpulseRepulsion+=RepulsionFactor*Impulse*T2/DistanceMeters/DistanceMeters; //we scale repulsion inversely with distance to make it feel better
                                                }
                                                else{
                                                    NetImpulseAttraction+=Impulse*T2;
                                                }
                                                NewAimLocation+=Comp->GetComponentLocation()*Impulse;
                                                NumAimLocations+=Impulse.Size();

                                                UE_LOG(LogTemp, VeryVerbose, TEXT("MagnetMinusTool: Adding launching force to character %s"), *Character->GetName());
                                                UE_LOG(LogTemp, VeryVerbose, TEXT("MagnetMinusTool: Force = %f"), Impulse.Size());
                                                bApplyImpulse=true;
                                            }
                                            else{
                                                UE_LOG(LogTemp, Warning, TEXT("MagnetMinusTool: No movement component found on pawn %s"), *Pawn->GetName());
                                            }
                                }           
                            }
                        }
                    }
                    
                if(bApplyImpulse==true){
                    UFaucetHeadPawnMovementComponent* MoveComp=Cast<UFaucetHeadPawnMovementComponent>(Pawn->GetMovementComponent());
                    if(!MoveComp){
                        UE_LOG(LogTemp, Warning, TEXT("MagnetMinusTool: No movement component found on pawn %s"), *Pawn->GetName());
                        return; 
                    }
                    MoveComp->AimTarget=nullptr;
                    MoveComp->AimTargetSocket=NAME_None;
                    MoveComp->NetAimTarget=nullptr;
                    MoveComp->NetAimTargetSocket=NAME_None;
                    //Pawn->AimTarget=this;
                    Pawn->AnimationState=EAnimationState::Jumping;
                    FVector OldVelocity=Pawn->GetVelocity();
                    //Pawn->ServerSetAimDirection(Pawn->AimDirection);
                    //Pawn->ServerSetAimTarget(this, NAME_None);
                    Pawn->ServerSetAnimationState(EAnimationState::Jumping);
                    FVector NetImpulseRepulsionScaled=NetImpulseRepulsion*0.001/Pawn->GetMesh()->GetMass();
                    FVector NetImpulseAttractionScaled=NetImpulseAttraction/Pawn->GetMesh()->GetMass();
                    FVector NetImpulseScaled=NetImpulseRepulsionScaled+NetImpulseAttractionScaled;
                    FVector NetAimDirection=NetImpulseScaled.GetSafeNormal();
                    FVector AimDirOld=MoveComp->AimDirection;
                    if(NetAimDirection.IsNearlyZero()){
                        NetAimDirection=MoveComp->AimDirection;
                    }
                     
                    if(MoveComp->IsMovingOnGround()){
                       MoveComp->SetMovementMode(EMovementMode::MOVE_Falling);
                       Pawn->AnimationState=EAnimationState::Falling;
                       Pawn->ServerSetAnimationState(EAnimationState::Falling);
                       Pawn->LaunchCharacterOnce(FVector::ZeroVector,true);
                       if(NetForce.Size()+NetImpulseRepulsionScaled.Size()+NetImpulseAttractionScaled.Size()>10.0f){
                           Pawn->SetActorLocation(Pawn->GetActorLocation()+FVector(0.0f,0.0f,0.5f),true);
                           if(NetAimDirection.GetSafeNormal().Z>0.5f){
                             MoveComp->GravityScale=0.1f; //if we are aiming mostly upwards, reduce gravity to allow easier vertical movement
                           }
                       }
                    }
                    MoveComp->SetAimDirection(NetAimDirection,1.0f);
                    Pawn->ServerSetAimTarget(nullptr, NAME_None);
                    NetImpulseScaled=FMath::Clamp(NetImpulseScaled.Size(),0.0f,300.0f)*NetImpulseScaled.GetSafeNormal();
                    Pawn->LaunchCharacterOnce(NetImpulseScaled, true);
                    UE_LOG(LogTemp, Verbose, TEXT("MagnetMinusTool: Launched character %s with impulse %s"), *Pawn->GetName(), *NetImpulseScaled.ToString());
                    //Pawn->ForceNetUpdate();
                }
                else{
                    UE_LOG(LogTemp, Verbose, TEXT("MagnetMinusTool: No impulse applied to character %s"), *Pawn->GetName());
                }
            }
        }
    }