#pragma once
#include "Component/Component.h"
#include "Math/Matrix4x4.h"
#include "Geometry/Mesh.h"
#include "SubComponents/Texture.h"
#include <glad/glad.h>
#include <SDL3/SDL.h>
#include <vector>
#include <Geometry/Material.h>

class MeshRenderer : public Component
{
public:
	MeshRenderer();
	virtual void Init() override;
	virtual void Start() override;
	virtual void PreUpdate(float dt) override;
	virtual void Update(float dt) override;
	virtual void PostUpdate(float dt) override;
	virtual void Render(const Matrix4x4& view, const Matrix4x4& projection) override;
	virtual void Destroy() override;
	void BindVAO();
	void CacheUniforms();

public:
	std::vector<std::shared_ptr<Mesh>> meshes;
	std::vector<std::shared_ptr<Material>> materials;
	GLint textureLocation = -1;
	GLint hasTextureLocation = -1;
	std::vector<float> c; //color
	int materialIndex = -1;

	GLuint VAO = 0;
	GLuint VBO = 0;
	GLuint EBO = 0;

	GLint modelViewProjLocation = -1;
	GLint isOutlineLocation = -1;
	GLint brightnessLocation = -1;

	Matrix4x4 modelViewProj = Matrix4x4::identity;
	GLuint shaderProgram = 0;
	GLuint meshProgram = 0;

	std::vector<GLfloat> verticesList;
	std::vector<GLint> indicesList;
	unsigned int NUM_INDICES = 0;

	Matrix4x4 modelMatrix;
};