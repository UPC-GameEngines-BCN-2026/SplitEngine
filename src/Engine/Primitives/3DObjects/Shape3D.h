#pragma once
#include <memory>
#include <string>
#include <vector>
#include "GameObject/GameObject.h"
#include "Components/MeshRenderer.h"

enum class ShapeType {
	Cube,
	Sphere,
	Capsule,
	Cilynder,
	Cone,
	Null
};

class Shape3D
{
public:
	static std::shared_ptr<GameObject> Create(ShapeType type, std::shared_ptr<GameObject> parent = nullptr);

private:
	struct MeshData
	{
		std::vector<GLfloat> vertices;
		std::vector<GLint> indices;
	};

	static MeshData Sphere(int stackCount = 16, int sectorCount = 32, float r = 0.5f, std::vector<float> c = { 1.0f,1.0f,1.0f });
	static MeshData Cube(float h = 1.0f, float w = 1.0f, float d = 1.0f, std::vector<float> c = { 1.0f,1.0f,1.0f });
	static MeshData Cone(int sectorCount = 16, float r = 0.5f, float h = 1.0f, std::vector<float> c = { 1.0f,1.0f,1.0f });
	static MeshData Cilynder(int sectorCount = 16, float rT = 0.5f, float rB = 0.5f, float h = 1.0f, std::vector<float> c = { 1.0f,1.0f,1.0f });
	static MeshData Capsule(float h = 1.0f, float r = 0.5f, std::vector<float> c = { 1.0f,1.0f,1.0f });
};