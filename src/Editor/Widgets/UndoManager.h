#pragma once
#include <Scene/SceneManager.h>

using SceneManager = Engine::SceneManager;
using GameState = Engine::GameState;

namespace Editor
{
	class Command
	{
	public:
		virtual ~Command() = default;
		virtual void Undo() = 0;
		virtual void Redo() = 0;
	};

	class UndoManager
	{
	public:
		static UndoManager& Get() { static UndoManager instance; return instance; }

		void Push(std::unique_ptr<Command> command)
		{
			if (SceneManager::GetState() != GameState::Edit) return;
			undoStack.push_back(std::move(command));
			redoStack.clear();
		}

		void Undo()
		{
			if (SceneManager::GetState() != GameState::Edit || undoStack.empty()) return;
			auto command = std::move(undoStack.back());
			undoStack.pop_back();
			command->Undo();
			redoStack.push_back(std::move(command));
		}

		void Redo()
		{
			if (SceneManager::GetState() != GameState::Edit || redoStack.empty()) return;
			auto command = std::move(redoStack.back());
			redoStack.pop_back();
			command->Redo();
			undoStack.push_back(std::move(command));
		}

		void Clear() { undoStack.clear(); redoStack.clear(); }

	private:
		std::vector<std::unique_ptr<Command>> undoStack;
		std::vector<std::unique_ptr<Command>> redoStack;
	};
}