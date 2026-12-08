#include "AI/BTTasks/STUChaseTargetTask.h"

#include "AIController.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "GameFramework/Pawn.h"
#include "Navigation/PathFollowingComponent.h"
#include "Types/AI/BlackboardKeys.h"

USTUChaseTargetTask::USTUChaseTargetTask()
{
	NodeName = TEXT("STU Chase Target");
	bNotifyTick = true;

	TargetActorKey.SelectedKeyName = BlackboardKeys::PlayerActor;
	TargetActorKey.AddObjectFilter(this, GET_MEMBER_NAME_CHECKED(USTUChaseTargetTask, TargetActorKey), AActor::StaticClass());
}

FString USTUChaseTargetTask::GetStaticDescription() const
{
	return FString::Printf(TEXT("Преследовать цель (ключ %s), остановка ближе %.0f см"),
		*TargetActorKey.SelectedKeyName.ToString(), AcceptanceRadius);
}

EBTNodeResult::Type USTUChaseTargetTask::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* AIController = OwnerComp.GetAIOwner();
	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();

	if (!IsValid(AIController) || !IsValid(Blackboard))
	{
		return EBTNodeResult::Failed;
	}

	AActor* TargetActor = Cast<AActor>(Blackboard->GetValueAsObject(TargetActorKey.SelectedKeyName));

	if (!IsValid(TargetActor))
	{
		return EBTNodeResult::Failed;
	}

	FAIMoveRequest MoveRequest(TargetActor);
	// Останавливаться на дистанции атаки, а не висеть в модели игрока
	MoveRequest.SetAcceptanceRadius(AcceptanceRadius);
	MoveRequest.SetUsePathfinding(true);
	MoveRequest.SetAllowPartialPath(true);

	const FPathFollowingRequestResult MoveResult = AIController->MoveTo(MoveRequest);

	if (MoveResult.Code == EPathFollowingRequestResult::Failed)
	{
		return EBTNodeResult::Failed;
	}

	if (MoveResult.Code == EPathFollowingRequestResult::AlreadyAtGoal)
	{
		// Уже в радиусе атаки — успех, иначе ждали бы FinishMove, которого не будет
		return EBTNodeResult::Succeeded;
	}

	FSTUChaseTargetTaskMemory* Memory = CastInstanceNodeMemory<FSTUChaseTargetTaskMemory>(NodeMemory);
	Memory->MoveRequestID = MoveResult.MoveId.GetID();

	return EBTNodeResult::InProgress;
}

void USTUChaseTargetTask::TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickTask(OwnerComp, NodeMemory, DeltaSeconds);

	AAIController* AIController = OwnerComp.GetAIOwner();
	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();

	if (!IsValid(AIController) || !IsValid(Blackboard))
	{
		FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
		return;
	}

	// Цель потерялась — выходим: дальнейшую проверку (последняя точка, патруль) решает дерево
	if (!IsValid(Cast<AActor>(Blackboard->GetValueAsObject(TargetActorKey.SelectedKeyName))))
	{
		AIController->StopMovement();
		FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
		return;
	}

	if (AIController->GetMoveStatus() == EPathFollowingStatus::Idle)
	{
		const bool bReachedGoal = AIController->GetPathFollowingComponent() &&
			AIController->GetPathFollowingComponent()->DidMoveReachGoal();

		// Догнали — успех. Не дошли (путь не найден) — провал, дерево переключится на патруль
		FinishLatentTask(OwnerComp, bReachedGoal ? EBTNodeResult::Succeeded : EBTNodeResult::Failed);
	}
}

EBTNodeResult::Type USTUChaseTargetTask::AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	if (AAIController* AIController = OwnerComp.GetAIOwner())
	{
		AIController->StopMovement();
	}

	return EBTNodeResult::Aborted;
}
