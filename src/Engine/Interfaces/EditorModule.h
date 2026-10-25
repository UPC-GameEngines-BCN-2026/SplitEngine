#pragma once

#include <Engine/Interfaces/Module.h>

class EditorModule : public Module
{
public:
	bool Init() override;
	void PreUpdate(float dt) override;
	void PostUpdate(float dt) override;
	void EndFrame() override;
	void Destroy() override;

private:
	void BuildDockSpace();
	void DrawMainMenuBar();

	bool showDemoWindow = false;
};