// Fill out your copyright notice in the Description page of Project Settings.

#include "FaucetHeadPawnMovementComponent.h"
#include "Kismet/KismetSystemLibrary.h"
#include "FaucetHeadPawn.h"
void UFaucetHeadPawnMovementComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);    
    DOREPLIFETIME(UFaucetHeadPawnMovementComponent, OldAimDirection);
    DOREPLIFETIME(UFaucetHeadPawnMovementComponent, OldVelocity);
    DOREPLIFETIME(UFaucetHeadPawnMovementComponent, NewVelocity);
    DOREPLIFETIME(UFaucetHeadPawnMovementComponent, AimSwitchTime);
    DOREPLIFETIME(UFaucetHeadPawnMovementComponent, TurnTime);
	DOREPLIFETIME(UFaucetHeadPawnMovementComponent, NetAimDirection);
	DOREPLIFETIME(UFaucetHeadPawnMovementComponent, NetAimTarget);
	DOREPLIFETIME(UFaucetHeadPawnMovementComponent, NetAimTargetSocket);
	DOREPLIFETIME(UFaucetHeadPawnMovementComponent, GroundObject);
	DOREPLIFETIME(UFaucetHeadPawnMovementComponent, BaseGroundNormal);
	DOREPLIFETIME(UFaucetHeadPawnMovementComponent, bIsOnGround);   
	DOREPLIFETIME(UFaucetHeadPawnMovementComponent, bIsTouchingWall);
	DOREPLIFETIME(UFaucetHeadPawnMovementComponent, bIsWalkableTerrain);
	DOREPLIFETIME(UFaucetHeadPawnMovementComponent, WallNormal);
	DOREPLIFETIME(UFaucetHeadPawnMovementComponent, WallRunningTime);
    DOREPLIFETIME(UFaucetHeadPawnMovementComponent, AimOverrideTime);
}


