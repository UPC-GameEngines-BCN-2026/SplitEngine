#include "ScriptComponent.h"

#include <PrintLog/Log.h>
#include <imgui.h>
#include <cstring>

#include "Component/ComponentRegistry.h"
#include <GameObject/GameObject.h>
#include <Modules/ScriptModule.h> 
#include <Scene/SceneManager.h>

namespace Engine
{
	REGISTER_COMPONENT_WITH_NAME(ScriptComponent, Script);

	namespace
	{
		std::unordered_set<ScriptComponent*>& LiveScripts()
		{
			static std::unordered_set<ScriptComponent*> scripts;
			return scripts;
		}
	}

	ScriptComponent::ScriptComponent() {}
	ScriptComponent::~ScriptComponent() {}

	void ScriptComponent::DrawInspectorFields()
	{
		return; // Remove after 2nd assignment
		ImGui::Text("Class: %s", className.c_str());

		if (failed) ImGui::TextColored(ImVec4(1, 0.3f, 0.3f, 1), "Class not found: compile the scripts and restart the editor");
		else if (instance) ImGui::TextDisabled("Running");
	}

	bool ScriptComponent::CreateInstance()
	{
		return false; // Remove after 2nd assignment
		if (instance) return true;
		if (failed || className.empty()) return false;

		auto go = GetGameObject();
		if (!go) return false;

		std::string nameSpace;
		std::string name = className;
		size_t dot = className.find_last_of('.');
		if (dot != std::string::npos)
		{
			nameSpace = className.substr(0, dot);
			name = className.substr(dot + 1);
		}

		instance = ScriptModule::Get().CreateInstance(nameSpace, name, go->GetId());
		if (!instance)
		{
			failed = true;
			return false;
		}

		started = false;
		instance->Awake();
		if (active) instance->OnEnable();
		return true;
	}

	void ScriptComponent::ReleaseInstance()
	{
		if (instance)
		{
			if (active) instance->OnDisable();
			instance->OnDestroy();
			instance.reset();
		}

		started = false;
		failed = false;
	}

	void ScriptComponent::ReleaseAllInstances()
	{
		std::vector<ScriptComponent*> scripts(LiveScripts().begin(), LiveScripts().end());
		for (ScriptComponent* script : scripts)
			if (LiveScripts().count(script)) script->ReleaseInstance();
	}

	void ScriptComponent::Start()
	{
		if (SceneManager::GetState() == GameState::Play) CreateInstance();
	}

	void ScriptComponent::PreUpdate(float dt)
	{
		if (active) CreateInstance();
	}

	void ScriptComponent::Update(float dt)
	{
		if (!instance || !active) return;
		if (!started)
		{
			instance->Start();
			started = true;
		}
		instance->Update();
	}

	void ScriptComponent::PostUpdate(float dt)
	{
		if (instance && active && started) instance->LateUpdate();
	}

	void ScriptComponent::Destroy()
	{
		ReleaseInstance();
	}

	void ScriptComponent::OnEnable()
	{
		if (instance) instance->OnEnable();
	}

	void ScriptComponent::OnDisable()
	{
		if (instance) instance->OnDisable();
	}
}