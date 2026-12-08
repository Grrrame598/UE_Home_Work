// Точка укрытия для AI (ДЗ №8, этап E).
// Актор-маркер: сам ничего не ищет, его находят через UAICoverComponent (сфера-оверлап).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CoverPoint.generated.h"

class UBillboardComponent;

/**
 * Укрытие. Поза = трансформ актора: персонаж встаёт в точку актора и смотрит его forward'ом
 * (в редакторе крутим стрелку так, чтобы forward был «спиной к стене»).
 */
UCLASS(Blueprintable)
class MYPROJECT_API ACoverPoint : public AActor
{
	GENERATED_BODY()

public:
	ACoverPoint();

	/** Занято ли укрытие (одно укрытие — один бот) */
	UFUNCTION(BlueprintPure, Category = "Cover")
	bool IsTaken() const { return bIsTaken; }

	/** Занять укрытие. false — если уже занято другим */
	UFUNCTION(BlueprintCallable, Category = "Cover")
	bool Occupy(AActor* ByActor);

	/** Освободить (вызывает бот, покидая укрытие). Чужой актор укрытие не освобождает */
	UFUNCTION(BlueprintCallable, Category = "Cover")
	void Release(AActor* ByActor);

	/** Позиция, куда встаёт персонаж: у земли, а не в точке маркера (маркер обычно на уровень глаз) */
	UFUNCTION(BlueprintPure, Category = "Cover")
	FVector GetCoverLocation() const;

	/** Куда смотреть, стоя в укрытии (спина к стене) */
	UFUNCTION(BlueprintPure, Category = "Cover")
	FRotator GetCoverRotation() const { return GetActorRotation(); }

protected:
	/** Визуализация в редакторе, в игре скрыта */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cover")
	UBillboardComponent* SpriteComponent;

	/** Укрытие занято */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Cover")
	bool bIsTaken = false;

	/** Кто занял (для Release: чужой не освобождает) */
	UPROPERTY()
	TWeakObjectPtr<AActor> Occupant;

	/** Смещение вниз от маркера до позиции персонажа, см */
	UPROPERTY(EditAnywhere, Category = "Cover")
	float VerticalOffset = 90.f;
};
