// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class MyProject : ModuleRules
{
	public MyProject(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "HeadMountedDisplay", "EnhancedInput", "Niagara", "UMG", "Slate", "SlateCore" });

		// ДЗ №8: AIModule — AAIController/AIPerception, GameplayTasks — база узлов Behavior Tree (UBTTaskNode,
		// UBTService), NavigationSystem — UNavigationSystemV1 (поиск точки, PathFollowing из BT).
		PublicDependencyModuleNames.AddRange(new string[] { "AIModule", "GameplayTasks", "NavigationSystem" });

		// В модуле нет папок Public/Private, поэтому UE не добавляет корень модуля в include-пути.
		// Без этого не находятся include вида "Types/MyProjectTypes.h" из подпапок (Actors/, Animation/, Components/).
		PrivateIncludePaths.Add(ModuleDirectory);
	}
}
