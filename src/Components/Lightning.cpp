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

	ImGui::DragFloat("Intensity", &intensity, 0.1f, 0.0f, 8.0f);

	if (lightningType != LightningType::DirectionalLight)
		ImGui::DragFloat("Range", &range, 0.1f);

	ImGui::Text("Color");
	ImGui::Separator();
	if (ImGui::DragInt("R", &r, 1, 0.0f, 255)) color.r = r / static_cast<float>(255);
	if (ImGui::DragInt("G", &g, 1, 0.0f, 255)) color.g = g / static_cast<float>(255);
	if (ImGui::DragInt("B", &b, 1, 0.0f, 255)) color.b = b / static_cast<float>(255);
	if (ImGui::DragInt("A", &a, 1, 0.0f, 255)) color.a = a / static_cast<float>(255);
}

void Lightning::Init()
{
}

void Lightning::Start()
{
	r = 255 * color.r;
	g = 255 * color.g;
	b = 255 * color.b;
	a = 255 * color.a;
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
