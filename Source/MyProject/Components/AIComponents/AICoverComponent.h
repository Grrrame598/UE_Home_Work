// Поиск и удержание укрытия (ДЗ №8, этап E).

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AICoverComponent.generated.h"

class ACoverPoint;

/**
 * Поиск ближайшего свободного ACoverPoint в радиусе (сфера-оверлап по профилю Pawn)
 * и бронь найденной точки на время, пока бот в ней стоит.
 * Позицию бота в укрытии выставляет STUFindCoverTask, компонент только ищет и бронирует.
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class MYPROJECT_API UAICoverComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UAICoverComponent();

	/**
	 * Ближайшее свободное укрытие в радиусе поиска.
	 * @param ThreatLocation где враг: из двух свободных выбираем то, что дальше от угрозы
	 * @return nullptr — свободных укрытий нет (или они все ближе к врагу, чем бот)
	 */
	UFUNCTION(BlueprintCallable, Category = "AI|Cover")
	ACoverPoint* FindCoverPoint(const FVector& ThreatLocation) const;

	/** Занять укрытие (бронь + запоминание своего) */
	UFUNCTION(BlueprintCallable, Category = "AI|Cover")
	bool OccupyCover(ACoverPoint* CoverPoint);

	/** Освободить текущее укрытие, если оно есть */
	UFUNCTION(BlueprintCallable, Category = "AI|Cover")
	void ReleaseCover();

	/** Текущее укрытие (nullptr — не в укрытии) */
	UFUNCTION(BlueprintPure, Category = "AI|Cover")
	ACoverPoint* GetCurrentCover() const { return CurrentCover; }

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Радиус поиска укрытий, см */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Cover", meta = (ClampMin = "100.0"))
	float SearchRadius = 1500.f;

	/** Радиус сферы-оверлапа (касание, а не центр в центре): маркер — точка, а не габарит */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Cover", meta = (ClampMin = "10.0"))
	float OverlapRadius = 200.f;

private:
	/** Текущее занятое укрытие */
	UPROPERTY()
	ACoverPoint* CurrentCover = nullptr;
};
