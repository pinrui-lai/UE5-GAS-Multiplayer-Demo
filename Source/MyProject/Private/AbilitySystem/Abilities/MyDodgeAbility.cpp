#include "AbilitySystem/Abilities/MyDodgeAbility.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "MotionWarpingComponent.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "AbilitySystem/MyAbilitySystemLibrary.h"
#include "AbilitySystem/Tasks/AbilityTask_StartWarp.h"
#include "Game/MyGameplayTags.h"

bool UMyDodgeAbility::CanActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags,
	const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
	{
		return false;
	}

	const UAbilitySystemComponent* AvatarASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(GetAvatarActorFromActorInfo());
	if (!AvatarASC) return false;

	if (const FGameplayTagContainer OwnedTags = AvatarASC->GetOwnedGameplayTags(); OwnedTags.HasAny(FGameplayTagContainer(MyGameplayTags::State_Combat)))
	{
		if (OwnedTags.HasAny(FGameplayTagContainer(MyGameplayTags::Window_Combo)))
		{
			return true;
		}
	}
	else
	{
		return true;
	}
	
	return false;
}

void UMyDodgeAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	
	if (!ForwardMontage) return;
	UAnimMontage* MontageToPlay = ForwardMontage;
	
	UAbilityTask_StartWarp* StarWarpTask = UAbilityTask_StartWarp::CreateUAbilityTask_AbilityTask_StartWarp(this, WarpTargetName, WarpDistance);
	StarWarpTask->ReadyForActivation();
	
	// Get the angle of the warp direction relative to the actor's forward vector.
	float WarpRelativeAngle = 0.0f;
	if (const AActor* Actor = GetAvatarActorFromActorInfo())
	{
		if (const UMotionWarpingComponent* MotionWarpingComp = Actor->GetComponentByClass<UMotionWarpingComponent>())
		{
			FVector WarpRotationAxisZ(1.0f, 0.0f, 0.0f);
			
			if (const FMotionWarpingTarget* WarpTarget = MotionWarpingComp->FindWarpTarget(WarpTargetName))
			{
				const FQuat WarpRotation = WarpTarget->GetRotation();
				WarpRotationAxisZ = WarpRotation.GetAxisZ();
			}
			
			auto ActorForwardVector = Actor->GetActorForwardVector();
			ActorForwardVector.Z = 0.0f;
			
			WarpRelativeAngle = UMyAbilitySystemLibrary::GetAngleBetweenTwoVectors(WarpRotationAxisZ, ActorForwardVector);
		}
	}
	
	// Determine which direction's montage to play
	if (45.0f < WarpRelativeAngle && WarpRelativeAngle <= 135.0f)
	{
		if (RightMontage)
		{
			MontageToPlay = RightMontage;	
		}
	}
	else if (135.0f < WarpRelativeAngle || WarpRelativeAngle < -135.0f)
	{
		if (BackwardMontage)
		{
			MontageToPlay = BackwardMontage;
		}
	}
	else if (-135.0f <= WarpRelativeAngle && WarpRelativeAngle <= -45.0f)
	{
		if (LeftMontage)
		{
			MontageToPlay = LeftMontage;	
		}
	}
	
	UAbilityTask_PlayMontageAndWait* PlayMontageAndWaitTask = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(this, FName("PlayMontageAndWait"), MontageToPlay);
	PlayMontageAndWaitTask->OnCompleted.AddDynamic(this, &UMyDodgeAbility::OnMontageFinished);
	PlayMontageAndWaitTask->OnInterrupted.AddDynamic(this, &UMyDodgeAbility::OnMontageFinished);
	PlayMontageAndWaitTask->OnCancelled.AddDynamic(this, &UMyDodgeAbility::OnMontageFinished);
	PlayMontageAndWaitTask->ReadyForActivation();
}

void UMyDodgeAbility::OnMontageFinished()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}
