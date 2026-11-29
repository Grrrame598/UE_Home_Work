#include "AI/Characters/AICharacter_Bot.h"

#include "AI/Controllers/MyAIController.h"
#include "Components/AIComponents/AICoverComponent.h"
#include "Components/AIComponents/AIPatrollingComponent.h"

AAICharacter_Bot::AAICharacter_Bot()
{
	AIPatrollingComponent = CreateDefaultSubobject<UAIPatrollingComponent>(TEXT("AIPatrolling"));

	AICoverComponent = CreateDefaultSubobject<UAICoverComponent>(TEXT("AICover"));

	// Без контроллера в C++ бот не запустит BT; BP_AIBot может подменить своим потомком
	AIControllerClass = AMyAIController::StaticClass();
}