bool UFaucetHeadPawnMovementComponent::CheckIsOnGround()
{
	FHitResult Hit;
    AFaucetHeadPawn* Pawn = Cast<AFaucetHeadPawn>(GetPawnOwner());
    if (!Pawn)
    {
        UE_LOG(LogTemp, Warning, TEXT("CheckIsOnGround: No valid owning pawn found"));
        return false; // Not a FaucetHeadPawn, do not update direction
    }
    USkeletalMeshComponent* Mesh=Pawn->GetMesh();
	if(!Mesh) return false;
	if(!Mesh->DoesSocketExist("LeftFootSocket") || !Mesh->DoesSocketExist("RightFootSocket")){
		UE_LOG(LogTemp, Warning, TEXT("Create sockets for feet"));
		return false;
	}
	FVector Left = Mesh->GetSocketLocation("LeftFootSocket");
	FVector Right = Mesh->GetSocketLocation("RightFootSocket");
	UE_LOG(LogTemp, VeryVerbose, TEXT("LeftFootSocket: %s, RightFootSocket: %s"), *Left.ToString(), *Right.ToString());
	FVector Stance=(Left.Z<=Right.Z)?Left:Right;
	FVector EndLeft=Mesh->GetSocketLocation("RaycastEnd_Left");
	FVector EndRight=Mesh->GetSocketLocation("RaycastEnd_Right");
	FVector EndStance=(EndLeft.Z<=EndRight.Z)?EndLeft:EndRight;
	FVector StartLeft=Mesh->GetSocketLocation("RaycastStart_Left");
	FVector StartRight=Mesh->GetSocketLocation("RaycastStart_Right");
	FVector StartStance=(StartLeft.Z<=StartRight.Z)?StartLeft:StartRight;
    FVector OffsetStance = (EndStance - Stance);
	OffsetStance = FVector(0,0,OffsetStance.Size()); // Ignore X and Y components, only use Z for vertical adjustment
	FVector EndStanceAdjusted = Stance + OffsetStance;
    if (bDebugRaycast) {
        DrawDebugLine(GetWorld(), StartStance, EndStance, FColor::Yellow, false, 1.0f, 0, 1.0f);
        DrawDebugSphere(GetWorld(), Stance, 10.0f, 12, FColor::Red, false, 1.0f);
	}
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(Pawn);
    Params.bTraceComplex = false;
	Params.bReturnPhysicalMaterial=false;
	// Perform the line trace
	Hit.bBlockingHit=false;
	bool bResult=GetWorld()->SweepSingleByChannel(Hit, StartStance, EndStanceAdjusted, FQuat::Identity, ECollisionChannel::ECC_GameTraceChannel1, FCollisionShape::MakeSphere(10.0f), Params);
	if(bResult && Hit.bBlockingHit){
        if (bDebugRaycast) {
            DrawDebugLine(GetWorld(), StartStance, EndStanceAdjusted, FColor::Green, false, 1.0f, 0, 1.0f);
            DrawDebugSphere(GetWorld(), Hit.ImpactPoint, 10.0f, 12, FColor::Blue, false, 1.0f);
        }
		FVector Foot = (Left.Z <= Right.Z) ? Left : Right;
        FVector Location=Pawn->GetActorLocation();
        // Adjust actor location if foot is below ground
		if(Foot.Z<Hit.ImpactPoint.Z) Pawn->SetActorLocation(FVector(Location.X, Location.Y, Location.Z+(Hit.ImpactPoint.Z-Foot.Z)+1.0f));
		this->BaseGroundNormal=Hit.ImpactNormal;
		this->GroundObject=Hit.GetActor();
		bIsOnGround=true;   
		bIsWalkableTerrain=CheckIsWalkableTerrain();
		return true;
	 }
    if (bDebugRaycast) {
        DrawDebugLine(GetWorld(), StartStance, EndStanceAdjusted, FColor::White, false, 1.0f, 0, 1.0f);
        DrawDebugSphere(GetWorld(), EndStanceAdjusted, 10.0f, 12, FColor::White, false, 1.0f);
    }
		this->BaseGroundNormal=FVector(0,0,1);
		this->GroundObject=nullptr;
		bIsOnGround=false;
		bIsWalkableTerrain=false;
		return false;
}
bool UFaucetHeadPawnMovementComponent::CheckIsWalkableTerrain()
{
	float CosWalkableFloorAngle=FMath::Cos(FMath::DegreesToRadians(MaxWalkableFloorAngle));
	FVector GravityDir=FVector(0,0,-1);
	FVector Normal=BaseGroundNormal.GetSafeNormal();
	return Normal.Dot(-GravityDir)>=CosWalkableFloorAngle;
}
bool UFaucetHeadPawnMovementComponent::CheckIsTouchingWall()
{
	FHitResult Hit;
    AFaucetHeadPawn* Pawn = Cast<AFaucetHeadPawn>(GetPawnOwner());
    if (!Pawn)
    {
        UE_LOG(LogTemp, Warning, TEXT("CheckIsTouchingWall: No valid owning pawn found"));
        return false; // Not a FaucetHeadPawn, do not update direction
    }
    if(!Pawn->GetMesh()){
        UE_LOG(LogTemp, Warning, TEXT("CheckIsTouchingWall: No mesh found on pawn"));
        return false;
	}
    if (bIsOnGround || Super::IsMovingOnGround()) {
        // If the pawn is on the ground, we don't want to check for walls
        bIsTouchingWall = false;
		return false;
    }
    if(!Pawn->GetMesh()->DoesSocketExist("RightFootSocket") || !Pawn->GetMesh()->DoesSocketExist("LeftFootSocket")){
        UE_LOG(LogTemp, Warning, TEXT("Create sockets for feet"));
        return false;
	}       
    FVector Start = Pawn->GetMesh()->GetSocketLocation("RightFootSocket") + FVector(0, 0, 50);
    FVector Start2 =Pawn->GetMesh()->GetSocketLocation("LeftFootSocket") + FVector(0, 0, 50);
    FVector Forward = (Pawn->GetMesh()->GetForwardVector()).GetSafeNormal();
	FVector Right = (Pawn->GetMesh()->GetRightVector()+Forward).GetSafeNormal();
    TArray<FVector> CastDirections({Forward, Right, -Right});
    TArray<FVector> Starts({0.5f*(Start+Start2), Start2, Start2});
    for(int i=0; i<CastDirections.Num(); i++){
        FVector Direction=CastDirections[i];
        FVector SweepStart=Starts[i];
        FVector SweepEnd = SweepStart + Direction * 100.0f; // Check some units ahead
        FCollisionQueryParams Params;
        Params.AddIgnoredActor(Pawn);
		Params.AddIgnoredActor(GroundObject);
        Params.bTraceComplex=true;
        Params.bReturnPhysicalMaterial=false;
        bool bResult=GetWorld()->LineTraceSingleByChannel(Hit, SweepStart, SweepEnd, ECC_Visibility, Params);
        if(bResult && Hit.bBlockingHit){
            WallNormal = Hit.ImpactNormal;
            bIsTouchingWall=Hit.bBlockingHit && (Hit.ImpactNormal.Z < 0.5f);//Make sure the wall is not a floor!
            if(bDebugRaycast){
                DrawDebugLine(GetWorld(), SweepStart, SweepEnd, FColor::Green, false, 1.0f, 0, 1.0f); 
			}
            if (bIsTouchingWall) {
                return true;
            }
        }
        else if(bDebugRaycast){ 
            DrawDebugLine(GetWorld(), SweepStart, SweepEnd, FColor::White, false, 1.0f, 0, 1.0f);
            DrawDebugSphere(GetWorld(), SweepEnd, 10.0f, 12, FColor::White, false, 1.0f);
        }
    }
    bIsTouchingWall = false;
    return false;
}
 FVector UFaucetHeadPawnMovementComponent::SetAimDirection(const FVector& NewDirection, float OverrideTime)
	{
        if(GetPawnOwner()){


                        AFaucetHeadPawn* Pawn=Cast<AFaucetHeadPawn>(GetPawnOwner());
                        if(!Pawn){
                            return AimDirection;
                        }
                        if(OverrideTime>0.0f){
                            AimOverrideTime=OverrideTime;
                        }
                        if(AimOverrideTime>0.0f){
                            return AimDirection;
                        }
		        
		                AimDirection = NewDirection.GetSafeNormal();
                        Pawn->ServerSetAimDirection(AimDirection, AimOverrideTime);
        }

		return AimDirection;
}
void UFaucetHeadPawnMovementComponent::TickComponent(float DeltaTime, enum ELevelTick TickType,
     FActorComponentTickFunction* ThisTickFunction)
	{
		Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
        if(AimOverrideTime>0.0f){
            AimOverrideTime-=DeltaTime;
            if(AimOverrideTime<0.0f) AimOverrideTime=0.0f;
        }
        AFaucetHeadPawn* Owner = Cast<AFaucetHeadPawn>(GetPawnOwner());
        if (!Owner)
        {
            return; // Not a FaucetHeadPawn, do not update direction
        }
        FVector CurrentVelocity = Owner->GetVelocity();
        double t= GetWorld()->GetTimeSeconds();
        if (CurrentVelocity.Size() > 0.0f){
            if(!CurrentVelocity.Rotation().Equals(OldVelocity.Rotation(), 0.01f))
            {
                // If the direction has changed significantly, update the old velocity
                OldVelocity = CurrentVelocity;
                TurnTime = t;
            }
        }
        if((t-TurnTime)*Owner->TurnSpeed<Owner->PowerSlideDistance)
        {
            PowerSlide(CurrentVelocity.GetSafeNormal(), (t-TurnTime)*Owner->TurnSpeed);
        }
        else{
            Owner->PowerSlideWeight = 0.0f; // Reset power slide weight if distance exceeded
        }

        USkeletalMeshComponent* Mesh = Owner->GetMesh();
        if(CurrentVelocity.Size() > 0.01f && Mesh)
        {
            FVector NewDirection;
            NewDirection=Mesh->GetComponentTransform().InverseTransformVector(CurrentVelocity.GetSafeNormal2D());
			FVector OldDirection = Mesh->GetComponentTransform().InverseTransformVector(OldVelocity.GetSafeNormal2D());
            if (!NewDirection.IsNearlyZero()) {
                    
                FVector InterpDirection = FMath::VInterpTo(OldDirection, NewDirection, DeltaTime, Owner->TurnSpeed);
                Mesh->AddLocalRotation(InterpDirection.Rotation());
            }
        }
        if(Mesh){
            if(bDebugAimDirectionSync && (AimDirection-NetAimDirection).Size()>0.01f){

                DrawDebugLine(GetWorld(), Mesh->GetSocketLocation("Tool"), Mesh->GetSocketLocation("Tool")+AimDirection*100.0f, FColor::Green, false, 1.0f, 0, 1.0f);
                DrawDebugLine(GetWorld(), Mesh->GetSocketLocation("Tool"), Mesh->GetSocketLocation("Tool")+NetAimDirection*100.0f, FColor::Red, false, 1.0f, 0, 1.0f);
            }
        }
        CheckIsOnGround();
        if(Super::IsMovingOnGround() && !bIsOnGround){
            if(this->CurrentFloor.HitResult.bBlockingHit){
                BaseGroundNormal=this->CurrentFloor.HitResult.ImpactNormal;
                GroundObject=this->CurrentFloor.HitResult.GetActor();
                bIsWalkableTerrain=CheckIsWalkableTerrain();
            }
        }

        CheckIsTouchingWall();
        if(bIsWalkableTerrain && IsMovingOnGround()){
            WallRunningTime=0.0f;
        }
        if(!bIsTouchingWall){
            WallRunningTime=0.0f;
        }
	}
	void UFaucetHeadPawnMovementComponent::PowerSlide(const FVector& Delta, float Distance)
	{
		AFaucetHeadPawn* Owner = Cast<AFaucetHeadPawn>(GetPawnOwner());
		
		if(!Owner)
		{
			return; // Not a FaucetHeadPawn, do not power slide
		}
		Owner->PowerSlide(Delta, Distance, OldVelocity);
	}	

