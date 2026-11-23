#include "SpriteRenderer.h"
#include <PrintLog/Log.h>
/*Engine should not include Editor classes*/ #include <../Editor/Windows/Config.h>

#include <glad/glad.h>

#include "Component/ComponentRegistry.h"
#include <imgui.h>

REGISTER_COMPONENT_WITH_NAME(SpriteRenderer, Sprite Renderer);

void SpriteRenderer::DrawInspectorFields()
{
	// Space field
	const char* spaces[] = { "World", "Screen" };
	int s = static_cast<int>(space);
	if (ImGui::Combo("Space", &s, spaces, IM_ARRAYSIZE(spaces)))
		space = static_cast<Space>(s);
	ImGui::Separator();

	// I will have to reload the texture when at least one of this settings is changed
	// Sprite field
	// Add change sprite (when file manager is finished)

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
	ImGui::Text("Color");
	ImGui::Separator();
	if (ImGui::DragInt("R", &r, 1, 0.0f, 255)) color.r = r / static_cast<float>(255);
	if (ImGui::DragInt("G", &g, 1, 0.0f, 255)) color.g = g / static_cast<float>(255);
	if (ImGui::DragInt("B", &b, 1, 0.0f, 255)) color.b = b / static_cast<float>(255);
	if (ImGui::DragInt("A", &a, 1, 0.0f, 255)) color.a = a / static_cast<float>(255);

	ImGui::DragInt("Sorting Order", &sortingOrder);
}

SpriteRenderer::SpriteRenderer() {}

bool SpriteRenderer::Init()
{
	if (shaderProgram == 0) shaderProgram = Config::spriteShaderProgram;

	CacheUniforms();
	BindVAO();

	r = 255 * color.r;
	g = 255 * color.g;
	b = 255 * color.b;
	a = 255 * color.a;

	return true;
}

void SpriteRenderer::Render(const Matrix4x4& view, const Matrix4x4& projection, const std::shared_ptr <Frustum> frustum)
{
	if (VAO == 0 || shaderProgram == 0 || sprite.texture == 0) return;

	CacheUniforms();

	std::shared_ptr<Transform> transform = GetGameObject()->transform;

	glUseProgram(shaderProgram);

	if (space == Space::World)
	{
		modelViewProj = projection * view * transform->GetWorldMatrix();
		glUniformMatrix4fv(modelViewProjLocation, 1, GL_FALSE, modelViewProj.data());
		glUniform1i(screenModeLocation, 0);
	}
	else
	{
		GLint vp[4];
		glGetIntegerv(GL_VIEWPORT, vp);

		glUniform1i(screenModeLocation, 1);
		glUniform2f(screenPosLocation, transform->localPosition.x, transform->localPosition.y);
		glUniform2f(screenSizeLocation, sprite.GetWidth() * transform->localScale.x, sprite.GetHeight() * transform->localScale.y);
		glUniform2f(viewportSizeLocation, (float)vp[2], (float)vp[3]);
	}

	glUniform4f(colorLocation, color.r, color.g, color.b, color.a);
	glUniform4f(uvRectLocation, uvRect.x, uvRect.y, uvRect.z, uvRect.w);
	glUniform2f(screenSizeLocation, sprite.GetWidth() * transform->localScale.x, sprite.GetHeight() * transform->localScale.y);

	sprite.texture->Bind(0);
	glUniform1i(textureLocation, 0);

	// To avoid changing the state of the OpenGL context, the current state is saved and is restored after rendering the sprite
	const GLboolean wasBlend = glIsEnabled(GL_BLEND);
	const GLboolean wasCull = glIsEnabled(GL_CULL_FACE);
	const GLboolean wasDepth = glIsEnabled(GL_DEPTH_TEST);

	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glDisable(GL_CULL_FACE);

	if (space == Space::Screen) glDisable(GL_DEPTH_TEST);

	glBindVertexArray(VAO);
	glDrawElements(GL_TRIANGLES, NUM_INDICES, GL_UNSIGNED_INT, 0);

	if (!wasBlend) glDisable(GL_BLEND);
	if (wasCull)   glEnable(GL_CULL_FACE);
	if (wasDepth)  glEnable(GL_DEPTH_TEST);
	else           glDisable(GL_DEPTH_TEST);
}

void SpriteRenderer::Destroy()
{
	sprite.Destroy();

	if (VAO) { glDeleteVertexArrays(1, &VAO); VAO = 0; }
	if (VBO) { glDeleteBuffers(1, &VBO); VBO = 0; }
	if (EBO) { glDeleteBuffers(1, &EBO); EBO = 0; }
}

void SpriteRenderer::BindVAO()
{
	if (VAO != 0) return;

	glGenVertexArrays(1, &VAO);
	glGenBuffers(1, &VBO);
	glGenBuffers(1, &EBO);

	glBindVertexArray(VAO);

	glBindBuffer(GL_ARRAY_BUFFER, VBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(quadVertices), quadVertices, GL_STATIC_DRAW);

	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(quadIndices), quadIndices, GL_STATIC_DRAW);

	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);

	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));

	glBindVertexArray(0);
	glBindBuffer(GL_ARRAY_BUFFER, 0);

	NUM_INDICES = 6;
}

// Gets the location of the uniforms only the first time as it is slow
void SpriteRenderer::CacheUniforms()
{
	if (modelViewProjLocation >= 0) return;

	modelViewProjLocation = glGetUniformLocation(shaderProgram, "modelViewProj");
	colorLocation = glGetUniformLocation(shaderProgram, "color");
	textureLocation = glGetUniformLocation(shaderProgram, "spriteTexture");
	uvRectLocation = glGetUniformLocation(shaderProgram, "uvRect");
	flipLocation = glGetUniformLocation(shaderProgram, "flip");

	screenModeLocation = glGetUniformLocation(shaderProgram, "screenMode");
	screenPosLocation = glGetUniformLocation(shaderProgram, "screenPos");
	screenSizeLocation = glGetUniformLocation(shaderProgram, "screenSize");
	viewportSizeLocation = glGetUniformLocation(shaderProgram, "viewportSize");
}