#include "AI/BTTasks/STUPatrolTask.h"

#include "AIController.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Bool.h"
#include "Components/AIComponents/AIPatrollingComponent.h"
#include "GameFramework/Pawn.h"
#include "Navigation/PathFollowingComponent.h"
#include "Types/AI/BlackboardKeys.h"

USTUPatrolTask::USTUPatrolTask()
{
	NodeName = TEXT("STU Patrol");
	// Задача живёт до прибытия в точку, поэтому тик нужен для отслеживания завершения MoveTo
	bNotifyTick = true;
	// Общий экземпляр ноды на всех ботов: состояние (номер запроса) лежит в NodeMemory, а не в полях класса

	NextLocationKey.SelectedKeyName = BlackboardKeys::NextLocation;
}

FString USTUPatrolTask::GetStaticDescription() const
{
	return FString::Printf(TEXT("Идти к следующей точке патруля, ключ: %s"), *NextLocationKey.SelectedKeyName.ToString());
}

EBTNodeResult::Type USTUPatrolTask::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* AIController = OwnerComp.GetAIOwner();
	APawn* Pawn = AIController ? AIController->GetPawn() : nullptr;

	if (!IsValid(Pawn))
	{
		return EBTNodeResult::Failed;
	}

	UAIPatrollingComponent* PatrollingComponent = Pawn->FindComponentByClass<UAIPatrollingComponent>();

	if (!IsValid(PatrollingComponent) || !PatrollingComponent->CanPatrol())
	{
		// Маршрут не задан на BP бота — не ошибка сборки, но дерево не должно крутиться вслепую
		return EBTNodeResult::Failed;
	}

	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();

	if (!IsValid(Blackboard))
	{
		return EBTNodeResult::Failed;
	}

	const FVector NextLocation = PatrollingComponent->SelectNextWaypoint();
	Blackboard->SetValueAsVector(NextLocationKey.SelectedKeyName, NextLocation);
	Blackboard->SetValueAsBool(BlackboardKeys::IsPatrolling, true);

	// MoveToLocation без AcceptanceRadius берёт значение из AIController (у нас — свойство контроллера)
	const EPathFollowingRequestResult::Type MoveResult = AIController->MoveToLocation(NextLocation);

	if (MoveResult == EPathFollowingRequestResult::Failed)
	{
		return EBTNodeResult::Failed;
	}

	if (MoveResult == EPathFollowingRequestResult::AlreadyAtGoal)
	{
		// Уже стоим в точке: сразу успех, иначе задача ждала бы FinishMove, которого не будет
		return EBTNodeResult::Succeeded;
	}

	FSTUPatrolTaskMemory* Memory = CastInstanceNodeMemory<FSTUPatrolTaskMemory>(NodeMemory);
	Memory->MoveRequestID = AIController->GetPathFollowingComponent()->GetCurrentRequestId();
	Memory->bWasAborted = false;

	return EBTNodeResult::InProgress;
}

void USTUPatrolTask::TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickTask(OwnerComp, NodeMemory, DeltaSeconds);

	AAIController* AIController = OwnerComp.GetAIOwner();

	if (!IsValid(AIController))
	{
		FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
		return;
	}

	const FSTUPatrolTaskMemory* Memory = CastInstanceNodeMemory<FSTUPatrolTaskMemory>(NodeMemory);

	if (AIController->GetMoveStatus() == EPathFollowingStatus::Idle)
	{
		// Движение закончилось (дошли или путь не найден). Проверяем статус, а не только FinishMove:
		// чужой запрос (Chase) мог перебить наш, и тогда FinishMove пришёл бы с другим ID
		const bool bReachedGoal = AIController->GetPathFollowingComponent() &&
			AIController->GetPathFollowingComponent()->DidMoveReachGoal();

		FinishLatentTask(OwnerComp, bReachedGoal ? EBTNodeResult::Succeeded : EBTNodeResult::Failed);
	}
}

EBTNodeResult::Type USTUPatrolTask::AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	FSTUPatrolTaskMemory* Memory = CastInstanceNodeMemory<FSTUPatrolTaskMemory>(NodeMemory);
	Memory->bWasAborted = true;

	// Останавливаем движение: ветку прервал Selector (например, бот увидел игрока)
	if (AAIController* AIController = OwnerComp.GetAIOwner())
	{
		AIController->StopMovement();
	}

	return EBTNodeResult::Aborted;
}
