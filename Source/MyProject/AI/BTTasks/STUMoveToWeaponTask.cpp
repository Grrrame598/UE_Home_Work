#include "AI/BTTasks/STUMoveToWeaponTask.h"

#include "AIController.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Navigation/PathFollowingComponent.h"
#include "MyProject.h"

USTUMoveToWeaponTask::USTUMoveToWeaponTask()
{
	NodeName = TEXT("STU Move To Weapon");
	bNotifyTick = true;

	PickupLocationKey.SelectedKeyName = BlackboardKeys::NextLocation;
}

FString USTUMoveToWeaponTask::GetStaticDescription() const
{
	return FString::Printf(TEXT("Бежать к оружию (ключ %s), радиус %.0f см"),
		*PickupLocationKey.SelectedKeyName.ToString(), AcceptanceRadius);
}

EBTNodeResult::Type USTUMoveToWeaponTask::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* AIController = OwnerComp.GetAIOwner();
	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();

	if (!IsValid(AIController) || !IsValid(Blackboard))
	{
		return EBTNodeResult::Failed;
	}

	const FVector TargetLocation = Blackboard->GetValueAsVector(PickupLocationKey.SelectedKeyName);

	FAIMoveRequest MoveRequest(TargetLocation);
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
		/* Странный AlreadyAtGoal при большой дистанции — идём пешком на точку, а не в Success */
		const EPathFollowingRequestResult::Type Retry = AIController->MoveToLocation(TargetLocation, AcceptanceRadius, true, true, true, false);

		if (Retry == EPathFollowingRequestResult::Failed)
		{
			return EBTNodeResult::Failed;
		}

		return EBTNodeResult::InProgress;
	}

	CastInstanceNodeMemory<FSTUMoveToWeaponMemory>(NodeMemory)->MoveRequestID = MoveResult.MoveId.GetID();

	return EBTNodeResult::InProgress;
}

void USTUMoveToWeaponTask::TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickTask(OwnerComp, NodeMemory, DeltaSeconds);

	AAIController* AIController = OwnerComp.GetAIOwner();

	if (!IsValid(AIController))
	{
		FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
		return;
	}

	if (AIController->GetMoveStatus() == EPathFollowingStatus::Idle)
	{
		const bool bReachedGoal = AIController->GetPathFollowingComponent() &&
			AIController->GetPathFollowingComponent()->DidMoveReachGoal();

		// Не дошли (путь не найден) — Fail: Selector переключится на убегание
		FinishLatentTask(OwnerComp, bReachedGoal ? EBTNodeResult::Succeeded : EBTNodeResult::Failed);
	}
}

EBTNodeResult::Type USTUMoveToWeaponTask::AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	if (AAIController* AIController = OwnerComp.GetAIOwner())
	{
		AIController->StopMovement();
	}

	return EBTNodeResult::Aborted;
}
