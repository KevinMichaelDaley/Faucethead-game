# pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "FaucetHeadGameplayInterfaces.generated.h"


UINTERFACE(BlueprintType)
class UWater: public UInterface{
    GENERATED_BODY()
};
UINTERFACE(BlueprintType)
class UElectricity: public UInterface{
    GENERATED_BODY()
};

UINTERFACE(BlueprintType)
class UFuel: public UInterface{
    GENERATED_BODY()
};
UINTERFACE(BlueprintType)
class UFire: public UInterface{
    GENERATED_BODY()
};
UINTERFACE(BlueprintType)
class UFlammable: public UInterface{
    GENERATED_BODY()
};
UINTERFACE(BlueprintType)
class UConductive: public UInterface{
    GENERATED_BODY()
};
UINTERFACE(BlueprintType)
class UFerroMagnet : public UInterface{
    GENERATED_BODY()
};
UINTERFACE(BlueprintType)
class UMagnetPlus : public UInterface{
    GENERATED_BODY()
};
UINTERFACE(BlueprintType)
class UMagnetMinus : public UInterface{
    GENERATED_BODY()
};
UINTERFACE(BlueprintType)
class UTargetable : public UInterface
{
    GENERATED_BODY()
};



class ITargetable{
    GENERATED_BODY()
};


class IWater {
    GENERATED_BODY()
};

class IElectricity {
    GENERATED_BODY()
};


class IFuel {
    GENERATED_BODY()
};

class IFire {
    GENERATED_BODY()
};

class IFlammable {
    GENERATED_BODY()
};

class IConductive {
    GENERATED_BODY()
};

class IFerroMagnet  {
    GENERATED_BODY()
};

class IMagnetPlus  {
    GENERATED_BODY()
};

class IMagnetMinus  {
    GENERATED_BODY()
};




UCLASS(BlueprintType)
class UGameplayStatusAttributesComponent: public UActorComponent{
    GENERATED_BODY()
public:
    bool bIsWet;
    bool bIsOnFire;
    bool bIsElectrified;   
    virtual bool IsWet() { return bIsWet; }
    virtual bool IsOnFire(){ return bIsOnFire; }
    virtual bool IsElectrified(){return bIsElectrified;}
    virtual bool SetWet(bool Wet){ bIsWet=Wet; return true; }
    virtual bool SetElectrified(bool Value){bIsElectrified=Value; return true; }
    virtual bool SetOnFire(bool Value){bIsOnFire=Value; return true; }
};