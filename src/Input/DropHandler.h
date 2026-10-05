#pragma once

#include <SDL3/SDL.h>
#include <functional>
#include <unordered_map>
#include "Windows/WindowsManagerSystem.h"

class DropHandler {
public:
	struct DropContext {
		float x, y;
		const char* path;
	};

	static void AddGlobalHandler(std::function<void(DropContext)> handler) {
		handlers["_GLOBAL_"] = handler;
	}

	static void AddHandler(std::string windowName, std::function<void(DropContext)> handler) {
		handlers[windowName] = handler;
	}

	static void AddHandler(std::string windowName) {
		handlers.erase(windowName);
	}

	static bool Handle(SDL_DropEvent event) 
	{
		if (event.type != SDL_EVENT_DROP_FILE) return false;
		auto& ctx = DropContext{ event.x, event.x, event.data };
		for (const auto& [window, handler] : handlers) {
			if (window == "_GLOBAL_")
			{
				handler(ctx);
				continue;
			}
			if ((x, y) inside WindowsManagerSystem::Get()->GetWindowByName())
				handler(ctx);
		}
		return true;
	}

private:
	static std::unordered_map<std::string, std::function<void(DropContext)>> handlers;
};