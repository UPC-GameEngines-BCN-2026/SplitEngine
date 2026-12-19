#pragma once

#include <SDL3/SDL.h>
#include <functional>
#include <string>
#include <unordered_map>
#include "DropContext.h"

namespace Engine
{
	class DropHandler {
	public:
		using WindowHitTest = std::function<bool(const std::string& windowName, float x, float y)>;

		static DropHandler& Get()
		{
			static DropHandler instance;
			return instance;
		}

		void SetWindowHitTest(WindowHitTest test) { hitTest = std::move(test); }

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
			Dispatch(dropHandlers, event);
			return true;
		}

		bool HandleHover(SDL_DropEvent event)
		{
			if (event.type != SDL_EVENT_DROP_POSITION) return false;
			Dispatch(hoverHandlers, event);
			return true;
		}

	private:
		using HandlerMap = std::unordered_map<std::string, std::function<void(DropContext)>>;

		void Dispatch(const HandlerMap& handlers, const SDL_DropEvent& event)
		{
			DropContext ctx{ event.x, event.y, event.data };
			for (const auto& [window, handler] : handlers)
			{
				if (window == "_GLOBAL_") { handler(ctx); continue; }
				if (hitTest && hitTest(window, event.x, event.y)) handler(ctx);
			}
		}

	private:
		WindowHitTest hitTest;
		HandlerMap dropHandlers;
		HandlerMap hoverHandlers;
	};
}