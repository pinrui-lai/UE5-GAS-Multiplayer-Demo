#pragma once

#include "CoreMinimal.h"
#include "Character/MyCharacterBase.h"
#include "Interaction/EnemyInterface.h"
#include "MyEnemyBase.generated.h"

class UStateTree;
class UVM_Enemy;
/**
 * Create View Model, let child class determine how to display View Model's data (e.g., Health).
 */
UCLASS()
class MYPROJECT_API AMyEnemyBase : public AMyCharacterBase, public IEnemyInterface
{
	GENERATED_BODY()
	
public:
	AMyEnemyBase();
	virtual void BeginPlay() override;
	
	UFUNCTION(BlueprintCallable, Category = "AI|Movement")
	void SetAISpeed(float NewSpeed) const;
	
	/** Combat Interface*/
	virtual void Die() override;
	virtual USkeletalMeshComponent* GetWeaponMeshComponent() const override { return GetMesh();}
	virtual TArray<FName> GetWeaponSocketNames() const override { return WeaponSocketNames; }
	/** end Combat Interface*/
	
	/** Enemy Interface*/
	virtual int32 GetXPReward() override { return XPReward; }
	virtual UStateTree* GetEngageStateTree() override { return EngageStateTree; }
	/** end Enemy Interface*/
	
protected:
	UPROPERTY(EditDefaultsOnly, Category = "Setup|Combat")
	TArray<FName> WeaponSocketNames;
	
	UPROPERTY(EditDefaultsOnly, Category = "Setup|XP")
	int32 XPReward ;
	
	UPROPERTY(EditDefaultsOnly, Category = "Setup|UI")
	TSubclassOf<UVM_Enemy> EnemyViewModelClass;
	
	UPROPERTY()
	TObjectPtr<UVM_Enemy> EnemyViewModel;
	
	UPROPERTY(EditAnywhere, Category = "Setup|AI")
	TObjectPtr<UStateTree> EngageStateTree;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Setup|AI")
	float PatrolSpeed = 190.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Setup|AI")
	float ChaseSpeed = 430.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Setup|AI")
	float StrafeSpeed = 150.0f;
	
	UPROPERTY(BlueprintReadWrite)
	bool bUseStrafe = false;
};
