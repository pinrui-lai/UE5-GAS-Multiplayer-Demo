#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "MyAIController.generated.h"

class UStateTreeAIComponent;

UCLASS()
class MYPROJECT_API AMyAIController : public AAIController
{
	GENERATED_BODY()

public:
	AMyAIController();
	
	/** GenericTeamAgentInterface */
	virtual void SetGenericTeamId(const FGenericTeamId& NewTeamID) override { TeamID = NewTeamID; }
	virtual FGenericTeamId GetGenericTeamId() const override { return TeamID; }
	/** end GenericTeamAgentInterface */
	
protected:
	virtual void BeginPlay() override;
	
	UFUNCTION(BlueprintCallable)
	float GetTargetRelativeAngle(AActor* TargetActor) const;
	
	UFUNCTION(BlueprintCallable)
	FVector GetWaitSeeMoveTarget(AActor* TargetActor, float MoveDistance, float MoveDistanceRandDeviation, float WaitSeeRange, float WaitSeeRangeRandDeviation) const;
	
	// 0 = Player, 1 = Enemy, 2 = Neutral
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Setup|AI")
	FGenericTeamId TeamID = 1;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<UStateTreeAIComponent> StateTreeAIComponent;
	
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UAIPerceptionComponent> AIPerceptionComponent;

};
