// Атрибуты персонажа (A3): здоровье и стамина.

#include "Components/CharacterComponents/CharacterAttributesComponent.h"

#include "GameFramework/Actor.h"
#include "Engine/Engine.h"
#include "MyProject.h"
#include "Characters/MyPlayerCharacter.h"
#include "Perception/AISense_Damage.h"
#include "Net/UnrealNetwork.h"

UCharacterAttributesComponent::UCharacterAttributesComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.1f;

	// ДЗ №9: без этого Health не уедет клиентам (HUD цели не увидит урона)
	SetIsReplicatedByDefault(true);
}

void UCharacterAttributesComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UCharacterAttributesComponent, Health);
}

void UCharacterAttributesComponent::OnRep_Health(float OldHealth)
{
	UE_LOG(LogMyProject, Log, TEXT("[Attributes] %s HP из реплики %.0f -> %.0f"),
	       *GetNameSafe(GetOwner()), OldHealth, Health);
	BroadcastAttributes();
}

void UCharacterAttributesComponent::BroadcastAttributes()
{
	const float HealthPercent = GetHealthPercent();
	const float StaminaPercent = GetStaminaPercent();
	LastHealthPercent = HealthPercent;
	LastStaminaPercent = StaminaPercent;
	OnAttributesChanged.Broadcast(HealthPercent, StaminaPercent);
}

void UCharacterAttributesComponent::BeginPlay()
{
	Super::BeginPlay();

	Health = MaxHealth;
	Stamina = MaxStamina;

	if (AActor* Owner = GetOwner())
	{
		Owner->OnTakeAnyDamage.AddDynamic(this, &UCharacterAttributesComponent::OnTakeAnyDamage);
		// ВАЖНО: OnTakePointDamage/OnTakeRadialDamage НЕ подписываем — движок после них сам вызывает
		// OnTakeAnyDamage (AActor::TakeDamage), иначе урон списывается дважды
	}
}

void UCharacterAttributesComponent::TickComponent(float DeltaTime, ELevelTick TickType,
                                                  FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (bIsSprinting)
	{
		Stamina = FMath::Max(0.f, Stamina - SprintStaminaConsumptionVelocity * DeltaTime);
		if (Stamina <= 0.f)
		{
			// Стамина кончилась — спринт выключает владелец
			bIsSprinting = false;
			if (AMyPlayerCharacter* Character = Cast<AMyPlayerCharacter>(GetOwner()))
			{
				Character->StopSprint();
				Character->SetOutOfStamina(true);
			}
		}
	}
	else
	{
		Stamina = FMath::Min(MaxStamina, Stamina + StaminaRestoreVelocity * DeltaTime);
		// A3: состояние out of stamina снимается только на полном восстановлении
		if (Stamina >= MaxStamina)
		{
			if (AMyPlayerCharacter* Character = Cast<AMyPlayerCharacter>(GetOwner()))
			{
				Character->SetOutOfStamina(false);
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

void UCharacterAttributesComponent::RestoreStamina(float Amount)
{
	if (Amount <= 0.f)
	{
		return;
	}

	const float Before = Stamina;
	Stamina = FMath::Min(MaxStamina, Stamina + Amount);
	if (Stamina > Before)
	{
		UE_LOG(LogMyProject, Log, TEXT("[Attributes] %s стамина +%.0f, %.0f/%.0f"),
		       *GetNameSafe(GetOwner()), Stamina - Before, Stamina, MaxStamina);
		BroadcastAttributes();
	}
}

	/* Убраны осознанно: движок сам зовёт OnTakeAnyDamage после Point/Radial — иначе урон дважды (фидбек ДЗ №8, п.3) */

void UCharacterAttributesComponent::OnTakeAnyDamage(AActor* DamagedActor, float Damage,
                                                    const UDamageType* DamageType,
                                                    AController* InstigatedBy, AActor* DamageCauser)
{
	if (Damage <= 0.f || Health <= 0.f)
	{
		return;
	}

	Health = FMath::Max(0.f, Health - Damage);
	// ДЗ №9: OnRep на сервере не зовётся — HUD слушателей обновляем сами (вместе с репликой уйдёт клиентам)
	BroadcastAttributes();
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
