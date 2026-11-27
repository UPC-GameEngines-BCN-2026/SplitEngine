#pragma once

#include "Module.h"
#include <mono/jit/jit.h>
#include <mono/metadata/assembly.h>

class ScriptModule : public Module
{
public:
	ScriptModule();
	~ScriptModule();

	bool Init() override;
	void Start() override;
	void Update(float dt) override;

private:
	MonoDomain* domain = nullptr;
	MonoAssembly* assembly = nullptr;
	MonoImage* image = nullptr;
};