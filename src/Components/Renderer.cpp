#include "Renderer.h"
#include "GameObject/GameObject.h"
#include <glm/gtc/type_ptr.hpp>
#include "Component/ComponentRegistry.h"

REGISTER_COMPONENT(Renderer);

Renderer::Renderer() {

}

void Renderer::Init()
{

}

void Renderer::Start()
{
	CacheUniforms();
	BindVAO();
}

void Renderer::PreUpdate(float dt)
{

}

void Renderer::Update(float dt)
{
	

}

void Renderer::PostUpdate(float dt)
{

}

void Renderer::Render(const glm::mat4& view, const glm::mat4& projection) 
{
	if (VAO == 0 || shaderProgram == 0) return;

	CacheUniforms();

	// Transforms local space to world
	modelViewProj = projection * view * GetGameObject()->transform->GetWorldMatrix();

	glUseProgram(shaderProgram);
	glUniformMatrix4fv(modelViewProjLocation, 1, GL_FALSE, glm::value_ptr(modelViewProj));
	glUniform1f(isOutlineLocation, 0.0f);
	glUniform1f(brightnessLocation, 1.0f);

	glBindVertexArray(VAO);
	glDrawElements(GL_TRIANGLES, NUM_INDICES, GL_UNSIGNED_INT, 0);
}

void Renderer::BindVAO()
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
void Renderer::CacheUniforms()
{
	if (modelViewProjLocation >= 0) return;

	modelViewProjLocation = glGetUniformLocation(shaderProgram, "modelViewProj");
	isOutlineLocation = glGetUniformLocation(shaderProgram, "isOutline");
	brightnessLocation = glGetUniformLocation(shaderProgram, "brightness");
}

void Renderer::Destroy()
{
	// Shaderprogram is shared so is not destroyed here
	if (VAO) { glDeleteVertexArrays(1, &VAO); VAO = 0; }
	if (VBO) { glDeleteBuffers(1, &VBO); VBO = 0; }
	if (EBO) { glDeleteBuffers(1, &EBO); EBO = 0; }
}

