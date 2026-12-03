#include "SpriteRenderer.h"
#include <PrintLog/Log.h>
#include "Component/ComponentRegistry.h"
#include <Modules/RenderModule.h>
#include <imgui.h>

REGISTER_COMPONENT_WITH_NAME(SpriteRenderer, Sprite Renderer);

SpriteRenderer::SpriteRenderer() {}

void SpriteRenderer::DrawInspectorFields()
{
	AssetSelector::AssetAction onSelect = [this](fs::path p) {
		sprite.SetPath(p.string());
		};
	AssetSelector::AssetAction onDeselect = [](fs::path) {};

	fs::path current = sprite.texture ? sprite.texture->path : fs::path();
	textureSelector.Show("Sprite", { ".png", ".jpg", ".jpeg"}, onSelect, onDeselect, current, false);

	// Space field
	const char* spaces[] = { "World", "Screen" };
	int s = static_cast<int>(space);
	if (ImGui::Combo("Space", &s, spaces, IM_ARRAYSIZE(spaces)))
		space = static_cast<Space>(s);
	ImGui::Separator();

	ImGui::Text("Texture Settings");
	const char* Filter[] = { "Linear", "Nearest" };
	int F = static_cast<int>(sprite.settings.Filter);
	if (ImGui::Combo("Filter", &F, Filter, IM_ARRAYSIZE(Filter)))
		sprite.settings.Filter = static_cast<TextureFilter>(F);

	const char* Wrap[] = { "Clamp", "Repeat" };
	int W = static_cast<int>(sprite.settings.Wrap);
	if (ImGui::Combo("Wrap", &W, Wrap, IM_ARRAYSIZE(Wrap)))
		sprite.settings.Wrap = static_cast<TextureWrap>(W);

	ImGui::Checkbox("Generate MipMaps", &sprite.settings.generateMipmaps);
	ImGui::Checkbox("Flip Horizontal", &sprite.settings.flipHorizontal);
	ImGui::Checkbox("Flip Vertical", &sprite.settings.flipVertical);

	ImGui::Separator();

	// Color field
	ImGui::Separator();
	if (ImGui::BeginMenu("Color"))
	{
		float color[4] = { r / 255.0f, g / 255.0f, b / 255.0f, a / 255.0f };
		ImGuiColorEditFlags flags = ImGuiColorEditFlags_NoSidePreview | ImGuiColorEditFlags_AlphaBar;
		if (ImGui::ColorPicker4("", color, flags))
		{
			r = static_cast<int>(color[0] * 255.0f);
			g = static_cast<int>(color[1] * 255.0f);
			b = static_cast<int>(color[2] * 255.0f);
			a = static_cast<int>(color[3] * 255.0f);

			this->color.r = r / 255.0f;
			this->color.g = g / 255.0f;
			this->color.b = b / 255.0f;
			this->color.a = a / 255.0f;
		}

		ImGui::EndMenu();
	}

	ImGui::DragInt("Sorting Order", &sortingOrder);
}

bool SpriteRenderer::Init()
{
	r = int(255 * color.r);
	g = int(255 * color.g);
	b = int(255 * color.b);
	a = int(255 * color.a);
	return true;
}

void SpriteRenderer::Render(const Matrix4x4& view, const Matrix4x4& projection, const std::shared_ptr<Frustum> frustum)
{
	RenderModule::Get().DrawSprite(*this, view, projection);
}

void SpriteRenderer::Destroy()
{
	sprite.Destroy();
}

void SpriteRenderer::CreateAABB()
{
	/*Matrix4x4 worldMatrix = GetGameObject()->transform->GetWorldMatrix();
	Vector3 v = worldMatrix.MultiplyPoint(vertices[0].position);
	float bbMinX = v.x, bbMinY = v.y, bbMinZ = v.z, bbMaxX = v.x, bbMaxY = v.y, bbMaxZ = v.z;

	for (size_t i = 1; i < vertices.size(); ++i)
	{
		v = worldMatrix.MultiplyPoint(vertices[i].position);

		if (v.x < bbMinX) bbMinX = v.x;
		if (v.x > bbMaxX) bbMaxX = v.x;

		if (v.y < bbMinY) bbMinY = v.y;
		if (v.y > bbMaxY) bbMaxY = v.y;

		if (v.z < bbMinZ) bbMinZ = v.z;
		if (v.z > bbMaxZ) bbMaxZ = v.z;
	}

	std::vector<Vector3> bVertices(8);
	bVertices[0] = Vector3(bbMinX, bbMinY, bbMinZ);
	bVertices[1] = Vector3(bbMaxX, bbMinY, bbMinZ);
	bVertices[2] = Vector3(bbMaxX, bbMaxY, bbMinZ);
	bVertices[3] = Vector3(bbMinX, bbMaxY, bbMinZ);
	bVertices[4] = Vector3(bbMinX, bbMinY, bbMaxZ);
	bVertices[5] = Vector3(bbMaxX, bbMinY, bbMaxZ);
	bVertices[6] = Vector3(bbMaxX, bbMaxY, bbMaxZ);
	bVertices[7] = Vector3(bbMinX, bbMaxY, bbMaxZ);

	aabb.SetVertices(bVertices);*/
}

std::vector<Vector3> SpriteRenderer::GetAABBsMinMax() const
{
	std::vector<Vector3> AABBsVec;

	AABBsVec.push_back(aabb.GetMin());
	AABBsVec.push_back(aabb.GetMax());
	return AABBsVec;
}