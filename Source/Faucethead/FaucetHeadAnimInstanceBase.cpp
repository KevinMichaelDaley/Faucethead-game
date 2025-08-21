// Fill out your copyright notice in the Description page of Project Settings.
#include "FaucetHeadAnimInstanceBase.h"
#include "Kismet/KismetMathLibrary.h"
#include "FaucetHeadPawn.h"
#include "Kismet/GameplayStatics.h"

    UFaucetHeadAnimInstanceBase::UFaucetHeadAnimInstanceBase(const FObjectInitializer& ObjectInitializer)
        : Super(ObjectInitializer), Proxy(this)
    {
    }
    FFaucetHeadAnimInstanceBaseProxy::FFaucetHeadAnimInstanceBaseProxy(UAnimInstance* AnimInstance)
        : FAnimInstanceProxy(AnimInstance), Speed(0.0f), RunSpeed(0.0f), JumpHeight(0.0f), JumpBlendWeight(1.0f),
          JumpHeightLeft(0.0f), FallTime(0.0f), RunCurve(nullptr), Phase(0.0f),
          LeftFootLocation(FVector::ZeroVector), RightFootLocation(FVector::ZeroVector),
          Forward(FVector::ZeroVector), Right(FVector::ZeroVector), Up(FVector::ZeroVector),
          LeftFootRotation(FRotator::ZeroRotator), RightFootRotation(FRotator::ZeroRotator),
          LeftKneeLocation(FVector::ZeroVector), RightKneeLocation(FVector::ZeroVector),
          HeadLocation(FVector::ZeroVector), HeadRotation(FRotator::ZeroRotator)
    {
        Phase= 0.0f;
        Speed = 0.0f;
        GlobalTime = 0.0f;
        LKnee0 = FVector::ZeroVector;
        RKnee0 = FVector::ZeroVector;
        LFoot0 = FVector::ZeroVector;
        RFoot0 = FVector::ZeroVector;
        Head0 = FVector::ZeroVector;
        GlobalRotation = FRotator::ZeroRotator;
        AimRotation = FRotator::ZeroRotator;
        AnimationState = EAnimationState::Running; // Default to running state
        RunSpeed = 500.0f;
        JumpHeight = 200.0f; // Default jump height
        JumpBlendWeight = 1.0f; // Default jump blend weight
        JumpHeightLeft = JumpHeight; // Initialize jump height left
        FallTime = 0.0f; // Initialize fall time
    }
    void FFaucetHeadAnimInstanceBaseProxy::Update(float DeltaSeconds)
    {
        //UE_LOG(LogTemp, Verbose, TEXT("Update called with DeltaSeconds: %f and AnimState: %d"), DeltaSeconds, (int32)AnimationState);

        Aim(DeltaSeconds);
        if(AnimationState == EAnimationState::Running)
        {
            RunCycle(DeltaSeconds);
        }
        if(AnimationState == EAnimationState::Idle)
        {       Phase = 0.0f; // Reset phase for idle state
                LeftFootLocation = FVector::ZeroVector;
                RightFootLocation = FVector::ZeroVector;
                LeftFootRotation = FRotator::ZeroRotator;
                RightFootRotation = FRotator::ZeroRotator;
                LeftKneeLocation = LKnee0;
                RightKneeLocation = RKnee0;
        }
        if(AnimationState == EAnimationState::Jumping)
        {
           Jump(DeltaSeconds);
        }
        if(AnimationState == EAnimationState::Falling)
        {
            Fall(DeltaSeconds);
        }
        if(AnimationState == EAnimationState::Stopping)
        {
            Stop(DeltaSeconds);
        }
    }
    float FFaucetHeadAnimInstanceBaseProxy::CalcRunFrequency(float Speed, float TurnAngleY){
        float v = FMath::Min(FMath::Max(0.2f, Speed / 200.0f), 6.0f);//convert speed to m/s from unreal centimeters and clamp
        v += TurnAngleY * TurnAngleY * 0.8f; //if we are turning rapidly we are moving fast.
        //Compute stride frequency from smoothed forward speed 
        //this formula is actually from the scientific literature on human gait modeling
        //it was fitted by Sean Carroll to people walking on instrumented treadmills.
        //we are slowing the gait down a bit to make it more cartoonish
        float Frequency = 0.25f * (0.3 * v * v * v - 1.6 * v * v + 3 * v);

        //clamp to avoid shuffling
        Frequency = FMath::Max(0.4f, FMath::Min(Frequency, 7.0))*FMath::RandRange(0.9f, 1.2f);
		return Frequency;
	}
    void FFaucetHeadAnimInstanceBaseProxy::RunCycle(float DeltaSeconds)
    {
        //UE_LOG(LogTemp,Verbose, TEXT("RunCycle called with DeltaSeconds: %f and RunSpeed %f"), DeltaSeconds, RunSpeed);
        float v = FMath::Min(FMath::Max(0.2f,Speed/200.0f),6.0f);//convert speed to m/s from unreal centimeters and clamp
        v+=TurnAngle.Y*TurnAngle.Y*0.8f; //if we are turning rapidly we are moving fast.
        //Compute stride frequency from smoothed forward speed 
        //this formula is actually from the scientific literature on human gait modeling
        //it was fitted by Sean Carroll to people walking on instrumented treadmills.
        //we are slowing the gait down a bit to make it more cartoonish
		float RunFrequency = CalcRunFrequency(Speed, TurnAngle.Y);
        
        //adjust phase of walk/run cycle by scaled time
        Phase += float(DeltaSeconds*RunFrequency);
        //update the unscaled time
        GlobalTime += DeltaSeconds;
        float XLeft=0.0f, XRight=0.0f, ZLeft=0.0f, ZRight=0.0f, ZLeftLag=0.0f, ZRightLag=0.0f;
         float mPhase=FMath::Fmod(Phase,1.0f);
        if(RunCurve){
            //sample the stride curves using the phase
            //stride curve domain is from 0 to 1
            //but support is from 0-0.5 because the stance foot doesn't move
            ZLeft=FMath::Max(RunCurve->GetFloatValue(mPhase), 0.0f);
            ZRight=FMath::Max(RunCurve->GetFloatValue(mPhase+0.5f),0.0f);
        }
        else{
            ZLeft=FMath::Max(DefaultRunZCurve(mPhase), 0.0f);
            ZRight=FMath::Max(DefaultRunZCurve(mPhase+0.5f),0.0f);
        }
        XLeft=DefaultRunXCurve(mPhase);
        XRight=DefaultRunXCurve(mPhase+0.5f);
            //knee height should come from the lagged position
            //(we are not using IK but we want to give them the feeling of "inertia")
        ZLeftLag=DefaultRunZCurve(mPhase-0.1f);
        ZRightLag=DefaultRunZCurve(mPhase+0.4f);
        //Scale up bone offsets to world coordinates
        //Scale up bone offsets to world coordinates
         ZLeft*=200.0f/(1.0+1.5*v);
         ZRight*=200.0f/(1.0f+1.5*v);
         XLeft*=100.0f;
         if(v>3.0f){
             XLeft*=(1.0f+0.3f*(v-3.0f));
         }
         XRight*=100.0f;//*(1.0f+0.5f*v);
         if(v>3.0f){
             XRight*=(1.0f+0.3f*(v-3.0f));
         }
         //clamp 
         XLeft=FMath::Clamp(XLeft,-100.0f,300.0f);
         XRight=FMath::Clamp(XRight, -100.0f, 300.0f);
         ZLeftLag*=10.0f;
         ZRightLag*=10.0f;
         //clamp 
         XLeft=FMath::Clamp(XLeft,-100.0f,300.0f);
         XRight=FMath::Clamp(XRight, -100.0f, 300.0f);
         ZLeftLag*=10.0f;
         ZRightLag*=10.0f;
         ZLeftLag-=1.0f*v;
         ZRightLag-=1.0f*v;
         LeftFootLocation = LFoot0+ FVector(XLeft-100.0, 0.0f, ZLeft);
         RightFootLocation = RFoot0+ FVector(XRight-100.0, 0.0f, ZRight);
         LeftFootRotation = FRotator(20-0.5*ZLeft,0.0f, 0.0f);
         RightFootRotation = FRotator(20-0.5*ZRight, 0.0f,0.0f);
         LeftKneeLocation = LKnee0+FVector(ZLeftLag, 0.0f, ZLeft);
         RightKneeLocation = RKnee0+FVector(ZRightLag, 0.0f, ZRight);
         bool bIsLeftFootDown=(FMath::Fmod(Phase,1.0f)>=0.5f);
         float FootYOffset=bIsLeftFootDown?-20.0f:20.0f;
         float COMOffset=DefaultRunYCurve(Phase);
         if(bIsLeftFootDown){
             LeftFootLocation.Y+=FootYOffset+TurnAngle.Y*50.0f;
             LeftKneeLocation.Y+=FootYOffset*0.8f+TurnAngle.Y*28.0f;
             RightFootLocation.Y+=FootYOffset*(1.0f-FMath::Abs(COMOffset));
             RightKneeLocation.Y+=FootYOffset*(1.0f-FMath::Abs(COMOffset))*0.8;
         }
         else{
             RightFootLocation.Y+=FootYOffset+TurnAngle.Y*50.0f;
             RightKneeLocation.Y+=FootYOffset*0.8+TurnAngle.Y*28.0f;
             LeftFootLocation.Y+=FootYOffset*(1.0f-FMath::Abs(COMOffset));
             LeftKneeLocation.Y+=FootYOffset*(1.0f-FMath::Abs(COMOffset))*0.8;
         }
        LeftFootRotation = FRotator(20-0.5*ZLeft,0.0f, 0.0f);   
        RightFootRotation = FRotator(20-0.5*ZRight, 0.0f,0.0f);
        HeadLocation = Head0+FVector(0.0f, COMOffset*20.0f+TurnAngle.Y*10.0f, (ZLeft+ZRight)/2.0f);
        //FVector ForwardAim=AimRotation.RotateVector(FVector(1,0,0));
        //UE_LOG(LogTemp, Verbose, TEXT("%f %f %f"),ForwardAim.X, ForwardAim.Y, ForwardAim.Z);
        HeadRotation += FRotator(5.0f*COMOffset+TurnAngle.Y*0.5f, 0.1*((ZLeftLag+ZRightLag)/2.0f-3.5*RunSpeed/200.0f), 0.0f);
    }
    float FFaucetHeadAnimInstanceBaseProxy::DefaultRunXCurve(float pPhase)
    {
        return -FMath::Sin(2.0f*PI*pPhase);
    }
    float FFaucetHeadAnimInstanceBaseProxy::DefaultRunZCurve(float pPhase)
    {
        if(pPhase<0.0f){
         pPhase+=1.0f;
        }
        pPhase=FMath::Fmod(pPhase,1.0f);
        float mPhase=FMath::Log2(1+2*pPhase)*pPhase*(pPhase+0.5);
        float z1=4.0-(mPhase*8.0f-2.0f)*(mPhase*8.0f-2.0f);
        if(z1<0.0f){
            float nPhase=pPhase-0.5f;
            float z=(nPhase*4.5f-1.125f);
            float z2=z*z;
            float z4=z2*z2;
            float z8=z4*z4;
            z1=-z8+3.0f;
        }
        return FMath::Clamp(z1/3.0f, -1.0f, 1.0f);
    }
    float FFaucetHeadAnimInstanceBaseProxy::DefaultRunYCurve(float pPhase)
    {
        return FMath::Sin(2.0f*PI*pPhase);
    }
    void FFaucetHeadAnimInstanceBaseProxy::Jump(float DeltaSeconds)
    {
        JumpHeightLeft = FMath::Max(0.0f, ZVel);
        if(ZVel<0){
            AnimationState=EAnimationState::Falling;
            FallTime=0.0f;
            Fall(DeltaSeconds);
            return;
        }
        JumpBlendWeight = FMath::Clamp(JumpHeightLeft / 10000.0f, 0.0f, 1.0f);
        LeftFootLocation=FVector::ZeroVector*(1-JumpBlendWeight)+LeftFootLocation*JumpBlendWeight;
        RightFootLocation= FVector::ZeroVector *(1-JumpBlendWeight)+RightFootLocation*JumpBlendWeight;
		LeftFootLocationWorld = OwningMeshTransform.TransformPosition(LeftFootLocation);
		RightFootLocationWorld = OwningMeshTransform.TransformPosition(RightFootLocation);
        LeftFootLocation.Z-=JumpBlendWeight*20.0f;
        RightFootLocation.Z-=JumpBlendWeight*20.0f;
        HeadLocation=FVector(0.0f, 0.0f, JumpBlendWeight*30.0f);
        LeftKneeLocation=LKnee0*(1-JumpBlendWeight)+LeftKneeLocation*JumpBlendWeight;
        RightKneeLocation=RKnee0*(1-JumpBlendWeight)+RightKneeLocation*JumpBlendWeight;
        LeftFootRotation=FRotator(-10.0f*JumpBlendWeight, 0.0f, 0.0f);
        RightFootRotation=FRotator(-10.0f*JumpBlendWeight, 0.0f, 0.0f);
        HeadRotation+=FRotator(5.0f*JumpBlendWeight, 0.0f, 0.0f);
        GlobalTime += DeltaSeconds;
    }
    void FFaucetHeadAnimInstanceBaseProxy::Fall(float DeltaSeconds)
    {
        // Handle falling animation
        JumpBlendWeight= 0.0f;
        FallTime+= DeltaSeconds;
        LeftFootLocation += (FVector(0.0f, 0.0f, 50.0f)-LeftFootLocation)*DeltaSeconds*2.0f;
        RightFootLocation += (FVector(0.0f, 0.0f, 50.0f)-RightFootLocation)*DeltaSeconds*2.0f;
        LeftKneeLocation += (FVector(20.0f, 0.0f, -10.0f)-LeftKneeLocation)*DeltaSeconds*2.0f;
        RightKneeLocation += (FVector(20.0f, 0.0f, -10.0f)-RightKneeLocation)*DeltaSeconds*2.0f;
        HeadLocation +=(FVector(5.0f,0.0f,10.0f)-(HeadLocation))*DeltaSeconds*0.1f;
        Phase=0.0f;
        GlobalTime += DeltaSeconds;
    }
    void FFaucetHeadAnimInstanceBaseProxy::Stop(float DeltaSeconds)
    {
        float Difference=FMath::Max(RunSpeed-Speed,0.1f);
        HeadRotation=FRotator(0.0f, -Difference*10.0f, 0.0f);
        if(Speed>0.1f){
            RunCycle(DeltaSeconds);
        }
        else{
            RunSpeed=0.0f;
            GlobalTime += DeltaSeconds;
        }
    }
    void FFaucetHeadAnimInstanceBaseProxy::Aim(float DeltaSeconds)
    {
        // Handle aiming logic
        FRotator AimRotator = FRotationMatrix::MakeFromZ(AimDirection).Rotator();
        //AimRotation.Pitch = FMath::Clamp(AimRotation.Pitch, -45.0f, 180.0f);
        HeadRotation = AimRotator;
    }
    void FFaucetHeadAnimInstanceBaseProxy::SetAnimationState(EAnimationState NewState)
    {
        if(AnimationState == NewState)
        {
            return; // No change in state
        }
        AnimationState = NewState;
        if (NewState == EAnimationState::Jumping)
        {
            JumpHeightLeft = JumpHeight; // Reset jump height
            JumpBlendWeight = 1.0f; // Start with full jump blend weight
        }   
        else if (NewState == EAnimationState::Falling){
            FallTime = 0.0f; // Reset fall time
        }
        else if (NewState == EAnimationState::Running || NewState == EAnimationState::Idle)
        {
        }
    }
    void FFaucetHeadAnimInstanceBaseProxy::SetAimDirection(const FVector& NewAimDirection)
    {
        AimDirection = NewAimDirection.GetSafeNormal();
    }
    void FFaucetHeadAnimInstanceBaseProxy::SetVariables(AActor* OwningActor, float deltaSeconds)
    {
        if (!OwningActor)
        {
            UE_LOG(LogTemp, Warning, TEXT("FaucetHeadAnimInstanceBase: No owning pawn found for animation instance"));
            return;
        }
        // Update animation properties based on the owning actor
       
        AFaucetHeadPawn* FaucetHeadPawn = Cast<AFaucetHeadPawn>(OwningActor);
        if(!FaucetHeadPawn){
            UE_LOG(LogTemp, Warning, TEXT("FaucetHeadAnimInstanceBase: Owning actor is not a FaucetHeadPawn"));
            return;
        }
        if(FaucetHeadPawn->GetMesh()){
            GlobalRotation = FaucetHeadPawn->GetMesh()->GetComponentTransform().InverseTransformVector(FaucetHeadPawn->GetVelocity().GetSafeNormal()).Rotation();
			OwningMeshTransform = FaucetHeadPawn->GetMesh()->GetComponentTransform();
        }
        UFaucetHeadPawnMovementComponent* MovementComponent = FaucetHeadPawn->FindComponentByClass<UFaucetHeadPawnMovementComponent>();
        if (MovementComponent)
        {
            if(!FaucetHeadPawn){
                FaucetHeadPawn=Cast<AFaucetHeadPawn>(MovementComponent->GetOwner());
            }
        }
        else
        {
            UE_LOG(LogTemp, Warning, TEXT("FaucetHeadAnimInstanceBase: No movement component found on owning actor"));
        }

        Speed = FaucetHeadPawn->GetAverageForwardSpeed();
        TurnAngle = FaucetHeadPawn->GetTurnAngle();
        Speed=FMath::Min(Speed, FaucetHeadPawn->GetVelocity().Size());//take the min() of the discrete and continuous speed to account for sudden stopping.
        ZVel= FaucetHeadPawn->GetVelocity().Z; // Get vertical velocity for jump calculations
        if (FaucetHeadPawn)
        {
            SetAnimationState(FaucetHeadPawn->AnimationState);
            auto Mesh=FaucetHeadPawn->GetMesh();
            if(Mesh){
                FTransform Local;
                Local.SetLocation(FVector::ZeroVector);
                Local.SetRotation(FQuat(GlobalRotation));
                Local.SetScale3D(FVector(1.0f,1.0f,1.0f));
                UFaucetHeadPawnMovementComponent* MoveComp=Cast<UFaucetHeadPawnMovementComponent>(FaucetHeadPawn->GetMovementComponent());
                if(MoveComp){
                    FVector Aim=Local.InverseTransformVectorNoScale(MoveComp->AimDirection);//FaucetHeadPawn->GetActorTransform().InverseTransformVector(FaucetHeadPawn->AimDirection.GetSafeNormal()).GetSafeNormal();
                    //UE_LOG(LogTemp, Verbose, TEXT("%f %f %f"), Aim.X, Aim.Y, Aim.Z);
                    SetAimDirection(Aim);
                }
                else{
                    UE_LOG(LogTemp, Warning, TEXT("FaucetHeadAnimInstanceBase: No movement component found on owning actor"));  
                }
            }   
            RunCurve = FaucetHeadPawn->RunCurve;
        }
        else{
            UE_LOG(LogTemp, Warning, TEXT("FaucetHeadAnimInstanceBase: Owning actor is not a FaucetHeadPawn"));
            UE_LOG(LogTemp, Warning, TEXT("%s"), *FString(OwningActor->GetName()));
            UE_LOG(LogTemp, Warning, TEXT("%s"), *FString(OwningActor->GetClass()->GetName()));
            RunCurve=  nullptr; // Reset run curve if not a FaucetHeadPawn
            AnimationState = EAnimationState::Running; // Default to running state if not a FaucetHeadPawn
        }
        JumpHeight=(FaucetHeadPawn) ? FaucetHeadPawn->JumpHeight : 0.0f;
        FTransform OwnerTransform=GetActorTransform();
        Forward=OwnerTransform.TransformVector(FVector(1,0,0));
        Right=OwnerTransform.TransformVector(FVector(0,1,0));
        Up=OwnerTransform.TransformVector(FVector(0,0,1));
        if (AnimationState != EAnimationState::Stopping)
        { 
            RunSpeed = Speed; // Update run speed based on actor velocity
        }
    }
        // This is called before the animation update, you can add any pre-update logic here.
  
		    FAnimInstanceProxy* UFaucetHeadAnimInstanceBase::CreateAnimInstanceProxy()
	 
			{
	 
			    // override this to just return the proxy on this instance
                TimeSinceLastFootfallEffect=0.0f;
				return &Proxy;
	 
			}
			void UFaucetHeadAnimInstanceBase::DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy)
			{
			}
            APawn* UFaucetHeadAnimInstanceBase::TryGetPawn() const
            {
                return OwnerPawn;
            }	 
            void UFaucetHeadAnimInstanceBase::PreUpdateAnimation(float DeltaSeconds)
            {
                Super::PreUpdateAnimation(DeltaSeconds);
                this->OwnerPawn = TryGetPawnOwner();
                if(!GetWorld()) return;
                if(!GetWorld()->IsGameWorld()) return;
                Proxy.SetVariables(GetOwningActor(), DeltaSeconds);
                // You can add any additional update logic here if needed.
            }
            void UFaucetHeadAnimInstanceBase::NativeUpdateAnimation(float DeltaSeconds)
            {
                Super::NativeUpdateAnimation(DeltaSeconds);
                TimeSinceLastFootfallEffect+=DeltaSeconds;
				float Phase=GetFootfallPhase();
                APawn* Pawn=GetOwningActor()->GetInstigator();
                if (Pawn) {
                    for (UActorComponent* comp : Pawn->GetComponents()) {
                        if (comp->IsA<UAudioComponent>() && comp->ComponentTags.Contains(FName(TEXT("FootfallEffect")))) {
                            UAudioComponent* AudioComp = Cast<UAudioComponent>(comp);
                            if (!AudioComp) continue;
                            float Frequency = Proxy.CalcRunFrequency(Proxy.Speed, Proxy.TurnAngle.Y);
                            if (Pawn->GetMovementComponent()->IsMovingOnGround() && Pawn->GetVelocity().Size() > 1.0f && Frequency>=0.5f) {
                                
                                    if(!AudioComp->IsPlaying())
                                        AudioComp->Play();
                                    AudioComp->SetFloatParameter(FName(TEXT("Phase")), FMath::Fmod(Proxy.Phase,1.0f));
                                    AudioComp->SetFloatParameter(FName(TEXT("Frequency")), FMath::Clamp(Frequency, 0.25f, 8.0f));
                                    AudioComp->SetFloatParameter(FName(TEXT("Speed")), Proxy.Speed);
									TimeSinceLastFootfallEffect = 0.0f; // Reset the timer after playing the sound
                                    break;
                                
                            }
                            else if(AudioComp->IsPlaying()) {
                                AudioComp->Stop();
							}       
                        }
                    }
                }
                //Proxy.DoUpdate(DeltaSeconds);
            }