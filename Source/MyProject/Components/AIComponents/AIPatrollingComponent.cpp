#include "Components/AIComponents/AIPatrollingComponent.h"

#include "Actors/PatrollingPath.h"
#include "Actors/PatrolPoint.h"
#include "Types/MyProjectTypes.h"

UAIPatrollingComponent::UAIPatrollingComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

bool UAIPatrollingComponent::CanPatrol() const
{
	if (!IsValid(PatrollingPath))
	{
		return false;
	}

	// Массив может быть непустым, но содержать только пустые элементы — тогда идти некуда (фидбек ДЗ №8, п.1)
	for (APatrolPoint* Point : PatrollingPath->GetPatrolPoints())
	{
		if (IsValid(Point))
		{
			return true;
		}
	}

	return false;
}

FVector UAIPatrollingComponent::GetWaypointLocation(int32 Index) const
{
	const TArray<APatrolPoint*>& Waypoints = IsValid(PatrollingPath) ? PatrollingPath->GetPatrolPoints() : TArray<APatrolPoint*>();

	// Пустая точка в маршруте не должна валить игру: тихо откатываемся на позицию владельца
	if (!Waypoints.IsValidIndex(Index) || !IsValid(Waypoints[Index]))
	{
		return IsValid(GetOwner()) ? GetOwner()->GetActorLocation() : FVector::ZeroVector;
	}

	return Waypoints[Index]->GetActorLocation();
}

int32 UAIPatrollingComponent::GetValidWaypointCount() const
{
	int32 Count = 0;

	if (IsValid(PatrollingPath))
	{
		for (APatrolPoint* Point : PatrollingPath->GetPatrolPoints())
		{
			if (IsValid(Point))
			{
				++Count;
			}
		}
	}

	return Count;
}

FVector UAIPatrollingComponent::SelectClosestWaypoint()
{
	if (!CanPatrol())
	{
		return FVector::ZeroVector;
	}

	const TArray<APatrolPoint*>& Waypoints = PatrollingPath->GetPatrolPoints();
	const FVector OwnerLocation = GetOwner()->GetActorLocation();

	float MinSquaredDistance = TNumericLimits<float>::Max();
	int32 ClosestIndex = 0;

	for (int32 i = 0; i < Waypoints.Num(); ++i)
	{
		if (!IsValid(Waypoints[i]))
		{
			continue;
		}

		// Сравниваем квадраты расстояний: корень не нужен, а DistSquared дешевле Dist
		const float SquaredDistance = FVector::DistSquared(OwnerLocation, GetWaypointLocation(i));

		if (SquaredDistance < MinSquaredDistance)
		{
			MinSquaredDistance = SquaredDistance;
			ClosestIndex = i;
		}
	}

	CurrentWaypointIndex = ClosestIndex;
	PingPongDirection = 1;

	return GetWaypointLocation(CurrentWaypointIndex);
}

FVector UAIPatrollingComponent::SelectNextWaypoint()
{
	if (!CanPatrol())
	{
		return FVector::ZeroVector;
	}

	const int32 LastIndex = PatrollingPath->GetPatrolPoints().Num() - 1;

	if (!PatrollingPath->GetPatrolPoints().IsValidIndex(CurrentWaypointIndex))
	{
		CurrentWaypointIndex = 0;
	}
	if (PatrollingPath->GetPatrollingType() == EPatrollingType::PingPong && LastIndex > 0)
	{
		// Маятник: на концах маршрута разворачиваемся. LastIndex > 0 защищает от зацикливания на одной точке
		if (CurrentWaypointIndex >= LastIndex)
		{
			PingPongDirection = -1;
		}
		else if (CurrentWaypointIndex <= 0)
		{
			PingPongDirection = 1;
		}

		CurrentWaypointIndex += PingPongDirection;
	}
	else
	{
		// Круг: после последней точки снова первая
		CurrentWaypointIndex = (CurrentWaypointIndex + 1) % (LastIndex + 1);
	}

	return GetWaypointLocation(CurrentWaypointIndex);
}
