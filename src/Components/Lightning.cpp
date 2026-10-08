#include "Lightning.h"
#include <imgui.h>
#include "Component/ComponentRegistry.h"

REGISTER_COMPONENT(Lightning);

Lightning::Lightning() {}

void Lightning::DrawInspectorFields()
{
	const char* type[] = { "Point Light", "Directional Light", "Spot Light", "Area Light" };
	int l = static_cast<int>(lightningType);
	if (ImGui::Combo("Light Type", &l, type, IM_ARRAYSIZE(type)))
		lightningType = static_cast<LightningType>(l);
	ImGui::Separator();
}

void Lightning::Init()
{
}

void Lightning::Start()
{
}

void Lightning::PreUpdate(float dt)
{
}

void Lightning::Update(float dt)
{
}

void Lightning::PostUpdate(float dt)
{
}

void Lightning::Render(const Matrix4x4& view, const Matrix4x4& projection)
{
}

void Lightning::Destroy()
{
}
