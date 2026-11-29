// Базовый персонаж под управлением AI (ДЗ №8, этап C).
// Всё, что нужно боту независимо от конкретной задачи ДЗ: команда Enemy, контроллер, поворот корпуса по движению.

#pragma once

#include "CoreMinimal.h"
#include "MyProjectCharacter.h"
#include "AICharacter.generated.h"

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
};
