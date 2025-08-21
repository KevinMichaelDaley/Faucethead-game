// Fill out your copyright notice in the Description page of Project Settings.


#include "FaucetHeadPawn.h"
#include "FaucetHeadPawnMovementComponent.h"
#include "FaucetHeadPlayerController.h"
#include "GameFramework/PlayerController.h"
#include "Net/UnrealNetwork.h"
#include "GameFramework/GameStateBase.h"
#include "Kismet/GameplayStatics.h"
#include "FaucetHeadAnimInstanceBase.h"
#include "FaucetHeadGameplayInterfaces.h"

// Sets default values
AFaucetHeadPawn::AFaucetHeadPawn()
{
 	// Set this pawn to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	TimeSinceLastReplicateUpdate=9999.0f;
	bReplicateMovementManually=true;
	//AutoPossessPlayer = EAutoReceiveInput::Player0;
	// Set the default values for the pawn
	this->SetActorTickEnabled(true);
	this->SetActorEnableCollision(true);
	this->AnimationState = EAnimationState::Idle; // Set the default animation state
	this->TimeSinceLastSprintSound=5.0f;
	this->PowerSlideDistance = 200.0f; // Set the default power slide distance
	this->TurnSpeed = 3.0f; // Set the default turn speed
	this->bIsDashing = false; // Initialize dashing state
	this->bHasAirControl = true; // Initialize air control state
	this->PowerSlideWeight = 0.0f; // Initialize power slide weight
	this->PowerSlideAngle = 0.0f; // Initialize power slide angle
}
void AFaucetHeadPawn::ServerSetActorRotation_Implementation(const FRotator& NewRotation)
{
	SetActorRotation(NewRotation);
}
void AFaucetHeadPawn::AddForce(const FVector& Force)
{
	if (!HasAuthority())
	{

		ServerCharacterAddForce(Force);
	}
	UFaucetHeadPawnMovementComponent* MoveComp = Cast<UFaucetHeadPawnMovementComponent>(GetMovementComponent());
	if (!MoveComp)
	{
		UE_LOG(LogTemp, Warning, TEXT("AddForce: No MovementComponent found!"));
		return;
	}
	MoveComp->AddForce(Force);
}
void AFaucetHeadPawn::ServerCharacterAddForce_Implementation(const FVector& Force)
{
	UFaucetHeadPawnMovementComponent* MoveComp = Cast<UFaucetHeadPawnMovementComponent>(GetMovementComponent());
	if(!MoveComp){
		UE_LOG(LogTemp, Warning, TEXT("ServerCharacterAddForce: No MovementComponent found!"));
		return;
	}
	MoveComp->AddForce(Force);
}
void AFaucetHeadPawn::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AFaucetHeadPawn, bNetIsDashing);
	DOREPLIFETIME(AFaucetHeadPawn, NetAnimationState);
	//DOREPLIFETIME(AFaucetHeadPawn, TimeSinceLastSprintSound);
}
// Called when the game starts or when spawned
void AFaucetHeadPawn::BeginPlay()
{
	Super::BeginPlay();
	this->SetActorTickEnabled(true);
	this->SetActorEnableCollision(true);
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		// Set the controller's view target to this pawn
		PC->SetViewTarget(this);	
		ServerPossess();
	}
	this->PreviousPos=GetActorLocation();
	this->PreviousPosTime=GetWorld()->GetTimeSeconds();
	this->SnapshotPos=GetActorLocation();
	this->SnapshotPosTime=GetWorld()->GetTimeSeconds();
	this->bUseControllerRotationPitch=false;
	this->bUseControllerRotationRoll=false;
	this->bUseControllerRotationYaw=false;
	TimeSinceLastForcedVelocityUpdate=99999.0f;
}
void AFaucetHeadPawn::ServerPossess_Implementation()
{
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->Possess(this);
	}
}
void AFaucetHeadPawn::ServerSetAimDirection_Implementation(const FVector& NewAimDirection, float OverrideTime)
{
	UFaucetHeadPawnMovementComponent* MoveComp=Cast<UFaucetHeadPawnMovementComponent>(GetMovementComponent());
	if(MoveComp){
		MoveComp->NetAimDirection=NewAimDirection;
		MoveComp->AimOverrideTime=OverrideTime;
	}
}
void AFaucetHeadPawn::ServerSetIsDashing_Implementation(bool NewIsDashing)
{
	bNetIsDashing = NewIsDashing;
	bIsDashing=NewIsDashing;
}
void AFaucetHeadPawn::ServerSetAnimationState_Implementation(EAnimationState NewAnimationState)
{
	NetAnimationState = NewAnimationState;
	AnimationState=NewAnimationState;
}
void AFaucetHeadPawn::ServerSetAimTarget_Implementation(USceneComponent* NewAimTarget, FName NewAimTargetSocket)
{
	UFaucetHeadPawnMovementComponent* MoveComp=Cast<UFaucetHeadPawnMovementComponent>(GetMovementComponent());
	if(MoveComp){
		MoveComp->NetAimTarget=NewAimTarget;
		MoveComp->NetAimTargetSocket=NewAimTargetSocket;
	}
}
void AFaucetHeadPawn::ServerAddImpulse_Implementation(const FVector_NetQuantize10& DeltaVelocity_, const FVector_NetQuantize10& CurrentVelocity_,bool bOverride)
{
	FVector DeltaVelocity=FVector(DeltaVelocity_.X,DeltaVelocity_.Y,DeltaVelocity_.Z);
	FVector CurrentVelocity=FVector(CurrentVelocity_.X,CurrentVelocity_.Y,CurrentVelocity_.Z);
	FVector Vel=GetCharacterMovement()->Velocity;
	FVector VelocityNew=CurrentVelocity+DeltaVelocity;
	if(bOverride){
		VelocityNew=DeltaVelocity;
	}
	if((Vel-CurrentVelocity).Size()>0.1f){
		UFaucetHeadPawnMovementComponent* MoveComp=Cast<UFaucetHeadPawnMovementComponent>(GetMovementComponent());
		if(!MoveComp){
			UE_LOG(LogTemp, Warning, TEXT("ServerAddImpulse: No MovementComponent found!"));
			return;
		}
		UE_LOG(LogTemp, Warning, TEXT("ServerAddImpulse: Significant velocity change detected. CurrentVelocity: %s, Pawn Velocity: %s"), *CurrentVelocity.ToString(), *Vel.ToString());
	}
	LaunchCharacter(bOverride?VelocityNew:VelocityNew-Velocity, bOverride,bOverride);
}
void AFaucetHeadPawn::UpdateCharacterPositionVelocityRotation_Implementation(const FVector_NetQuantize10& NewPosition, const FVector_NetQuantize10& NewVelocity, const FVector_NetQuantizeNormal& NewForward, const FVector_NetQuantizeNormal& NewUp, const FVector_NetQuantizeNormal& NewAimDirection)
{
	if(HasAuthority()){
		return;
	}
	UE_LOG(LogTemp, Verbose, TEXT("UpdateCharacterPositionVelocityRotation: NewPosition: %s, NewVelocity: %s, NewForward: %s, NewUp: %s"), *NewPosition.ToString(), *NewVelocity.ToString(), *NewForward.ToString(), *NewUp.ToString());
	UE_LOG(LogTemp, Verbose, TEXT("Current Position: %s, Current Velocity: %s, Current Forward: %s, Current Up: %s"), *GetActorLocation().ToString(), *Velocity.ToString(), *GetActorForwardVector().ToString(), *GetActorUpVector().ToString());
	UE_LOG(LogTemp, Verbose, TEXT("Position Diff: %s, Velocity Diff: %s"), *(NewPosition-GetActorLocation()).ToString(), *(NewVelocity-Velocity).ToString());
	UE_LOG(LogTemp, Verbose, TEXT("Position Diff Size: %f, Velocity Diff Size: %f"), (NewPosition-GetActorLocation()).Size(), (NewVelocity-Velocity).Size());
	FVector OldPosition=GetActorLocation();
	FVector OldVelocity=Velocity;
	FRotator OldRotation=GetActorRotation();
	UFaucetHeadPawnMovementComponent* MoveComp=Cast<UFaucetHeadPawnMovementComponent>(GetMovementComponent());
	if(!MoveComp){
		UE_LOG(LogTemp, Warning, TEXT("UpdateCharacterPositionVelocityRotation: No MovementComponent found!"));
		return;
	}
	/*MoveComp->NetAimDirection=NewAimDirection;
	LaunchCharacter(NewVelocity, true, true);
	FVector Right=FVector::CrossProduct(NewUp, NewForward);
	FMatrix RotationMatrix;
	RotationMatrix.SetAxes(&NewForward, &Right, &NewUp);
	SetActorRotation(RotationMatrix.Rotator());*/
	float PositionDiff=(NewPosition-OldPosition).Size();
	float VelocityDiff=(NewVelocity-OldVelocity).Size();
	float RotationDiff=(GetActorRotation()-OldRotation).GetNormalized().GetManhattanDistance(FRotator(0,0,0));
	TimeSinceLastForcedVelocityUpdate=99999.0f;
	if(PositionDiff>2.0f || VelocityDiff>2.0f || RotationDiff>5.0f){
		UE_LOG(LogTemp, Warning, TEXT("Significant correction applied to pawn %s: PositionDiff=%f, VelocityDiff=%f, RotationDiff=%f"), *GetName(), PositionDiff, VelocityDiff, RotationDiff);
	}
	if(PositionDiff>0.05f && VelocityDiff>0.05f && RotationDiff>0.05f && bDebugNetworkSync){

		UKismetSystemLibrary::DrawDebugCapsule(
			GetWorld(),
			OldPosition,
			300.0f,
			100.0f,
			OldRotation, // No rotation for this example
			FColor::Red,
			1.0f,
			10.0f
		);
	}
}
void AFaucetHeadPawn::SetImpulseCharacterNetworked(const FVector& LaunchVelocity, const FVector& CurrentVelocity, bool bOverride)
{
	
	FVector_NetQuantize10 DeltaVelocityQuantized=FVector_NetQuantize10(LaunchVelocity);
	FVector_NetQuantize10 CurrentVelocityQuantized=FVector_NetQuantize10(CurrentVelocity);
	if(!HasAuthority()){
		ServerAddImpulse(DeltaVelocityQuantized, CurrentVelocityQuantized, bOverride);
		LaunchCharacter(LaunchVelocity, bOverride, bOverride);
	}
	else{
		LaunchCharacter(LaunchVelocity, bOverride, bOverride);
	}
}

