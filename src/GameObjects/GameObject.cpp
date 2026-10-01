#include "GameObject.h"

GameObject::GameObject() {}

bool GameObject::Awake()
{
	for (auto& c : components)
		if (c->enabled)
			c->Awake();
	return true;
}

bool GameObject::Start()
{
	for (auto& c : components)
		if (c->enabled)
			c->Start();
	return true;
}

bool GameObject::Update(float dt)
{
	for (auto& c : components)
		if (c->enabled)
			c->Update(dt);
	return true;
}

bool GameObject::Draw(const glm::mat4& view, const glm::mat4& projection)
{
	if (VAO == 0 || shaderProgram == 0) return true;

	CacheUniforms();

	// Transforms local space to world
	modelViewProj = projection * view * transform.GetWorldMatrix();

	glUseProgram(shaderProgram);
	glUniformMatrix4fv(modelViewProjLocation, 1, GL_FALSE, glm::value_ptr(modelViewProj));
	glUniform1f(isOutlineLocation, 0.0f);
	glUniform1f(brightnessLocation, 1.0f);

	glBindVertexArray(VAO);
	glDrawElements(GL_TRIANGLES, NUM_INDICES, GL_UNSIGNED_INT, 0);
	return true;
}

bool GameObject::CleanUp()
{
	for (auto& c : components) c->OnDestroy();
	components.clear();

	// Shaderprogram is shared so is not destroyed here
	if (VAO) { glDeleteVertexArrays(1, &VAO); VAO = 0; }
	if (VBO) { glDeleteBuffers(1, &VBO); VBO = 0; }
	if (EBO) { glDeleteBuffers(1, &EBO); EBO = 0; }
	return true;
}

bool GameObject::Destroy() { return true; }

void GameObject::BindVAO()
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

void GameObject::CacheUniforms()
{
	if (modelViewProjLocation >= 0) return;

	modelViewProjLocation = glGetUniformLocation(shaderProgram, "modelViewProj");
	isOutlineLocation = glGetUniformLocation(shaderProgram, "isOutline");
	brightnessLocation = glGetUniformLocation(shaderProgram, "brightness");
}