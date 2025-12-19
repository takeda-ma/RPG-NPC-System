// Copyright Epic Games, Inc. All Rights Reserved.

#include "Settings/NPCFrameworkSettings.h"

UNPCFrameworkSettings::UNPCFrameworkSettings()
{
	// Initialize default clock configuration
	DefaultClockConfig.TimeScale = 1.0f;
	DefaultClockConfig.DaysPerSeason = 28;
	DefaultClockConfig.SeasonsPerYear = 4;
	DefaultClockConfig.DayStartHour = 6;
	DefaultClockConfig.DayEndHour = 2;

	// Initialize starting date/time (Year 1, Spring, Day 1, 6:00 AM)
	StartingDateTime.Year = 1;
	StartingDateTime.Season = EGameSeason::Spring;
	StartingDateTime.Day = 1;
	StartingDateTime.Hour = 6;
	StartingDateTime.Minute = 0;

	// Initialize default asset paths
	FDirectoryPath DefaultDefinitionPath;
	DefaultDefinitionPath.Path = TEXT("/Game/NPC/Definitions");
	NPCDefinitionPaths.Add(DefaultDefinitionPath);

	FDirectoryPath DefaultSchedulePath;
	DefaultSchedulePath.Path = TEXT("/Game/NPC/Schedules");
	NPCSchedulePaths.Add(DefaultSchedulePath);

	FDirectoryPath DefaultArchetypePath;
	DefaultArchetypePath.Path = TEXT("/Game/NPC/VisualArchetypes");
	VisualArchetypePaths.Add(DefaultArchetypePath);
}

#if WITH_EDITOR
FText UNPCFrameworkSettings::GetSectionText() const
{
	return NSLOCTEXT("NPCFramework", "SettingsSectionText", "NPC Framework");
}

FText UNPCFrameworkSettings::GetSectionDescription() const
{
	return NSLOCTEXT("NPCFramework", "SettingsSectionDescription", 
		"Configure the NPC Framework plugin settings including time system, visual pooling, and asset discovery.");
}
#endif

const UNPCFrameworkSettings* UNPCFrameworkSettings::Get()
{
	return GetDefault<UNPCFrameworkSettings>();
}

UNPCFrameworkSettings* UNPCFrameworkSettings::GetMutable()
{
	return GetMutableDefault<UNPCFrameworkSettings>();
}
