#pragma once

#include <SDL3/SDL.h>
#include <functional>
#include <unordered_map>
/*Engine should not include Editor classes*/ #include "../Editor/Windows/WindowsManagerSystem.h"
#include "DropContext.h"

namespace Engine
{
	using namespace Editor;

	class DropHandler {
	public:
		static DropHandler& Get()
		{
			static DropHandler instance;
			return instance;
		}

		void AddGlobalDropHandler(std::function<void(DropContext)> handler) {
			dropHandlers["_GLOBAL_"] = handler;
		}

		void AddGlobalHoverHandler(std::function<void(DropContext)> handler) {
			hoverHandlers["_GLOBAL_"] = handler;
		}

		void AddDropHandler(std::string windowName, std::function<void(DropContext)> handler) {
			dropHandlers[windowName] = handler;
		}

		void AddHoverHandler(std::string windowName, std::function<void(DropContext)> handler) {
			hoverHandlers[windowName] = handler;
		}

		void RemoveDropHandler(std::string windowName) {
			dropHandlers.erase(windowName);
		}

		void RemoveHoverHandler(std::string windowName) {
			hoverHandlers.erase(windowName);
		}

		bool HandleDrop(SDL_DropEvent event)
		{
			if (event.type != SDL_EVENT_DROP_FILE) return false;
			auto& ctx = DropContext{ event.x, event.x, event.data };
			for (const auto& [window, handler] : dropHandlers) {
				if (window == "_GLOBAL_")
				{
					handler(ctx);
					continue;
				}

				WindowsManager* win = WindowsManagerSystem::Get()->GetWindowByName(window);
				if (win->IsInsideWindow({ event.x, event.y })) handler(ctx);
			}
			return true;
		}

		bool HandleHover(SDL_DropEvent event)
		{
			if (event.type != SDL_EVENT_DROP_POSITION) return false;
			auto& ctx = DropContext{ event.x, event.x, event.data };
			for (const auto& [window, handler] : hoverHandlers) {
				if (window == "_GLOBAL_")
				{
					handler(ctx);
					continue;
				}

				WindowsManager* win = WindowsManagerSystem::Get()->GetWindowByName(window);
				if (win->IsInsideWindow({ event.x, event.y })) handler(ctx);
			}
			return true;
		}

	private:
		std::unordered_map<std::string, std::function<void(DropContext)>> dropHandlers;
		std::unordered_map<std::string, std::function<void(DropContext)>> hoverHandlers;
	};
}