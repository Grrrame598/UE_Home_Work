// Бот ДЗ №8: AI-персонаж с компонентом патрулирования (этап C).

#pragma once

#include "CoreMinimal.h"
#include "AI/Characters/AICharacter.h"
#include "AICharacter_Bot.generated.h"

class UAIPatrollingComponent;
class UAICoverComponent;

/**
 * Патрульный бот. Маршрут ставится на инстансе в редакторе (AIPatrollingComponent::PatrollingPath),
 * дерево поведения запускает AMyAIController при Possess.
 */
UCLASS()
class MYPROJECT_API AAICharacter_Bot : public AAICharacter
{
	GENERATED_BODY()

public:
	AAICharacter_Bot();

	FORCEINLINE UAIPatrollingComponent* GetAIPatrollingComponent() const { return AIPatrollingComponent; }

	FORCEINLINE UAICoverComponent* GetAICoverComponent() const { return AICoverComponent; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI")
	UAIPatrollingComponent* AIPatrollingComponent;

	/** Поиск/бронь укрытий (этап E) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI")
	UAICoverComponent* AICoverComponent;
};
