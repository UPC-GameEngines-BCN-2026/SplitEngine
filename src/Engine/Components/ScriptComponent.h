#pragma once

#include "Component/Component.h"
#include <Utility/Json.h>

class ScriptInstance;

class ScriptComponent : Component
{
public:
	ScriptComponent();
	~ScriptComponent() override;

	void DrawInspectorFields() override;

	bool Init() override;
	void Start() override;
	void Update(float dt) override;
	void PostUpdate(float dt) override;
	void Destroy() override;

public:
	std::string className;

private:
	std::unique_ptr<ScriptInstance> instance;
};

inline void to_json(json& j, const ScriptComponent& script)
{
	j = json { {"name", script.className} };
}

inline void from_json(const json& j, ScriptComponent& script)
{
	script.className = j["name"];
}