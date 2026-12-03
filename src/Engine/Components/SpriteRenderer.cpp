#include "SpriteRenderer.h"
#include <PrintLog/Log.h>
#include "Component/ComponentRegistry.h"
#include <Modules/RenderModule.h>
#include <imgui.h>
#include <Utility/Gizmos.h>
#include <Scene/SceneManager.h>

REGISTER_COMPONENT_WITH_NAME(SpriteRenderer, Sprite Renderer);

SpriteRenderer::SpriteRenderer() {}

void SpriteRenderer::DrawInspectorFields()
{
	AssetSelector::AssetAction onSelect = [this](fs::path p) {
		sprite.SetPath(p.string());
		CreateAABB();
		SceneManager::GetActiveScene()->RefreshOctreeAABB();
		};
	AssetSelector::AssetAction onDeselect = [](fs::path) {};

	fs::path current = sprite.texture ? sprite.texture->path : fs::path();
	textureSelector.Show("Sprite", { ".png", ".jpg", ".jpeg"}, onSelect, onDeselect, current, false);

	// Space field
	const char* spaces[] = { "World", "Screen" };
	int s = static_cast<int>(space);
	if (ImGui::Combo("Space", &s, spaces, IM_ARRAYSIZE(spaces)))
	{
		space = static_cast<Space>(s);
		CreateAABB();
		SceneManager::GetActiveScene()->RefreshOctreeAABB();
	}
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

	ImGui::Separator();
	ImGui::Checkbox("Draw AABB", &drawAABB);
}

bool SpriteRenderer::Init()
{
	r = int(255 * color.r);
	g = int(255 * color.g);
	b = int(255 * color.b);
	a = int(255 * color.a);

	CreateAABB();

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

void SpriteRenderer::OnDrawGizmos()
{
	if (!drawAABB || !hasAABB) return;
	const Vector3 mn = aabb.GetMin(), mx = aabb.GetMax();
	const float z = (mn.z + mx.z) * 0.5f;
	const Vector3 a(mn.x, mn.y, z), b(mx.x, mn.y, z), c(mx.x, mx.y, z), d(mn.x, mx.y, z);
	Gizmos::DrawLine(a, b); Gizmos::DrawLine(b, c);
	Gizmos::DrawLine(c, d); Gizmos::DrawLine(d, a);
}
Vector2 SpriteRenderer::GetHalfExtents() const
{
	return Vector2(sprite.GetWidth() * 0.5f / pixelsPerUnit, sprite.GetHeight() * 0.5f / pixelsPerUnit);
}

bool SpriteRenderer::IntersectsRay(const Vector3& origin, const Vector3& dir, float& t) const
{
	auto go = GetGameObject();
	if (!go || space == Space::Screen || !sprite.texture) return false;

	const Matrix4x4 inv = go->transform->GetWorldMatrix().Inverse();
	const Vector3 o = inv.MultiplyPoint(origin);
	const Vector3 d = inv.MultiplyPoint(origin + dir) - o;
	if (fabsf(d.z) < 1e-8f) return false;

	t = -o.z / d.z;

	if (t < 0) return false;
	const Vector3 p = o + d * t;
	const Vector2 h = GetHalfExtents();
	return fabsf(p.x) <= h.x && fabsf(p.y) <= h.y;
}

void SpriteRenderer::CreateAABB()
{
	hasAABB = false;
	if (space == Space::Screen || !sprite.texture) return;

	auto go = GetGameObject();
	if (!go) return;

	const auto transform = go->transform;
	const Vector2 h = GetHalfExtents();
	const float hx = h.x;
	const float hy = h.y;

	const Vector3 corners[4] = { {-hx,-hy,0}, {hx,-hy,0}, {hx,hy,0}, {-hx,hy,0} };
	const Matrix4x4 world = transform->GetWorldMatrix();
	Vector3 mn(FLT_MAX, FLT_MAX, FLT_MAX), mx(-FLT_MAX, -FLT_MAX, -FLT_MAX);

	for (const Vector3& c : corners)
	{
		Vector3 p = world.MultiplyPoint(c);
		mn.x = std::min(mn.x, p.x); mx.x = std::max(mx.x, p.x);
		mn.y = std::min(mn.y, p.y); mx.y = std::max(mx.y, p.y);
		mn.z = std::min(mn.z, p.z); mx.z = std::max(mx.z, p.z);
	}

	const float eps = 0.01f;
	mn.z -= eps; mx.z += eps;

	std::vector<Vector3> v(8);
	v[0] = { mn.x, mn.y, mn.z }; v[1] = { mx.x, mn.y, mn.z };
	v[2] = { mx.x, mx.y, mn.z }; v[3] = { mn.x, mx.y, mn.z };
	v[4] = { mn.x, mn.y, mx.z }; v[5] = { mx.x, mn.y, mx.z };
	v[6] = { mx.x, mx.y, mx.z }; v[7] = { mn.x, mx.y, mx.z };
	aabb.SetVertices(v);
	hasAABB = true;
}

std::vector<Vector3> SpriteRenderer::GetAABBsMinMax() const
{
	if (!hasAABB) return {};
	return { aabb.GetMin(), aabb.GetMax() };
}