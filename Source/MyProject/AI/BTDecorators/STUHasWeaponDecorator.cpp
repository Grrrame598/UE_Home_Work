#include "AI/BTDecorators/STUHasWeaponDecorator.h"

#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"

USTUHasWeaponDecorator::USTUHasWeaponDecorator()
{
	NodeName = TEXT("STU Has Weapon");
	HasWeaponKey.SelectedKeyName = BlackboardKeys::HasWeapon;
}

FString USTUHasWeaponDecorator::GetStaticDescription() const
{
	return FString::Printf(TEXT("Есть оружие (ключ %s)"), *HasWeaponKey.SelectedKeyName.ToString());
}

bool USTUHasWeaponDecorator::CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const
{
	const UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();

	if (!IsValid(Blackboard))
	{
		return false;
	}

	return Blackboard->GetValueAsBool(HasWeaponKey.SelectedKeyName);
}