void AFaucetHeadPawn::ServerStopJumping_Implementation()
{

}
void AFaucetHeadPawn::ServerJump_Implementation()
{
}
void AFaucetHeadPawn::PowerSlide(const FVector& Delta, float Distance, FVector other)
{
	PowerSlideWeight = 1.0f-FMath::Clamp(Distance /PowerSlideDistance, 0.0f, 1.0f);
	PowerSlideAngle = FMath::Acos(Delta.GetSafeNormal2D().Dot(other.GetSafeNormal2D()));
	// Apply the power slide effect based on the weight
}
void AFaucetHeadPawn::ServerLaunchCharacterOnce_Implementation(const FVector& LaunchVelocity, bool bOverride)
{
		LaunchCharacter(LaunchVelocity, bOverride, bOverride);
}
void AFaucetHeadPawn::LaunchCharacterOnce(const FVector& LaunchVelocity, bool bOverride)
{
		if(!HasAuthority()){
			ServerLaunchCharacterOnce(LaunchVelocity, bOverride);
		}

		LaunchCharacter(LaunchVelocity, bOverride, bOverride);
}
// Called every frame
void AFaucetHeadPawn::Tick(float DeltaTime)
{
	

	Super::Tick(DeltaTime);
	TimeSinceLastReplicateUpdate+=DeltaTime;
	float t=GetWorld()->GetTimeSeconds();
	if(t>=this->SnapshotPosTime+0.2f){
		this->PreviousPosTime=this->SnapshotPosTime;
		this->SnapshotPosTime=t;
		this->PreviousPos=this->SnapshotPos;
		this->SnapshotPos=GetActorLocation();
	}
	if(t>=this->PreviousPosTime2+1.0f){
		this->PreviousPosTime2=t;
		this->PreviousPos2=this->SnapshotPos;
	}
	if(!GetMovementComponent()->IsMovingOnGround()){
		if(EAnimationState::Running==this->AnimationState){
			this->AnimationState=EAnimationState::Falling;
		}
	}
	if(!GetMovementComponent()->IsMovingOnGround()){
		if(Velocity.Z<-20.0f)
			this->AnimationState=EAnimationState::Falling;
		else
			this->AnimationState=EAnimationState::Jumping;
	}
	else if(Velocity.Size2D()<1.0f){
		FVector PreviousVel=(this->PreviousPos-this->PreviousPos2)/(this->PreviousPosTime-this->PreviousPosTime2+1e-5);
		if(PreviousVel.Size2D()>1.0f){
			this->AnimationState=EAnimationState::Stopping;
		}
		else{
			this->AnimationState=EAnimationState::Idle;
		}
	}
	else{
		this->AnimationState=EAnimationState::Running;
	}
	if(!GetController() || !GetController()->IsLocalController()){
		UFaucetHeadPawnMovementComponent* MoveComp=Cast<UFaucetHeadPawnMovementComponent>(GetMovementComponent());
		if(MoveComp){
			MoveComp->AimDirection=MoveComp->NetAimDirection;
			MoveComp->AimTarget=MoveComp->NetAimTarget;
			MoveComp->AimTargetSocket=MoveComp->NetAimTargetSocket;
			if(MoveComp->NetAimTarget){
				FVector AimTargetLocation;
				USkeletalMeshComponent* MeshTarget=Cast<USkeletalMeshComponent>(MoveComp->NetAimTarget);
				if(MeshTarget && MoveComp->NetAimTargetSocket!=NAME_None){
					AimTargetLocation=MeshTarget->GetSocketLocation(MoveComp->NetAimTargetSocket);
				}
				else{
					AimTargetLocation=MoveComp->NetAimTarget->GetComponentLocation();
				}
				FVector NewAimDirection=(AimTargetLocation-GetMesh()->GetSocketLocation("Tool")).GetSafeNormal();
				FVector AimInterp=FMath::RInterpTo(MoveComp->AimDirection.Rotation(), NewAimDirection.Rotation(), DeltaTime, 10.0f).Vector();
				if(MoveComp->AimOverrideTime<=0.0f){
					MoveComp->AimDirection=AimInterp;
				}
			}
			else{
				MoveComp->AimDirection=MoveComp->NetAimDirection;
			}
		}
		bIsDashing=bNetIsDashing;
		AnimationState=NetAnimationState;
	}
	else{
		bNetIsDashing=bIsDashing;
		NetAnimationState=AnimationState;
		UFaucetHeadPawnMovementComponent* MoveComp=Cast<UFaucetHeadPawnMovementComponent>(GetMovementComponent());
		if(MoveComp){
	 	if(MoveComp->AimTarget){
			FVector AimTargetLocation;
			USkeletalMeshComponent* MeshTarget=MoveComp->AimTarget->GetOwner()->GetComponentByClass<USkeletalMeshComponent>();
			if(MeshTarget && MoveComp->AimTargetSocket!=NAME_None){
				AimTargetLocation=MeshTarget->GetSocketLocation(MoveComp->AimTargetSocket);
			}
			else{
				AimTargetLocation=MoveComp->AimTarget->GetComponentLocation();
			}
				FVector NewAimDirection=(AimTargetLocation-GetMesh()->GetSocketLocation("Tool")).GetSafeNormal();
				FVector AimInterp=FMath::RInterpTo(MoveComp->AimDirection.Rotation(), NewAimDirection.Rotation(), DeltaTime, 10.0f).Vector();
				if(MoveComp->AimOverrideTime<=0.0f){
					MoveComp->AimDirection=AimInterp;
				};
				MoveComp->NetAimTarget=MoveComp->AimTarget;
				MoveComp->NetAimTargetSocket=MoveComp->AimTargetSocket;
		}
		MoveComp->NetAimDirection=MoveComp->AimDirection;
		ServerSetAnimationState(this->AnimationState);
		}
	}
	FVector PreviousVel=(this->PreviousPos-this->PreviousPos2)/(this->PreviousPosTime-this->PreviousPosTime2+1e-5);
	if(GetActorForwardVector().Dot(PreviousVel.GetSafeNormal())>0.9f){
		if(PreviousVel.Size()<2000.0f){
			if(Velocity.Size()>2001.0f){
				if(TimeSinceLastSprintSound>4.0f){
					TimeSinceLastSprintSound=0.0f;
					UGameplayStatics::PlaySoundAtLocation(GetWorld(), DashSound, GetActorLocation());
				}	
			}
		}
	}
	TimeSinceLastSprintSound+=DeltaTime;
}
float AFaucetHeadPawn::GetAverageForwardSpeed(){
	USkeletalMeshComponent* MeshComp=GetComponentByClass<USkeletalMeshComponent>();
	if(!MeshComp)
		return 0.0f;
	return (SnapshotPos-PreviousPos).Dot(MeshComp->GetForwardVector())/(SnapshotPosTime-PreviousPosTime+1e-5);
}

