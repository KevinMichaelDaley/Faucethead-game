// Copyright Epic Games, Inc. All Rights Reserved.

#include "CustomMetaSounds.h"
#include "Modules/ModuleManager.h"
#include "PulseGeneratorMetaSounds.h"
#include "FootStepGeneratorMetaSounds.h"
#include "MetasoundDataTypeRegistrationMacro.h"
#define LOCTEXT_NAMESPACE "FCustomMetaSoundsModule"

void FCustomMetaSoundsModule::StartupModule()
{
	using namespace Metasound;
	FMetasoundFrontendRegistryContainer::Get()->RegisterPendingNodes();
	// This code will execute after your module is loaded into memory; the exact timing is specified in the .uplugin file per-module
}

void FCustomMetaSoundsModule::ShutdownModule()
{
	// This function may be called during shutdown to clean up your module.  For modules that support dynamic reloading,
	// we call this function before unloading the module.
}

#undef LOCTEXT_NAMESPACE
	
IMPLEMENT_MODULE(FCustomMetaSoundsModule, CustomMetaSounds)