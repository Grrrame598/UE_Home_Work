#include "AI/Characters/AICharacter.h"

#include "Components/AIComponents/AIWeaponComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Types/MyProjectTypes.h"

AAICharacter::AAICharacter()
{
	// Бот в команде врага: AIPerception игрока видит его как enemy, и наоборот
	SetTeamByEnum(static_cast<uint8>(ETeamID::Enemy));

	// Оружие бота: спавн и выстрел, без слотов/кобуры (этап D)
	AIWeaponComponent = CreateDefaultSubobject<UAIWeaponComponent>(TEXT("AIWeapon"));

	// Автоповорот: сервисы/таски не крутят корпус вручную, движение само доворачивает персонажа
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 360.f, 0.f);
	GetCharacterMovement()->MaxWalkSpeed = 450.f;

	// У бота нет камеры игрока — прячем её от рендера, чтобы не тратить кадры и не ловить лишние проверки
	if (USpringArmComponent* SpringArm = GetCameraBoom())
	{
		SpringArm->bDoCollisionTest = false;
		SpringArm->SetUsingAbsoluteRotation(true);
	}

	// Инстанс-контроллер задаётся в BP_AIBot (AMyAIController или его BP-потомок)
	AIControllerClass = nullptr;
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
}
