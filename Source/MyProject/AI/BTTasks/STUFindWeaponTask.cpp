#include "AI/BTTasks/STUFindWeaponTask.h"

#include "Actors/Equipment/PickupWeapon.h"
#include "AIController.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "MyProject.h"

USTUFindWeaponTask::USTUFindWeaponTask()
{
	NodeName = TEXT("STU Find Weapon");

	PickupActorKey.SelectedKeyName = BlackboardKeys::WeaponPickup;
	// Позицию пишем в общий NextLocation: его же по умолчанию читает STUMoveToWeaponTask
	PickupLocationKey.SelectedKeyName = BlackboardKeys::NextLocation;

	PickupActorKey.AddObjectFilter(this, GET_MEMBER_NAME_CHECKED(USTUFindWeaponTask, PickupActorKey), APickupWeapon::StaticClass());
}

FString USTUFindWeaponTask::GetStaticDescription() const
{
	return FString::Printf(TEXT("Найти оружие в радиусе %.0f см (ключ %s)"),
		SearchRadius, *PickupActorKey.SelectedKeyName.ToString());
}

EBTNodeResult::Type USTUFindWeaponTask::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* AIController = OwnerComp.GetAIOwner();
	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	APawn* Pawn = AIController ? AIController->GetPawn() : nullptr;

	if (!IsValid(Pawn) || !IsValid(Blackboard))
	{
		return EBTNodeResult::Failed;
	}

	const FVector PawnLocation = Pawn->GetActorLocation();
	const float SquaredRadius = FMath::Square(SearchRadius);

	APickupWeapon* BestPickup = nullptr;
	float BestSquaredDistance = TNumericLimits<float>::Max();

	for (TActorIterator<APickupWeapon> It(OwnerComp.GetWorld()); It; ++It)
	{
		APickupWeapon* Pickup = *It;

		if (!IsValid(Pickup) || !Pickup->IsAvailable())
		{
			continue;
		}

		const float SquaredDistance = FVector::DistSquared(PawnLocation, Pickup->GetActorLocation());

		// Сравниваем квадраты: корень не нужен
		if (SquaredDistance <= SquaredRadius && SquaredDistance < BestSquaredDistance)
		{
			BestSquaredDistance = SquaredDistance;
			BestPickup = Pickup;
		}
	}

	Blackboard->SetValueAsVector(PickupLocationKey.SelectedKeyName, IsValid(BestPickup) ? BestPickup->GetActorLocation() : FVector::ZeroVector);

	// Не оружия в радиусе — Fail: Selector переключится на убегание
	if (!IsValid(BestPickup))
	{
		Blackboard->ClearValue(PickupActorKey.SelectedKeyName);

		return EBTNodeResult::Failed;
	}

	Blackboard->SetValueAsObject(PickupActorKey.SelectedKeyName, BestPickup);
	Blackboard->SetValueAsVector(PickupLocationKey.SelectedKeyName, BestPickup->GetActorLocation());


	return EBTNodeResult::Succeeded;
}
