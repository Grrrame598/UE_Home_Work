#include "AI/BTTasks/STUPickupWeaponTask.h"

#include "Actors/Equipment/PickupWeapon.h"
#include "AIController.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Components/AIComponents/AIWeaponComponent.h"
#include "GameFramework/Pawn.h"
#include "MyProject.h"
#include "Types/AI/BlackboardKeys.h"

USTUPickupWeaponTask::USTUPickupWeaponTask()
{
	NodeName = TEXT("STU Pickup Weapon");

	PickupActorKey.SelectedKeyName = BlackboardKeys::WeaponPickup;

	PickupActorKey.AddObjectFilter(this, GET_MEMBER_NAME_CHECKED(USTUPickupWeaponTask, PickupActorKey), APickupWeapon::StaticClass());
	HasWeaponKey.SelectedKeyName = BlackboardKeys::HasWeapon;
}

FString USTUPickupWeaponTask::GetStaticDescription() const
{
	return FString::Printf(TEXT("Подобрать оружие в %.0f см, включить ключ %s"),
		PickupRadius, *HasWeaponKey.SelectedKeyName.ToString());
}

EBTNodeResult::Type USTUPickupWeaponTask::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* AIController = OwnerComp.GetAIOwner();
	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	APawn* Pawn = AIController ? AIController->GetPawn() : nullptr;

	if (!IsValid(Pawn) || !IsValid(Blackboard))
	{
		return EBTNodeResult::Failed;
	}

	APickupWeapon* Pickup = Cast<APickupWeapon>(Blackboard->GetValueAsObject(PickupActorKey.SelectedKeyName));

	if (!IsValid(Pickup) || !Pickup->IsAvailable())
	{
		// Оружие уже забрали/удалили — пусть дерево заново ищет
		Blackboard->ClearValue(PickupActorKey.SelectedKeyName);

		return EBTNodeResult::Failed;
	}

	// 2D-дистанция: пикап лежит на земле, разница по Z давала ложный отказ
	const float Distance = FVector::Dist2D(Pawn->GetActorLocation(), Pickup->GetActorLocation());

	if (Distance > PickupRadius)
	{
		// Не добежали (например, упёрлись в стену) — Fail, дерево вернётся к поиску/убеганию
		return EBTNodeResult::Failed;
	}

	UAIWeaponComponent* WeaponComponent = Pawn->FindComponentByClass<UAIWeaponComponent>();

	if (!IsValid(WeaponComponent) || !WeaponComponent->PickupWeapon(Pickup))
	{
		return EBTNodeResult::Failed;
	}

	Blackboard->SetValueAsBool(HasWeaponKey.SelectedKeyName, true);
	Blackboard->ClearValue(PickupActorKey.SelectedKeyName);

	return EBTNodeResult::Succeeded;
}
