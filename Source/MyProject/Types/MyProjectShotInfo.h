// ДЗ №9: информация об одном выстреле для репликации (Mov 04–05 из лекций).

#pragma once

#include "CoreMinimal.h"
#include "MyProjectShotInfo.generated.h"

/**
 * Один выстрел: откуда и куда стреляли.
 * Векторы квантованы — по сети летят 3 компонента вместо float, трасса
 * достаточно точная, чтобы попадать в цели.
 * Тип квалификатора (NetQuantize*) требует перечисления в UHT-включаемом файле (generated.h выше).
 */
USTRUCT()
struct FShotInfo
{
	GENERATED_BODY()

	FShotInfo() = default;

	FShotInfo(const FVector& InLocation, const FVector& InDirection)
		: Location(InLocation * 10.f)
		, Direction(InDirection)
	{
	}

	/** Место выстрела: хранится с точностью 0.1 см */
	FVector GetLocation() const { return Location * 0.1f; }

	FVector GetDirection() const { return Direction; }

private:
	UPROPERTY()
	FVector Location = FVector::ZeroVector;

	UPROPERTY()
	FVector Direction = FVector::ZeroVector;
};
