// Fill out your copyright notice in the Description page of Project Settings.

#include "FaucetHeadPlayerController.h"
#include "FaucetHeadToolsComponent.h"
        AFaucetHeadPlayerController::AFaucetHeadPlayerController()
    {
        // Set this controller to call Tick() every frame.  You can turn this off to        
        // improve performance if you don't need it.
        PrimaryActorTick.bCanEverTick = true;
    }

    // Called when the game starts or when spawned
    void   AFaucetHeadPlayerController::BeginPlay()
    {
        Super::BeginPlay();
        // Set the view target to the controlled pawn 
        if (AFaucetHeadPawn* ControlledPawn = Cast<AFaucetHeadPawn>(GetPawn()))
        {
            SetViewTarget(ControlledPawn);
        }
        else
        {
            UE_LOG(LogTemp, Warning, TEXT("FaucetHeadPlayerController: No controlled pawn found"));
        }
    }
    // Called every frame
    void   AFaucetHeadPlayerController::Tick(float DeltaTime)
    {
        Super::Tick(DeltaTime);
        // Update the view target if necessary
        if (AFaucetHeadPawn* ControlledPawn = Cast<AFaucetHeadPawn>(GetPawn()))
        {
            SetViewTarget(ControlledPawn);
        }
        if(!HasAuthority()){
            return;
        }
    }   
