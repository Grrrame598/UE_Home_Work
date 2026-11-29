#include "AI/BTDecorators/STUHasDamageDecorator.h"

#include "AI/Controllers/MyAIController.h"
#include "BehaviorTree/BehaviorTreeComponent.h"

USTUHasDamageDecorator::USTUHasDamageDecorator()
{
	NodeName = TEXT("STU Has Damage");
}

FString USTUHasDamageDecorator::GetStaticDescription() const
{
	return TEXT("Бот недавно получил урон (Damage sense)");
}

bool USTUHasDamageDecorator::CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const
{
	const AMyAIController* MyController = Cast<AMyAIController>(OwnerComp.GetAIOwner());
	return IsValid(MyController) && MyController->HasRecentDamage();
}
