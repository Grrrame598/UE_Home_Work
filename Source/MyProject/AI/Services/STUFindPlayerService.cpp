#include "AI/Services/STUFindPlayerService.h"

#include "AIController.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Perception/AIPerceptionComponent.h"
#include "Types/AI/BlackboardKeys.h"

USTUFindPlayerService::USTUFindPlayerService()
{
	NodeName = TEXT("STU Find Player");
	// 0.5 с достаточно: MoveTo-ветки всё равно реагируют на прерывание, а не на каждый кадр
	Interval = 0.5f;
	RandomDeviation = 0.1f;
	bNotifyTick = true;

	PlayerActorKey.SelectedKeyName = BlackboardKeys::PlayerActor;
	IsInvestigatingKey.SelectedKeyName = BlackboardKeys::IsInvestigating;
}

FString USTUFindPlayerService::GetStaticDescription() const
{
	return FString::Printf(TEXT("Искать врага, ключи: %s / %s"),
		*PlayerActorKey.SelectedKeyName.ToString(), *IsInvestigatingKey.SelectedKeyName.ToString());
}

void USTUFindPlayerService::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);

	AAIController* AIController = OwnerComp.GetAIOwner();
	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();

	if (!IsValid(AIController) || !IsValid(Blackboard))
	{
		return;
	}

	const UAIPerceptionComponent* PerceptionComponent = AIController->GetPerceptionComponent();
	if (!IsValid(PerceptionComponent))
	{
		return;
	}

	// Видимый = попал в список воспринятых актёров на текущий момент (без «старых» воспоминаний)
	TArray<AActor*> PerceivedActors;
	PerceptionComponent->GetCurrentlyPerceivedActors(nullptr, PerceivedActors);

	AActor* BestTarget = nullptr;
	float BestDistanceSq = TNumericLimits<float>::Max();
	const FVector OwnerLocation = AIController->GetPawn() ? AIController->GetPawn()->GetActorLocation() : FVector::ZeroVector;

	for (AActor* Actor : PerceivedActors)
	{
		if (!IsValid(Actor))
		{
			continue;
		}

		const float DistanceSq = FVector::DistSquared(OwnerLocation, Actor->GetActorLocation());
		if (DistanceSq < BestDistanceSq)
		{
			BestDistanceSq = DistanceSq;
			BestTarget = Actor;
		}
	}

	Blackboard->SetValueAsObject(PlayerActorKey.SelectedKeyName, BestTarget);
	Blackboard->SetValueAsBool(IsInvestigatingKey.SelectedKeyName, BestTarget == nullptr);
}
