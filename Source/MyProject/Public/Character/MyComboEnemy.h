// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "MyEnemyBase.h"
#include "Interaction/BossInterface.h"
#include "MyComboEnemy.generated.h"

class UComboDataAsset;

UCLASS()
class MYPROJECT_API AMyComboEnemy : public AMyEnemyBase, public IBossInterface
{
	GENERATED_BODY()

public:
	AMyComboEnemy();
	virtual void BeginPlay() override;
	
	/* Boss Interface*/
	virtual UVM_Enemy* GetBossViewModel() override { return EnemyViewModel; };
	/* end Boss Interface*/
	
	/* Combat Interface*/
	virtual USkeletalMeshComponent* GetWeaponMeshComponent() const override { return WeaponMeshComp; }
	/* end Combat Interface*/
	
protected:
	UPROPERTY(EditDefaultsOnly, Category= "Setup|Combat")
	TObjectPtr<UComboDataAsset> ComboDataAsset;
	
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USkeletalMeshComponent> WeaponMeshComp;
};
