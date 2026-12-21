#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "EnemyInterface.generated.h"

class UStateTree;
// This class does not need to be modified.
UINTERFACE(MinimalAPI, BlueprintType, NotBlueprintable)
class UEnemyInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * 
 */
class MYPROJECT_API IEnemyInterface
{
	GENERATED_BODY()

public:
	virtual int32 GetXPReward() = 0;
	
	UFUNCTION(BlueprintCallable)
	virtual UStateTree* GetEngageStateTree() = 0;
};
