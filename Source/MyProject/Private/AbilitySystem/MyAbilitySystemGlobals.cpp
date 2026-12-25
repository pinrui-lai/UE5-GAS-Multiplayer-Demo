#include "AbilitySystem/MyAbilitySystemGlobals.h"

#include "MyTypes.h"

FGameplayEffectContext* UMyAbilitySystemGlobals::AllocGameplayEffectContext() const
{
	return new FMyGameplayEffectContext();
}
