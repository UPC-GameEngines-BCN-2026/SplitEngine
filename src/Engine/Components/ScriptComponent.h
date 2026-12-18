#pragma once

#include <memory>
#include <string>

#include "Component/Component.h"
#include <Utility/Json.h>

namespace Engine
{
	class ScriptInstance;

	class ScriptComponent : public Component
	{
	public:
		ScriptComponent();
		~ScriptComponent();

		void DrawInspectorFields() override;

		virtual void Start() override;
		virtual void PreUpdate(float dt) override;
		virtual void Update(float dt) override;
		virtual void PostUpdate(float dt) override;
		virtual void Destroy() override;

		virtual void OnEnable() override;
		virtual void OnDisable() override;

		static void ReleaseAllInstances();

	private:
		bool CreateInstance();
		void ReleaseInstance();

	public:
		std::string className;

	private:
		std::unique_ptr<ScriptInstance> instance;
		bool started = false;
		bool failed = false;
	};

	inline void to_json(json& j, const ScriptComponent& script)
	{
		j = json{ {"className", script.className} };
	}

	inline void from_json(const json& j, ScriptComponent& script)
	{
		script.className = j["className"];
	}
}