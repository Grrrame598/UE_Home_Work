#include "AI/BTTasks/STURotateToTargetTask.h"

#include "AIController.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "GameFramework/Pawn.h"
#include "Types/AI/BlackboardKeys.h"

USTURotateToTargetTask::USTURotateToTargetTask()
{
	NodeName = TEXT("STU Rotate To Target");
	// Доворот идёт во времени: нужен Tick, иначе задача завершится мгновенно
	bNotifyTick = true;

	TargetActorKey.SelectedKeyName = BlackboardKeys::PlayerActor;
	TargetActorKey.AddObjectFilter(this, GET_MEMBER_NAME_CHECKED(USTURotateToTargetTask, TargetActorKey), AActor::StaticClass());
}

FString USTURotateToTargetTask::GetStaticDescription() const
{
	return FString::Printf(TEXT("Развернуться на цель (ключ %s)"), *TargetActorKey.SelectedKeyName.ToString());
}

EBTNodeResult::Type USTURotateToTargetTask::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* AIController = OwnerComp.GetAIOwner();
	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	APawn* Pawn = AIController ? AIController->GetPawn() : nullptr;

	if (!IsValid(Pawn) || !IsValid(Blackboard))
	{
		return EBTNodeResult::Failed;
	}

	AActor* TargetActor = Cast<AActor>(Blackboard->GetValueAsObject(TargetActorKey.SelectedKeyName));

	if (!IsValid(TargetActor))
	{
		return EBTNodeResult::Failed;
	}

	// Фокус — чтобы трасса/движение знали о цели; корпус крутим сами, потому что у AAICharacter
	// включён bOrientRotationToMovement и фокус его не поворачивает
	AIController->SetFocus(TargetActor, EAIFocusPriority::Gameplay);

	const FRotator DesiredRotation =
		(TargetActor->GetActorLocation() - Pawn->GetActorLocation()).Rotation();

	// Рывком — только если скорость не ограничена: иначе доворот идёт в TickTask
	if (RotationSpeed <= 0.f ||
		FMath::Abs(FMath::FindDeltaAngleDegrees(Pawn->GetActorRotation().Yaw, DesiredRotation.Yaw)) <= 5.f)
	{
		Pawn->SetActorRotation(FRotator(0.f, DesiredRotation.Yaw, 0.f));
		return EBTNodeResult::Succeeded;
	}

	return EBTNodeResult::InProgress;
}

void USTURotateToTargetTask::TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickTask(OwnerComp, NodeMemory, DeltaSeconds);

	AAIController* AIController = OwnerComp.GetAIOwner();
	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	APawn* Pawn = AIController ? AIController->GetPawn() : nullptr;

	if (!IsValid(Pawn) || !IsValid(Blackboard))
	{
		FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
		return;
	}

	AActor* TargetActor = Cast<AActor>(Blackboard->GetValueAsObject(TargetActorKey.SelectedKeyName));

	if (!IsValid(TargetActor))
	{
		FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
		return;
	}

	const FRotator DesiredRotation = (TargetActor->GetActorLocation() - Pawn->GetActorLocation()).Rotation();
	const FRotator NewRotation = FMath::RInterpConstantTo(Pawn->GetActorRotation(), DesiredRotation, DeltaSeconds, RotationSpeed);
	Pawn->SetActorRotation(FRotator(0.f, NewRotation.Yaw, 0.f));

	if (FMath::Abs(FMath::FindDeltaAngleDegrees(NewRotation.Yaw, DesiredRotation.Yaw)) <= 5.f)
	{
		FinishLatentTask(OwnerComp, EBTNodeResult::Succeeded);
	}
}

EBTNodeResult::Type USTURotateToTargetTask::AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	if (AAIController* AIController = OwnerComp.GetAIOwner())
	{
		AIController->ClearFocus(EAIFocusPriority::Gameplay);
	}

	return EBTNodeResult::Aborted;
}
