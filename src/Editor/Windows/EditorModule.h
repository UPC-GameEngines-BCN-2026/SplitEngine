#pragma once
#include <Modules/Module.h>

namespace Editor
{
	class EditorModule : public Engine::Module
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
		void DrawDebugOverlays() const;

		bool resetOverlayPositions = false;
		bool showDemoWindow = false;
		bool showTimeInfo = false;
		bool showFpsGraph = false;
	};
}