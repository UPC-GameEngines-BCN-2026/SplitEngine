#include "MeshRenderer.h"
#include "GameObject/GameObject.h"
#include <glm/gtc/type_ptr.hpp>
#include "Component/ComponentRegistry.h"
#include "Windows/Config.h"
#include <PrintLog/Log.h>

REGISTER_COMPONENT(MeshRenderer);

MeshRenderer::MeshRenderer() 
{
	shaderProgram = Config::shaderProgram;
	meshProgram = Config::meshShaderProgram;
}

void MeshRenderer::Init()
{

}

void MeshRenderer::Start()
{
	CacheUniforms();
	BindVAO();
}

void MeshRenderer::PreUpdate(float dt)
{

}

void MeshRenderer::Update(float dt)
{
	

}

void MeshRenderer::PostUpdate(float dt)
{

}

void MeshRenderer::Render(const Matrix4x4& view, const Matrix4x4& projection)
{
	if (VAO == 0 || (shaderProgram == 0 && meshProgram)) return;

	CacheUniforms();

	// Transforms local space to world
	modelViewProj = projection * view * GetGameObject()->transform->GetWorldMatrix();

	glUseProgram(shaderProgram);
	glUniformMatrix4fv(modelViewProjLocation, 1, GL_FALSE, modelViewProj.data());
	glUniform1f(isOutlineLocation, 0.0f);
	glUniform1f(brightnessLocation, 1.0f);

	if (!meshes.empty())
		for (int i = 0; i < meshes.size(); ++i)
			meshes[i]->Draw();

	else
	{
		glBindVertexArray(VAO);
		glDrawElements(GL_TRIANGLES, NUM_INDICES, GL_UNSIGNED_INT, 0);
	}

	if (materials.empty())
	{
		for (int i = 0; i < materials.size(); ++i)
			for (int j = 0; j < 6; ++j)
				materials[i]->textures[j].texture->Bind(0);

		glUniform1i(textureLocation, 0);
		glUniform1i(hasTextureLocation, 1);
	}
	else glUniform1i(textureLocation, 0);
}

void MeshRenderer::BindVAO()
{
	glGenVertexArrays(1, &VAO);
	glGenBuffers(1, &VBO);
	glGenBuffers(1, &EBO);
	
	// Bind VAO and VBO
	glBindVertexArray(VAO);

	// Link GL_ARRAY_BUFFER to vertices data
	glBindBuffer(GL_ARRAY_BUFFER, VBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(GLfloat) * verticesList.size(), verticesList.data(), GL_STATIC_DRAW);

	// Link GL_ELEMENT_ARRAY_BUFFER to indices data
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(GLint) * indicesList.size(), indicesList.data(), GL_STATIC_DRAW);

	// Define Vertex layout and set attribute index
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);

	// Unlink VAO
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));

	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

	// Enable depth test
	glEnable(GL_DEPTH_TEST);
	NUM_INDICES = (unsigned int)indicesList.size();
}

// Gets the ubication of the uniforms only the first time as it is slow
void MeshRenderer::CacheUniforms()
{
	if (modelViewProjLocation >= 0) return;

	modelViewProjLocation = glGetUniformLocation(shaderProgram, "modelViewProj");
	isOutlineLocation = glGetUniformLocation(shaderProgram, "isOutline");
	brightnessLocation = glGetUniformLocation(shaderProgram, "brightness");
	textureLocation = glGetUniformLocation(shaderProgram, "diffuseTexture");
	hasTextureLocation = glGetUniformLocation(shaderProgram, "hasTexture");
}

void MeshRenderer::Destroy()
{
	// Shaderprogram is shared so is not destroyed here
	if (VAO) { glDeleteVertexArrays(1, &VAO); VAO = 0; }
	if (VBO) { glDeleteBuffers(1, &VBO); VBO = 0; }
	if (EBO) { glDeleteBuffers(1, &EBO); EBO = 0; }
}