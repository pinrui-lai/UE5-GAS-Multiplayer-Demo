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

FVector AMyAIController::GetWaitSeeMoveTarget(AActor* TargetActor, const float MoveDistance, const float MoveDistanceRandDeviation,
	const float WaitSeeRange, const float WaitSeeRangeRandDeviation) const
{
	const FVector SelfLocation = GetPawn()->GetActorLocation();
	const FVector TargetActorLocation = TargetActor->GetActorLocation();
	
	FVector ToTargetActorDir = TargetActorLocation - SelfLocation;
	ToTargetActorDir = ToTargetActorDir.GetSafeNormal();
	
	FVector UpOrDownVector = FVector(0.0f, 0.0f, 1.0f);
	if (FMath::RandBool())
	{
		UpOrDownVector = FVector(0.0f, 0.0f, -1.0f);
	}
	
	// Tangent vector to move along (include distance).
	FVector TangentVector = FVector::CrossProduct(ToTargetActorDir, UpOrDownVector);
	TangentVector = TangentVector * FMath::RandRange(MoveDistance - MoveDistanceRandDeviation,
		MoveDistance + MoveDistanceRandDeviation);

	// Keep this distance from TargetActor.
	const FVector TargetActorToWaitSeeRange = TargetActorLocation - ToTargetActorDir * FMath::RandRange(
		WaitSeeRange - WaitSeeRangeRandDeviation,WaitSeeRange + WaitSeeRangeRandDeviation);
	
	return TargetActorToWaitSeeRange + TangentVector;
}


