
#include "MyBlueprintFunctionLibrary.h"

#include "MyTypes.h"

bool UMyBlueprintFunctionLibrary::EffectContext_IsCriticalHit(const FGameplayEffectContextHandle& EffectContextHandle)
{
	if (const FMyGameplayEffectContext* MyContext = static_cast<const FMyGameplayEffectContext*>(EffectContextHandle.Get()))
	{
		return MyContext->IsCriticalHit();
	}
	return false;
}

void UMyBlueprintFunctionLibrary::EffectContext_SetIsCriticalHit(FGameplayEffectContextHandle& EffectContextHandle,
	const bool bInIsCriticalHit)
{
	if (FMyGameplayEffectContext* MyContext = static_cast<FMyGameplayEffectContext*>(EffectContextHandle.Get()))
	{
		MyContext->SetIsCriticalHit(bInIsCriticalHit);
	}
}

bool UMyBlueprintFunctionLibrary::EffectContext_IsCountered(const FGameplayEffectContextHandle& EffectContextHandle)
{
	if (const FMyGameplayEffectContext* MyContext = static_cast<const FMyGameplayEffectContext*>(EffectContextHandle.Get()))
	{
		return MyContext->IsCountered();
	}
	return false;
}

void UMyBlueprintFunctionLibrary::EffectContext_SetIsCountered(FGameplayEffectContextHandle& EffectContextHandle,
	const bool bInIsCountered)
{
	if (FMyGameplayEffectContext* MyContext = static_cast<FMyGameplayEffectContext*>(EffectContextHandle.Get()))
	{
		MyContext->SetIsCountered(bInIsCountered);
	}
}

bool UMyBlueprintFunctionLibrary::EffectContext_IsBlocked(const FGameplayEffectContextHandle& EffectContextHandle)
{
	if (const FMyGameplayEffectContext* MyContext = static_cast<const FMyGameplayEffectContext*>(EffectContextHandle.Get()))
	{
		return MyContext->IsBlocked();
	}
	return false;
}

void UMyBlueprintFunctionLibrary::EffectContext_SetIsBlocked(FGameplayEffectContextHandle& EffectContextHandle,
	const bool bInIsBlocked)
{
	if (FMyGameplayEffectContext* MyContext = static_cast<FMyGameplayEffectContext*>(EffectContextHandle.Get()))
	{
		MyContext->SetIsBlocked(bInIsBlocked);
	}
}

FStateTreeReference UMyBlueprintFunctionLibrary::MakeReferenceFromAsset(UStateTree* StateTree)
{
	FStateTreeReference Reference;
	Reference.SetStateTree(StateTree);
	return Reference;
}

float UMyBlueprintFunctionLibrary::GetAngleBetweenTwoVectors(const FVector V1, const FVector V2)
{
	// Calculate angle
	float DotProduct = FVector::DotProduct(V1, V2);
	DotProduct = FMath::Clamp(DotProduct, -1.0f, 1.0f);
	const float AngleRadians = FMath::Acos(DotProduct);
	float AngleDegrees = FMath::RadiansToDegrees(AngleRadians);
	
	// Determine left and right directions
	const FVector CrossProduct = FVector::CrossProduct(V1, V2);
	if (CrossProduct.Z < 0.0f)
	{
		AngleDegrees = -AngleDegrees;
	}
	
	return AngleDegrees;
}
