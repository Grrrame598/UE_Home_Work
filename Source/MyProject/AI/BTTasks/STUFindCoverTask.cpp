#include "AI/BTTasks/STUFindCoverTask.h"

#include "Actors/CoverPoint.h"
#include "AIController.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Components/AIComponents/AICoverComponent.h"
#include "GameFramework/Pawn.h"
#include "Navigation/PathFollowingComponent.h"
#include "Types/AI/BlackboardKeys.h"

USTUFindCoverTask::USTUFindCoverTask()
{
	NodeName = TEXT("STU Find Cover");
	bNotifyTick = true;

	CoverLocationKey.SelectedKeyName = BlackboardKeys::NextLocation;
	CoverPointKey.SelectedKeyName = BlackboardKeys::CoverPointActor;
	ThreatLocationKey.SelectedKeyName = BlackboardKeys::LastDamageLocation;
}

FString USTUFindCoverTask::GetStaticDescription() const
{
	return FString::Printf(TEXT("Укрытие: %s -> %s, угроза %s"),
		*CoverPointKey.SelectedKeyName.ToString(), *CoverLocationKey.SelectedKeyName.ToString(),
		*ThreatLocationKey.SelectedKeyName.ToString());
}

EBTNodeResult::Type USTUFindCoverTask::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* AIController = OwnerComp.GetAIOwner();
	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	APawn* Pawn = AIController ? AIController->GetPawn() : nullptr;

	if (!IsValid(Pawn) || !IsValid(Blackboard))
	{
		return EBTNodeResult::Failed;
	}

	UAICoverComponent* CoverComponent = Pawn->FindComponentByClass<UAICoverComponent>();

	if (!IsValid(CoverComponent))
	{
		return EBTNodeResult::Failed;
	}

	const FVector ThreatLocation = Blackboard->GetValueAsVector(ThreatLocationKey.SelectedKeyName);
	ACoverPoint* CoverPoint = CoverComponent->FindCoverPoint(ThreatLocation);

	if (!IsValid(CoverPoint) || !CoverComponent->OccupyCover(CoverPoint))
	{
		// Свободных укрытий нет: не ошибка конфигурации — просто бот дерётся на месте
		return EBTNodeResult::Failed;
	}

	FSTUFindCoverTaskMemory* Memory = CastInstanceNodeMemory<FSTUFindCoverTaskMemory>(NodeMemory);
	Memory->ReservedCover = CoverPoint;

	const FVector CoverLocation = CoverPoint->GetCoverLocation();
	Blackboard->SetValueAsObject(CoverPointKey.SelectedKeyName, CoverPoint);
	Blackboard->SetValueAsVector(CoverLocationKey.SelectedKeyName, CoverLocation);

	const EPathFollowingRequestResult::Type MoveResult = AIController->MoveToLocation(CoverLocation, AcceptanceRadius);

	if (MoveResult == EPathFollowingRequestResult::Failed)
	{
		CoverComponent->ReleaseCover();
		Blackboard->ClearValue(CoverPointKey.SelectedKeyName);
		return EBTNodeResult::Failed;
	}

	if (MoveResult == EPathFollowingRequestResult::AlreadyAtGoal)
	{
		// Уже в укрытии: сразу разворачиваемся спиной к угрозе и выходим успехом
		Pawn->SetActorRotation(CoverPoint->GetCoverRotation());
		return EBTNodeResult::Succeeded;
	}

	Memory->MoveRequestID = AIController->GetPathFollowingComponent()->GetCurrentRequestId();
	return EBTNodeResult::InProgress;
}

void USTUFindCoverTask::TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickTask(OwnerComp, NodeMemory, DeltaSeconds);

	AAIController* AIController = OwnerComp.GetAIOwner();
	APawn* Pawn = AIController ? AIController->GetPawn() : nullptr;

	if (!IsValid(AIController) || !IsValid(Pawn))
	{
		FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
		return;
	}

	if (AIController->GetMoveStatus() != EPathFollowingStatus::Idle)
	{
		return;
	}

	const bool bReachedGoal = AIController->GetPathFollowingComponent() &&
		AIController->GetPathFollowingComponent()->DidMoveReachGoal();

	FSTUFindCoverTaskMemory* Memory = CastInstanceNodeMemory<FSTUFindCoverTaskMemory>(NodeMemory);

	if (bReachedGoal && Memory->ReservedCover.IsValid())
	{
		// Встали в укрытие: корпус спиной к угрозе, дальше стрельбу/ожидание ведёт дерево
		Pawn->SetActorRotation(Memory->ReservedCover->GetCoverRotation());
		FinishLatentTask(OwnerComp, EBTNodeResult::Succeeded);
		return;
	}

	// Не дошли (путь не найден/укрытие удалили): бронь снимаем, иначе оно останется занятым
	if (UAICoverComponent* CoverComponent = Pawn->FindComponentByClass<UAICoverComponent>())
	{
		CoverComponent->ReleaseCover();
	}

	FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
}

EBTNodeResult::Type USTUFindCoverTask::AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	if (AAIController* AIController = OwnerComp.GetAIOwner())
	{
		AIController->StopMovement();

		// Ветку прервали по пути — укрытие освобождаем; стоит бот уже в нём, EndPlay/следующая
		// задача разберутся, но бросать бронь на прерванный маршрут нельзя
		if (APawn* Pawn = AIController->GetPawn())
		{
			if (UAICoverComponent* CoverComponent = Pawn->FindComponentByClass<UAICoverComponent>())
			{
				CoverComponent->ReleaseCover();
			}
		}
	}

	return EBTNodeResult::Aborted;
}
