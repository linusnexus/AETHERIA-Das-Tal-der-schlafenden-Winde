// Nur im Unreal-Build uebersetzt (Tests/CMakeLists.txt schliesst diese Datei aus).
// Der Kern laedt frueh (PostConfigInit) und meldet dabei den Shader-Ordner an, bevor Materialien uebersetzt werden.
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "ShaderCore.h"

class FAetheriaCoreModule : public IModuleInterface
{
public:
	virtual void StartupModule() override
	{
		const FString Dir = FPaths::Combine(FPaths::ProjectDir(), TEXT("Shaders"));
		if (FPaths::DirectoryExists(Dir)) { AddShaderSourceDirectoryMapping(TEXT("/Aetheria"), Dir); } // im fertigen Spiel gibt es den Ordner nicht mehr
	}
};
IMPLEMENT_MODULE(FAetheriaCoreModule, AetheriaCore);