// Called to bind functionality to input
void   AFaucetHeadPlayerController::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{

    if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
    {
        if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
        {
            Subsystem->AddMappingContext(DefaultMappingContext, 0); // Add your Input Mapping Context

            EnhancedInputComponent->BindAction(IA_Move, ETriggerEvent::Triggered, this, &AFaucetHeadPlayerController::Move);
            EnhancedInputComponent->BindAction(IA_Look, ETriggerEvent::Triggered, this, &AFaucetHeadPlayerController::Look);
            EnhancedInputComponent->BindAction(IA_Jump, ETriggerEvent::Triggered, this, &AFaucetHeadPlayerController::Jump);
            EnhancedInputComponent->BindAction(IA_Sprint, ETriggerEvent::Started, this, &AFaucetHeadPlayerController::Sprint);
            EnhancedInputComponent->BindAction(IA_Sprint, ETriggerEvent::Completed, this, &AFaucetHeadPlayerController::StopSprinting);
            EnhancedInputComponent->BindAction(IA_Fire, ETriggerEvent::Started, this, &AFaucetHeadPlayerController::Fire);
            EnhancedInputComponent->BindAction(IA_Fire, ETriggerEvent::Completed, this, &AFaucetHeadPlayerController::StopFire);
			EnhancedInputComponent->BindAction(IA_Lock, ETriggerEvent::Started, this, &AFaucetHeadPlayerController::LockTarget);
            EnhancedInputComponent->BindAction(IA_Lock, ETriggerEvent::Completed, this, &AFaucetHeadPlayerController::UnlockTarget);
            EnhancedInputComponent->BindAction(IA_SwitchTarget, ETriggerEvent::Triggered, this, &AFaucetHeadPlayerController::SwitchTarget);
            EnhancedInputComponent->BindAction(IA_SwitchTool, ETriggerEvent::Triggered, this, &AFaucetHeadPlayerController::SwitchTool);
        }
        else
        {
			UE_LOG(LogTemp, Warning, TEXT("FaucetHeadPlayerController: No Enhanced Input Local Player Subsystem found"));
        }
    }
}
void AFaucetHeadPlayerController::Move(const FInputActionValue& AxisValue) {
    FVector2D Axis2D = AxisValue.Get<FVector2D>();

    AFaucetHeadPawn* ControlledPawn = Cast<AFaucetHeadPawn>(GetPawn());
    if (!ControlledPawn)
    {
        UE_LOG(LogTemp, Warning, TEXT("FaucetHeadPlayerController: No controlled pawn found"));
        return;
    }
    UFaucetHeadPawnMovementComponent* PawnMovement = Cast<UFaucetHeadPawnMovementComponent>(ControlledPawn->GetMovementComponent());
    if (!PawnMovement) {
        UE_LOG(LogTemp, Warning, TEXT("FaucetHeadPlayerController: No movement component found"));
        return;
    }
    if (!PawnMovement->IsWalkableTerrain() && !PawnMovement->IsTouchingWall()) {
        UE_LOG(LogTemp, Verbose, TEXT("FaucetHeadPlayerController: Pawn is not on walkable terrain or touching wall"));
        FVector UpVector = ControlledPawn->GetActorUpVector();
        FVector InterpolatedUp = UKismetMathLibrary::VInterpTo(ControlledPawn->GetActorUpVector(), FVector(0, 0, 1), GetWorld()->GetDeltaSeconds(), 5.0f);
        ControlledPawn->SetActorRotation(UKismetMathLibrary::MakeRotFromXZ(ControlledPawn->GetActorForwardVector(), InterpolatedUp));
        return;
    }
    bool bWallRun = false;
    if (!PawnMovement->IsWalkableTerrain()) {
        PawnMovement->WallRunningTime += GetWorld()->GetDeltaSeconds();
        if (PawnMovement->WallRunningTime > 0.25f && PawnMovement->Velocity.Size() < ControlledPawn->MovementSpeed * 0.5f) {
            PawnMovement->WallRunningTime = 0.0f;
            bWallRun = false;
            ControlledPawn->LaunchCharacterOnce(FVector(0, 0, -1), true);
            ControlledPawn->AnimationState = EAnimationState::Falling;
			ControlledPawn->ServerSetAnimationState(EAnimationState::Falling);
            UE_LOG(LogTemp, Verbose, TEXT("FaucetHeadPlayerController: Stopped wall running due to low speed"));
            return;
        }
        else if (!PawnMovement->bIsTouchingWall) {
            PawnMovement->WallRunningTime = 0.0f;
            bWallRun = false;
            ControlledPawn->LaunchCharacterOnce(FVector(0, 0, -1), true);
            ControlledPawn->AnimationState = EAnimationState::Falling;
            return;
        }
        bWallRun = true;
        FRotator WallRotation = UKismetMathLibrary::MakeRotFromZ(PawnMovement->WallNormal);
        FRotator ActorRotation = ControlledPawn->GetActorRotation();
        FRotator InterpolatedRotation = UKismetMathLibrary::RInterpTo(ActorRotation, WallRotation, GetWorld()->GetDeltaSeconds(), 5.0f);
        ControlledPawn->SetActorRotation(InterpolatedRotation);
        ControlledPawn->ServerSetActorRotation(InterpolatedRotation);
    }
    else {
        bWallRun = false;
		FVector UpVector = ControlledPawn->GetActorUpVector();
        FVector FinalUpVector = PawnMovement->BaseGroundNormal;
		FVector InterpolatedUp = UKismetMathLibrary::VInterpTo(UpVector, FinalUpVector, GetWorld()->GetDeltaSeconds(), 5.0f);
		FRotator InterpolatedRotation = UKismetMathLibrary::MakeRotFromXZ(ControlledPawn->GetActorForwardVector(), InterpolatedUp);
		ControlledPawn->SetActorRotation(InterpolatedRotation);
		ControlledPawn->ServerSetActorRotation(InterpolatedRotation);
    }
    ControlledPawn->AnimationState=EAnimationState::Running;
    FVector Forward= ControlledPawn->GetActorForwardVector();
    FVector Right= ControlledPawn->GetActorRightVector();
    float SpeedScale= ControlledPawn->bIsDashing? ControlledPawn->MovementSpeed*4.0f : ControlledPawn->MovementSpeed;
    ControlledPawn->ServerSetIsDashing(ControlledPawn->bIsDashing);
    //Pawn->AddMovementInput(Forward*Axis2D.Y*SpeedScale+Right*Axis2D.X*SpeedScale);
    FVector MoveVectorWorld=Forward*Axis2D.Y*SpeedScale+Right*Axis2D.X*SpeedScale;
	FVector MoveVector = ControlledPawn->GetActorTransform().InverseTransformVectorNoScale(MoveVectorWorld);
    PawnMovement->WallNormal=PawnMovement->WallNormal.GetSafeNormal();
    if(bWallRun){
        UE_LOG(LogTemp, Verbose, TEXT("FaucetHeadPlayerController: WallNormal: %s"), *PawnMovement->WallNormal.ToString());
        MoveVector-=PawnMovement->WallNormal*MoveVector.Dot(PawnMovement->WallNormal);
    }
    UE_LOG(LogTemp, VeryVerbose, TEXT("FaucetHeadPlayerController: MoveVector: %s"), *MoveVector.ToString());
    ControlledPawn->AddMovementInput(MoveVector.GetSafeNormal(), MoveVector.Size(),false);
    //Pawn->ServerAddImpulse(MoveVector, PawnMovement->Velocity, false);
}
void AFaucetHeadPlayerController::LockTarget(){
        AFaucetHeadPawn* ControlledPawn = Cast<AFaucetHeadPawn>(GetPawn());
        if (!ControlledPawn)
        {
            UE_LOG(LogTemp, Warning, TEXT("FaucetHeadPlayerController: No controlled pawn found"));
            return;
        }
        ControlledPawn->LockAimToTarget();
}
void AFaucetHeadPlayerController::Look(const FInputActionValue& AxisValue){
    AFaucetHeadPawn* ControlledPawn = Cast<AFaucetHeadPawn>(GetPawn());
    if (!ControlledPawn)
    {
        UE_LOG(LogTemp, Warning, TEXT("FaucetHeadPlayerController: No controlled pawn found"));
        return;
    }
    FVector LocalAim=AxisValue.Get<FVector>()* ControlledPawn->AimSpeed;
    FVector GlobalAim= ControlledPawn->GetActorTransform().TransformPosition(LocalAim+ ControlledPawn->GetActorUpVector()*1.0f);
    FVector NewAim= ControlledPawn->GetActorTransform().InverseTransformPosition(GlobalAim).GetSafeNormal();
    UFaucetHeadPawnMovementComponent* MoveComp=Cast<UFaucetHeadPawnMovementComponent>(ControlledPawn->GetMovementComponent());
    if(MoveComp){
        if(MoveComp->AimTarget){
            return;
        }
        MoveComp->AimDirection=NewAim;
        ControlledPawn->ServerSetAimDirection(MoveComp->AimDirection);
    }
}
void AFaucetHeadPlayerController::UnlockTarget(){
    AFaucetHeadPawn* ControlledPawn = Cast<AFaucetHeadPawn>(GetPawn());
    if (!ControlledPawn)
    {
        UE_LOG(LogTemp, Warning, TEXT("FaucetHeadPlayerController: No controlled pawn found"));
        return;
    }
    ControlledPawn->UnlockAim();
}
void AFaucetHeadPlayerController::SwitchTarget(){
    AFaucetHeadPawn* ControlledPawn=Cast<AFaucetHeadPawn>(GetPawn());
    if (!ControlledPawn)
    {
        UE_LOG(LogTemp, Warning, TEXT("FaucetHeadPlayerController: No controlled pawn found"));
        return;
    }
    ControlledPawn->SwitchTarget();
}
	void   AFaucetHeadPlayerController::Sprint(){
        AFaucetHeadPawn* ControlledPawn = Cast<AFaucetHeadPawn>(GetPawn());
        if (!ControlledPawn)
        {
            UE_LOG(LogTemp, Warning, TEXT("FaucetHeadPlayerController: No controlled pawn found"));
            return;
        }
    // Check if the pawn is already dashing 
        ControlledPawn->bIsDashing=true;
        ControlledPawn->ServerSetIsDashing(ControlledPawn->bIsDashing);
	}
    void  AFaucetHeadPlayerController::StopSprinting(){
        AFaucetHeadPawn* ControlledPawn = Cast<AFaucetHeadPawn>(GetPawn());
        if (!ControlledPawn)
        {
            UE_LOG(LogTemp, Warning, TEXT("FaucetHeadPlayerController: No controlled pawn found"));
            return;
        }   
        ControlledPawn->bIsDashing=false;
        ControlledPawn->ServerSetIsDashing(ControlledPawn->bIsDashing);
    }
	void   AFaucetHeadPlayerController::Jump(){
        AFaucetHeadPawn* ControlledPawn = Cast<AFaucetHeadPawn>(GetPawn());
        if (!ControlledPawn)
        {
            UE_LOG(LogTemp, Warning, TEXT("FaucetHeadPlayerController: No controlled pawn found"));
            return;
        }
		///PawnMovement->DoJump(false);
        ///Pawn->ServerJump();
        UFaucetHeadPawnMovementComponent* Movement=Cast<UFaucetHeadPawnMovementComponent>(ControlledPawn->GetMovementComponent());
        if(!Movement){ 
            UE_LOG(LogTemp, Warning, TEXT("FaucetHeadPlayerController: No movement component found"));
            return; 
        }
        if(!Movement->IsMovingOnGround() && !Movement->IsTouchingWall()){
            return;
        }  
        ControlledPawn->AnimationState=EAnimationState::Jumping;
        ControlledPawn->ServerSetAnimationState(EAnimationState::Jumping);
        FVector JumpImpulse=FVector(0,0,1)* Movement->JumpZVelocity;
        if(Movement->IsTouchingWall() && !Movement->IsMovingOnGround()){
            JumpImpulse+=Movement->WallNormal* Movement->JumpZVelocity*0.5f;
        }
        ControlledPawn->SetImpulseCharacterNetworked(JumpImpulse, ControlledPawn->Velocity, false);

    }
    void AFaucetHeadPlayerController::Fire()
    {
        AFaucetHeadPawn* ControlledPawn = Cast<AFaucetHeadPawn>(GetPawn());
        if (!ControlledPawn)
        {
            UE_LOG(LogTemp, Warning, TEXT("FaucetHeadPlayerController: No controlled pawn found"));
            return;
        }
        // Implement firing logic here
        UE_LOG(LogTemp, Log, TEXT("Firing current tool!"));
        UFaucetHeadToolsComponent* ToolsComponent = GetPawn()->GetComponentByClass<UFaucetHeadToolsComponent>();
        if (ToolsComponent)
        {
            ToolsComponent->FireCurrentTool();
        }
        else
        {
            UE_LOG(LogTemp, Warning, TEXT("FaucetHeadPlayerController: No tools component found on controlled pawn"));
        }
    }
    void AFaucetHeadPlayerController::StopFire()
    {
        AFaucetHeadPawn* ControlledPawn = Cast<AFaucetHeadPawn>(GetPawn());
        if (!ControlledPawn)
        {
            UE_LOG(LogTemp, Warning, TEXT("FaucetHeadPlayerController: No controlled pawn found"));
            return;
        }
        // Implement logic to stop firing
        UE_LOG(LogTemp, Log, TEXT("Stopping fire!"));
        UFaucetHeadToolsComponent* ToolsComponent = GetPawn()->GetComponentByClass<UFaucetHeadToolsComponent>();
        if (ToolsComponent)
        {
            ToolsComponent->StopCurrentTool();
        }
    }
    void AFaucetHeadPlayerController::SwitchTool()
    {
        AFaucetHeadPawn* ControlledPawn = Cast<AFaucetHeadPawn>(GetPawn());
        if (!ControlledPawn)
        {
            UE_LOG(LogTemp, Warning, TEXT("FaucetHeadPlayerController: No controlled pawn found"));
            return;
        }
        // Implement logic to fire the current tool
        UE_LOG(LogTemp, Log, TEXT("Firing current tool!"));
        UFaucetHeadToolsComponent* ToolsComponent = GetPawn()->GetComponentByClass<UFaucetHeadToolsComponent>();
        if (ToolsComponent)
        {
            ToolsComponent->SwitchTool();
        }
    }