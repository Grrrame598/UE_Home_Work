// Атрибуты персонажа (A3): здоровье и стамина.

#include "Components/CharacterComponents/CharacterAttributesComponent.h"

#include "GameFramework/Actor.h"
#include "MyProject.h"
#include "Characters/MyPlayerCharacter.h"
#include "Perception/AISense_Damage.h"

UCharacterAttributesComponent::UCharacterAttributesComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.1f;
}

void UCharacterAttributesComponent::BeginPlay()
{
	Super::BeginPlay();

	Health = MaxHealth;
	Stamina = MaxStamina;

	if (AActor* Owner = GetOwner())
	{
		Owner->OnTakeAnyDamage.AddDynamic(this, &UCharacterAttributesComponent::OnTakeAnyDamage);
		// Радиальный урон (граната, бочка) идёт через TakeDamage + OnTakeRadialDamage,
		// OnTakeAnyDamage его не ловит — без этих подписок HP не уменьшается
		Owner->OnTakePointDamage.AddDynamic(this, &UCharacterAttributesComponent::OnTakePointDamage);
		Owner->OnTakeRadialDamage.AddDynamic(this, &UCharacterAttributesComponent::OnTakeRadialDamage);
	}
}

void UCharacterAttributesComponent::TickComponent(float DeltaTime, ELevelTick TickType,
                                                  FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (bIsSprinting)
	{
		Stamina = FMath::Max(0.f, Stamina - SprintStaminaConsumptionVelocity * DeltaTime);
		LogTimer += DeltaTime;
		if (LogTimer >= 1.f)
		{
			LogTimer = 0.f;
			UE_LOG(LogMyProject, Log, TEXT("[Attributes] %s стамина %.0f/%.0f"),
			       *GetNameSafe(GetOwner()), Stamina, MaxStamina);
		}
		if (Stamina <= 0.f)
		{
			// Стамина кончилась — спринт выключает владелец
			bIsSprinting = false;
			if (AMyPlayerCharacter* Character = Cast<AMyPlayerCharacter>(GetOwner()))
			{
				Character->StopSprint();
			}
			UE_LOG(LogMyProject, Log, TEXT("[Attributes] %s -> стамина 0"), *GetNameSafe(GetOwner()));
		}
	}
	else
	{
		const float Before = Stamina;
		Stamina = FMath::Min(MaxStamina, Stamina + StaminaRestoreVelocity * DeltaTime);
		if (Before < Stamina)
		{
			LogTimer += DeltaTime;
			if (LogTimer >= 1.f)
			{
				LogTimer = 0.f;
				UE_LOG(LogMyProject, Log, TEXT("[Attributes] %s стамина %.0f/%.0f (восстановление)"),
				       *GetNameSafe(GetOwner()), Stamina, MaxStamina);
			}
		}
	}

	// HUD (A6): рассылаем проценты, когда они реально изменились
	const float HealthPercent = GetHealthPercent();
	const float StaminaPercent = GetStaminaPercent();
	if (!FMath::IsNearlyEqual(HealthPercent, LastHealthPercent, 0.001f) ||
		!FMath::IsNearlyEqual(StaminaPercent, LastStaminaPercent, 0.001f))
	{
		LastHealthPercent = HealthPercent;
		LastStaminaPercent = StaminaPercent;
		OnAttributesChanged.Broadcast(HealthPercent, StaminaPercent);
	}
}

float UCharacterAttributesComponent::GetHealthPercent() const
{
	return MaxHealth > 0.f ? Health / MaxHealth : 0.f;
}

void UCharacterAttributesComponent::RestoreHealth(float Amount)
{
	if (Amount <= 0.f || Health <= 0.f)
	{
		return;
	}

	const float Before = Health;
	Health = FMath::Min(MaxHealth, Health + Amount);
	if (Health > Before)
	{
		UE_LOG(LogMyProject, Log, TEXT("[Attributes] %s лечение +%.0f, HP %.0f/%.0f"),
		       *GetNameSafe(GetOwner()), Health - Before, Health, MaxHealth);
	}
}


float UCharacterAttributesComponent::GetStaminaPercent() const
{
	return MaxStamina > 0.f ? Stamina / MaxStamina : 0.f;
}

void UCharacterAttributesComponent::OnTakeRadialDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType,
                                                      FVector Origin, const FHitResult& HitInfo,
                                                      AController* InstigatedBy, AActor* DamageCauser)
{
	// Радиальный урон приходит только этим путём — переводим в общую обработку HP/урона
	OnTakeAnyDamage(DamagedActor, Damage, DamageType, InstigatedBy, DamageCauser);
}

void UCharacterAttributesComponent::OnTakePointDamage(AActor* DamagedActor, float Damage, AController* InstigatedBy,
                                                      FVector HitLocation, UPrimitiveComponent* FHitComponent,
                                                      FName BoneName, FVector ShotFromDirection,
                                                      const UDamageType* DamageType, AActor* DamageCauser)
{
	OnTakeAnyDamage(DamagedActor, Damage, DamageType, InstigatedBy, nullptr);
}

void UCharacterAttributesComponent::OnTakeAnyDamage(AActor* DamagedActor, float Damage,
                                                    const UDamageType* DamageType,
                                                    AController* InstigatedBy, AActor* DamageCauser)
{
	if (Damage <= 0.f || Health <= 0.f)
	{
		return;
	}

	Health = FMath::Max(0.f, Health - Damage);
	UE_LOG(LogMyProject, Log, TEXT("[Attributes] %s получил %.0f урона, HP %.0f/%.0f"),
	       *GetNameSafe(DamagedActor), Damage, Health, MaxHealth);

	// Damage-sense бота: ApplyDamage сам его не питает, отчёт отправляем вручную,
	// иначе STUHasDamageDecorator никогда не взведётся и бот не пойдёт в укрытие
	if (IsValid(DamagedActor))
	{
		const FVector HitLocation = DamageCauser ? DamageCauser->GetActorLocation() : DamagedActor->GetActorLocation();
		// У гранаты DamageCauser — снаряд, который сразу уничтожается: для перцепции нужен стрелок
		AActor* PerceivedCauser = DamageCauser;
		if (InstigatedBy && InstigatedBy->GetPawn())
		{
			PerceivedCauser = InstigatedBy->GetPawn();
		}
		UAISense_Damage::ReportDamageEvent(GetWorld(), DamagedActor, PerceivedCauser, Damage, HitLocation, HitLocation);
	}

	if (Health <= 0.f)
	{
		UE_LOG(LogMyProject, Warning, TEXT("[Attributes] %s погиб"), *GetNameSafe(GetOwner()));
		OnDeath.Broadcast();
	}
}
