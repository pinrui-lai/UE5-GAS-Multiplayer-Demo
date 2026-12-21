#include "Character/MyComboEnemy.h"

#include "AbilitySystem/MyAbilitySystemComponent.h"

AMyComboEnemy::AMyComboEnemy()
{
	WeaponMeshComp = CreateDefaultSubobject<USkeletalMeshComponent>("WeaponMeshComponent");
	WeaponMeshComp->SetupAttachment(GetMesh(), "WeaponSocket");
}

void AMyComboEnemy::BeginPlay()
{
	Super::BeginPlay();
	
	UMyAbilitySystemComponent* MyAbilitySystemComponent = CastChecked<UMyAbilitySystemComponent>(AbilitySystemComponent);
	
	MyAbilitySystemComponent->SetComboDataAsset(ComboDataAsset);
}
