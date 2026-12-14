// Базовый персонаж под управлением AI (ДЗ №8, этап C).
// Всё, что нужно боту независимо от конкретной задачи ДЗ: команда Enemy, контроллер, поворот корпуса по движению.

#pragma once

#include "CoreMinimal.h"
#include "Characters/MyPlayerCharacter.h"
#include "AICharacter.generated.h"

class UAIWeaponComponent;

/**
 * AMyPlayerCharacter + AI-настройки. Наследуемся от персонажа с командой, чтобы
 * Gameplay-логика игрока (экипировка, атрибуты) была доступна и боту.
 */
UCLASS()
class MYPROJECT_API AAICharacter : public AMyPlayerCharacter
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
