#pragma once

#include "CoreMinimal.h"
#include "GameplayEffectTypes.h"
#include "StateTreeReference.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "MyBlueprintFunctionLibrary.generated.h"

/**
 * 
 */
UCLASS()
class MYPROJECT_API UMyBlueprintFunctionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
	
public:
	UFUNCTION(BlueprintPure, Category = "MyBlueprintFunctionLibrary|EffectContext")
	static bool EffectContext_IsCriticalHit(const FGameplayEffectContextHandle& EffectContextHandle);
	
	UFUNCTION(BlueprintPure, Category = "MyBlueprintFunctionLibrary|EffectContext")
	static void EffectContext_SetIsCriticalHit(UPARAM(ref) FGameplayEffectContextHandle& EffectContextHandle, bool bInIsCriticalHit);
	
	UFUNCTION(BlueprintPure, Category = "MyBlueprintFunctionLibrary|EffectContext")
	static bool EffectContext_IsCountered(const FGameplayEffectContextHandle& EffectContextHandle);
	
	UFUNCTION(BlueprintPure, Category = "MyBlueprintFunctionLibrary|EffectContext")
	static void EffectContext_SetIsCountered(UPARAM(ref) FGameplayEffectContextHandle& EffectContextHandle, bool bInIsCountered);
	
	UFUNCTION(BlueprintPure, Category = "MyBlueprintFunctionLibrary|EffectContext")
	static bool EffectContext_IsBlocked(const FGameplayEffectContextHandle& EffectContextHandle);
	
	UFUNCTION(BlueprintPure, Category = "MyBlueprintFunctionLibrary|EffectContext")
	static void EffectContext_SetIsBlocked(UPARAM(ref) FGameplayEffectContextHandle& EffectContextHandle, bool bInIsBlocked);
	
	UFUNCTION(BlueprintPure, Category = "MyBlueprintFunctionLibrary|AI")
	static FStateTreeReference MakeReferenceFromAsset( UStateTree* StateTree );
	
	UFUNCTION(BlueprintPure, Category = "MyBlueprintFunctionLibrary|Math")
	static float GetAngleBetweenTwoVectors( FVector V1, FVector V2 );
	
};
