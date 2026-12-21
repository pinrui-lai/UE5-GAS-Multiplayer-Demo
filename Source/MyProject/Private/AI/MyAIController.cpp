#include "AI/MyAIController.h"

#include "AbilitySystem/MyAbilitySystemLibrary.h"
#include "Components/StateTreeAIComponent.h"
#include "Perception/AIPerceptionComponent.h"

AMyAIController::AMyAIController()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;
	
	StateTreeAIComponent = CreateDefaultSubobject<UStateTreeAIComponent>("StateTreeAIComponent");
	AIPerceptionComponent = CreateDefaultSubobject<UAIPerceptionComponent>("AIPerceptionComponent");
}

void AMyAIController::BeginPlay()
{
	Super::BeginPlay();
}

float AMyAIController::GetTargetRelativeAngle(AActor* TargetActor) const
{
	if (!TargetActor)
	{
		return 0.f;
	}
	
	if (!GetPawn()) return 0.f;
	
	const FVector PawnLocation = GetPawn()->GetActorLocation();
	const FVector TargetLocation = TargetActor->GetActorLocation();
	
	FVector ToTargetVector = TargetLocation - PawnLocation;
	ToTargetVector.Z = 0.0f;
	ToTargetVector.Normalize();
	
	FVector PawnForwardVector = GetPawn()->GetActorForwardVector();
	PawnForwardVector.Z = 0.0f;
	PawnForwardVector.Normalize();
	
	return UMyAbilitySystemLibrary::GetAngleBetweenTwoVectors(PawnForwardVector, ToTargetVector);
}


