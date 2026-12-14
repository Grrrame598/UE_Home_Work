#include "AI/BTTasks/STUFleeFromTargetTask.h"

#include "AIController.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "GameFramework/Pawn.h"
#include "Navigation/PathFollowingComponent.h"
#include "NavigationSystem.h"
#include "Types/AI/BlackboardKeys.h"

USTUFleeFromTargetTask::USTUFleeFromTargetTask()
{
	NodeName = TEXT("STU Flee From Target");
	bNotifyTick = true;

	TargetActorKey.SelectedKeyName = BlackboardKeys::PlayerActor;
	TargetActorKey.AddObjectFilter(this, GET_MEMBER_NAME_CHECKED(USTUFleeFromTargetTask, TargetActorKey), AActor::StaticClass());
}

FString USTUFleeFromTargetTask::GetStaticDescription() const
{
	return FString::Printf(TEXT("Убегать от цели (ключ %s) до %.0f см"), *TargetActorKey.SelectedKeyName.ToString(), SafeDistance);
}

EBTNodeResult::Type USTUFleeFromTargetTask::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	AAIController* AIController = OwnerComp.GetAIOwner();
	APawn* Pawn = AIController ? AIController->GetPawn() : nullptr;

	if (!IsValid(Pawn) || !IsValid(Blackboard))
	{
		return EBTNodeResult::Failed;
	}

	const AActor* TargetActor = Cast<AActor>(Blackboard->GetValueAsObject(TargetActorKey.SelectedKeyName));

	// Не от кого убегать — пусть Selector проверит ветки ниже
	if (!IsValid(TargetActor))
	{
		return EBTNodeResult::Failed;
	}

	// Уже далеко — «успокоился»: успех, дерево уйдёт в патруль
	if (FVector::Dist(Pawn->GetActorLocation(), TargetActor->GetActorLocation()) >= SafeDistance)
	{
		return EBTNodeResult::Succeeded;
	}

	return StartFlee(OwnerComp, NodeMemory, TargetActor);
}

EBTNodeResult::Type USTUFleeFromTargetTask::StartFlee(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, const AActor* TargetActor)
{
	AAIController* AIController = OwnerComp.GetAIOwner();
	APawn* Pawn = AIController ? AIController->GetPawn() : nullptr;

	if (!IsValid(Pawn) || !IsValid(TargetActor))
	{
		return EBTNodeResult::Failed;
	}

	FSTUFleeMemory* Memory = CastInstanceNodeMemory<FSTUFleeMemory>(NodeMemory);
	Memory->NextRepickTime = GetWorld()->GetTimeSeconds() + RepickInterval;

	const FVector PawnLocation = Pawn->GetActorLocation();
	const FVector TargetLocation = TargetActor->GetActorLocation();

	// Направление «от цели», по горизонтали: вертикальный компонент уводил бы бота на крышу
	FVector FleeDirection = (PawnLocation - TargetLocation).GetSafeNormal2D();

	if (FleeDirection.IsNearlyZero())
	{
		// Стоим точно на цели (бывает при спавне друг в друге) — бежим просто назад
		FleeDirection = -Pawn->GetActorForwardVector().GetSafeNormal2D();
	}

	FVector DesiredLocation = PawnLocation + FleeDirection * FleeDistance;

	// Проекция на навмеш: иначе точка может оказаться в стене или в пропасти
	if (UNavigationSystemV1* NavSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld()))
	{
		FNavLocation ProjectedLocation;

		if (NavSystem->ProjectPointToNavigation(DesiredLocation, ProjectedLocation, FVector(500.f, 500.f, 500.f)))
		{
			DesiredLocation = ProjectedLocation.Location;
		}
	}

	FAIMoveRequest MoveRequest(DesiredLocation);
	MoveRequest.SetUsePathfinding(true);
	MoveRequest.SetAllowPartialPath(true);
	MoveRequest.SetAcceptanceRadius(100.f);

	const FPathFollowingRequestResult MoveResult = AIController->MoveTo(MoveRequest);

	if (MoveResult.Code == EPathFollowingRequestResult::Failed)
	{
		return EBTNodeResult::Failed;
	}

	if (MoveResult.Code == EPathFollowingRequestResult::AlreadyAtGoal)
	{
		return EBTNodeResult::Succeeded;
	}

	Memory->MoveRequestID = MoveResult.MoveId.GetID();

	return EBTNodeResult::InProgress;
}

void USTUFleeFromTargetTask::TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickTask(OwnerComp, NodeMemory, DeltaSeconds);

	AAIController* AIController = OwnerComp.GetAIOwner();
	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	APawn* Pawn = AIController ? AIController->GetPawn() : nullptr;
	FSTUFleeMemory* Memory = CastInstanceNodeMemory<FSTUFleeMemory>(NodeMemory);

	if (!IsValid(Pawn) || !IsValid(Blackboard))
	{
		FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
		return;
	}

	const AActor* TargetActor = Cast<AActor>(Blackboard->GetValueAsObject(TargetActorKey.SelectedKeyName));

	// Цель потеряна — бежать не от кого, отдаём управление дереву
	if (!IsValid(TargetActor))
	{
		AIController->StopMovement();
		FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
		return;
	}

	// Дистанция выросла достаточно — «успокоился», уходим на патруль
	if (FVector::Dist(Pawn->GetActorLocation(), TargetActor->GetActorLocation()) >= SafeDistance)
	{
		AIController->StopMovement();
		FinishLatentTask(OwnerComp, EBTNodeResult::Succeeded);
		return;
	}

	// Цель догоняет — точку бега периодически пересчитываем, иначе бот прибежит в старое место и встанет
	if (GetWorld()->GetTimeSeconds() >= Memory->NextRepickTime &&
		AIController->GetMoveStatus() == EPathFollowingStatus::Idle)
	{
		if (StartFlee(OwnerComp, NodeMemory, TargetActor) == EBTNodeResult::Failed)
		{
			FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
		}
	}
}

EBTNodeResult::Type USTUFleeFromTargetTask::AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	if (AAIController* AIController = OwnerComp.GetAIOwner())
	{
		AIController->StopMovement();
	}

	return EBTNodeResult::Aborted;
}
