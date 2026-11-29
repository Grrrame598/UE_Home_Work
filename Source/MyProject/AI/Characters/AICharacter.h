// Базовый персонаж под управлением AI (ДЗ №8, этап C).
// Всё, что нужно боту независимо от конкретной задачи ДЗ: команда Enemy, контроллер, поворот корпуса по движению.

#pragma once

#include "CoreMinimal.h"
#include "MyProjectCharacter.h"
#include "AICharacter.generated.h"

class UAIWeaponComponent;

/**
 * AMyProjectCharacter + AI-настройки. Наследуемся от персонажа с командой, чтобы
 * Gameplay-логика игрока (экипировка) была доступна и боту на следующих этапах (этап D — UAIWeaponComponent).
 */
UCLASS()
class MYPROJECT_API AAICharacter : public AMyProjectCharacter
{
	GENERATED_BODY()

public:
	AAICharacter();

	FORCEINLINE UAIWeaponComponent* GetAIWeaponComponent() const { return AIWeaponComponent; }

protected:
	/** Оружие бота: спавнит и стреляет (этап D). Появится раньше остальных компонентов — в BeginPlay */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI")
	UAIWeaponComponent* AIWeaponComponent;
};
