#include "AI/Services/STUUpdateWeaponStatusService.h"

#include "AIController.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Components/AIComponents/AIWeaponComponent.h"
#include "GameFramework/Pawn.h"

USTUUpdateWeaponStatusService::USTUUpdateWeaponStatusService()
{
	NodeName = TEXT("STU Update Weapon Status");
	// Чаще сервиса стрельбы не нужно: HasWeapon меняется только в момент подбора
	Interval = 0.25f;
	bNotifyTick = true;

	HasWeaponKey.SelectedKeyName = BlackboardKeys::HasWeapon;
}

FString USTUUpdateWeaponStatusService::GetStaticDescription() const
{
	return FString::Printf(TEXT("Писать наличие оружия в ключ %s"), *HasWeaponKey.SelectedKeyName.ToString());
}

void USTUUpdateWeaponStatusService::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);

	AAIController* AIController = OwnerComp.GetAIOwner();
	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	APawn* Pawn = AIController ? AIController->GetPawn() : nullptr;

	if (!IsValid(Pawn) || !IsValid(Blackboard))
	{
		return;
	}

	const UAIWeaponComponent* WeaponComponent = Pawn->FindComponentByClass<UAIWeaponComponent>();

	Blackboard->SetValueAsBool(HasWeaponKey.SelectedKeyName, IsValid(WeaponComponent) && WeaponComponent->HasWeapon());
}
