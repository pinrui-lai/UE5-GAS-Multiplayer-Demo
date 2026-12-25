#include "Actor/MyProjectile.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Game/MyGameplayTags.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Interaction/EnemyInterface.h"

AMyProjectile::AMyProjectile()
{
	PrimaryActorTick.bCanEverTick = false;
	
	ProjectileMovementComponent = CreateDefaultSubobject<UProjectileMovementComponent>("ProjectileMovementComponent");
	ProjectileMovementComponent->ProjectileGravityScale = 0.f;
	ProjectileMovementComponent->InitialSpeed = ProjectileInitialSpeed;
	ProjectileMovementComponent->MaxSpeed = ProjectileMaxSpeed;
}

void AMyProjectile::InitializeActor(const FGameplayEffectContextHandle& InContextHandle,
	const TSubclassOf<UGameplayEffect> InEffectClass, const float InElementalMotionValue)
{
	ContextHandle = InContextHandle;
	EffectClass = InEffectClass;
	ElementalMotionValue = InElementalMotionValue;
}

void AMyProjectile::BeginPlay()
{
	Super::BeginPlay();
	
	SetLifeSpan(5.f);
}

void AMyProjectile::OnOverlapBegin(AActor* OtherActor, const FHitResult& HitResult)
{
	if (!HasAuthority()) return;
	if (!ContextHandle.IsValid()) return;
	if (!EffectClass) return;
	if (OtherActor == ContextHandle.GetEffectCauser()) return;
	if (AlreadyHitActors.Contains(OtherActor)) return;
	
	UAbilitySystemComponent* TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(OtherActor);
	if (!TargetASC) return;

	// Make sure don't hit same actor more than once
	AlreadyHitActors.Add(OtherActor);
	
	FGameplayEffectContextHandle CurrentContextHandle = ContextHandle.Duplicate();
	CurrentContextHandle.AddHitResult(HitResult);
	const FGameplayEffectSpecHandle EffectSpecHandle = TargetASC->MakeOutgoingSpec(EffectClass, 1, CurrentContextHandle);
	UAbilitySystemBlueprintLibrary::AssignTagSetByCallerMagnitude(EffectSpecHandle, MyGameplayTags::SetByCaller_Ability_ElementalMotionValue, ElementalMotionValue);
	TargetASC->ApplyGameplayEffectSpecToSelf(*EffectSpecHandle.Data.Get());
}

void AMyProjectile::OnDetectionOverlapBegin(AActor* OtherActor) const
{
	if (!HasAuthority()) return;
	if (!OtherActor || !OtherActor->Implements<UEnemyInterface>()) return;
	
	ProjectileMovementComponent->bIsHomingProjectile = true;
	ProjectileMovementComponent->HomingAccelerationMagnitude = 5000.0f;
	ProjectileMovementComponent->HomingTargetComponent = OtherActor->GetRootComponent();
}
