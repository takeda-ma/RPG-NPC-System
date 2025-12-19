// Copyright Epic Games, Inc. All Rights Reserved.

#include "NPCFramework.h"

#define LOCTEXT_NAMESPACE "FNPCFrameworkModule"

void FNPCFrameworkModule::StartupModule()
{
	// This code will execute after your module is loaded into memory
	// The exact timing is specified in the .uplugin file per-module
	
	UE_LOG(LogTemp, Log, TEXT("NPCFramework: Module started"));
}

void FNPCFrameworkModule::ShutdownModule()
{
	// This function may be called during shutdown to clean up your module.
	// For modules that support dynamic reloading, we call this function before unloading the module.
	
	UE_LOG(LogTemp, Log, TEXT("NPCFramework: Module shutdown"));
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FNPCFrameworkModule, NPCFramework)
