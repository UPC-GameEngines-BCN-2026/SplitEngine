#pragma once

#include "Component/Component.h"
#include <Utility/Color.h>
#include <Utility/Json.h>

enum class LightningType
{
	PointLight,
	DirectionalLight,
	SpotLight,
	AreaLight
};

class Lightning : public Component
{
public:
	Lightning();

	virtual void DrawInspectorFields() override;

	virtual void Start() override;

public:
	LightningType lightningType = LightningType::PointLight;
	Color color = Color::white;
	float intensity = 1.0f;
	float range = 1.0f;

private:
	int r = 0;
	int g = 0;
	int b = 0;
	int a = 0;
};

inline void from_json(json& j, const Lightning& lightning)
{
	j = json{ {"color", lightning.color} };
}

inline void to_json(const json& j, Lightning& lightning)
{
	lightning.color = j["color"];
}