FVector AFaucetHeadPawn::GetTurnAngle(){
	USkeletalMeshComponent* MeshComp=GetComponentByClass<USkeletalMeshComponent>();
	if(!MeshComp)
		return FVector::ZeroVector;
	FVector AverageForward=(SnapshotPos-PreviousPos2).GetSafeNormal();
	return MeshComp->GetComponentTransform().InverseTransformVectorNoScale(AverageForward);
}
bool AFaucetHeadPawn::HasAirControl() const
	{
		return bHasAirControl;
	}
void AFaucetHeadPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	AFaucetHeadPlayerController* PlayerController = Cast<AFaucetHeadPlayerController>(GetController());
	if (PlayerController)
	{
		PlayerController->SetupPlayerInputComponent(PlayerInputComponent);
	}
}
void AFaucetHeadPawn::FindNextTarget(float TargetRange, float DotProductMin){
	if(GetController()!=GetWorld()->GetFirstPlayerController()){
		return;
	}
	UFaucetHeadPawnMovementComponent* MoveComp=Cast<UFaucetHeadPawnMovementComponent>(GetMovementComponent());
	if(!MoveComp){
		UE_LOG(LogTemp, Warning, TEXT("FindNextTarget: No MovementComponent found!"));
		return;
	}
	if(!GetMesh()){
		UE_LOG(LogTemp, Warning, TEXT("FindNextTarget: No Mesh found!"));
		return;
	}
	if(!GetMesh()->DoesSocketExist("Tool")){
		UE_LOG(LogTemp, Warning, TEXT("FindNextTarget: No Tool socket found on Mesh!"));
		return;
	}
	FVector ComponentLocation = GetMesh()->GetSocketLocation("Tool");
	TArray<FOverlapResult> Overlaps;
	FCollisionShape Sphere = FCollisionShape::MakeSphere(TargetRange);
	bool bHasOverlaps = GetWorld()->OverlapMultiByChannel(Overlaps, ComponentLocation, FQuat::Identity, ECC_PhysicsBody, Sphere);
	float DotProductMax=5.0f;
	USceneComponent* NextTarget=nullptr;
	FName NextTargetSocketName=NAME_None;
	if (bHasOverlaps)
	{
		for (auto& Overlap : Overlaps)
		{
			UPrimitiveComponent* PrimComp = Overlap.GetComponent();
			if(PrimComp->GetOwner())
			{

				AActor* AimTargetActor=PrimComp->GetOwner();
				if(!AimTargetActor) continue;
				if(AimTargetActor==this) continue;
				USkeletalMeshComponent* MeshWithSockets=Cast<USkeletalMeshComponent>(PrimComp);
				if(MeshWithSockets){
					for(const FName& Socket: MeshWithSockets->GetAllSocketNames()){
						FString SocketNameString=Socket.ToString();
						if(SocketNameString.Find("TARGET_")!=0){
							continue;
						}
						FVector SocketLocation = MeshWithSockets->GetSocketLocation(Socket);
						FVector Offset=(SocketLocation-ComponentLocation).GetSafeNormal();
						
						float DotProduct=Offset.Dot(MoveComp->AimDirection);
						if(DotProduct<DotProductMin) continue;
						FHitResult OutHit;
						bool bBlocked=GetWorld()->LineTraceSingleByChannel(OutHit, Overlap.GetActor()->GetActorLocation(), SocketLocation, ECC_Visibility);
						if(bBlocked){
							continue;
						}
						if(DotProduct>DotProductMax)
						{

								if(PrimComp==MoveComp->AimTarget){
									if(Socket==MoveComp->AimTargetSocket){
										continue;
									}
								}
								DotProductMax=DotProduct;
								NextTarget=PrimComp;
								NextTargetSocketName=Socket;
								continue;
							}	
					}
				}
				for(auto& AComp: AimTargetActor->GetComponents()){
					if(!AComp->IsA<USceneComponent>()) continue;
					USceneComponent* Comp=Cast<USceneComponent>(AComp);
					if(Comp==MoveComp->AimTarget) continue;
					if(!Comp->Implements<UTargetable>()) continue;
					FVector Offset=(Comp->GetComponentLocation()-ComponentLocation).GetSafeNormal();
					float DotProduct=Offset.Dot(MoveComp->AimDirection);
					if(DotProduct<DotProductMin) continue;
					FHitResult OutHit;
					bool bBlocked=GetWorld()->LineTraceSingleByChannel(OutHit, Overlap.GetActor()->GetActorLocation(), Comp->GetComponentLocation()-Offset*Comp->GetComponentScale(), ECC_Visibility);
					if(DotProduct>DotProductMax && !bBlocked)
					{
						DotProductMax=DotProduct;
						NextTarget=Comp;
					}
				}
			}
		}
	}
	if(NextTarget){
		MoveComp->AimTarget=NextTarget;
		MoveComp->AimTargetSocket=NextTargetSocketName;	
		ServerSetAimTarget(NextTarget, NextTargetSocketName);
	}
}
void AFaucetHeadPawn::LockAimToTarget(){
	FindNextTarget();
}
void AFaucetHeadPawn::UnlockAim(){
	UFaucetHeadPawnMovementComponent* MoveComp=Cast<UFaucetHeadPawnMovementComponent>(GetMovementComponent());
	if(!MoveComp){
		UE_LOG(LogTemp, Warning, TEXT("UnlockAim: No MovementComponent found!"));
		return;	
	}
	MoveComp->NetAimTarget=nullptr;
}
void AFaucetHeadPawn::SwitchTarget(){
	FindNextTarget();
}
