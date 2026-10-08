#pragma once

#include "Component/Component.h"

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

	virtual void Init() override;
	virtual void Start() override;
	virtual void PreUpdate(float dt) override;
	virtual void Update(float dt) override;
	virtual void PostUpdate(float dt) override;
	virtual void Render(const Matrix4x4& view, const Matrix4x4& projection) override;
	virtual void Destroy() override;

public:
	LightningType lightningType = LightningType::PointLight;
};