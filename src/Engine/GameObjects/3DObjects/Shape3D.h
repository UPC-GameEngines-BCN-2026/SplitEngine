#pragma once
#include "Engine/GameObject/GameObject.h"
#include "Engine/Components/MeshRenderer.h"
#include <string>

enum class ShapeType {
	Cube,
	Sphere,
	Capsule,
	Cilynder,
	Cone,
	Null
};

class Shape3D : public GameObject
{
public:
	void CreateShape3D(const ShapeType& _name = ShapeType::Cube);

private: 
	void CreateSphere(int _stackCount = 16, int _sectorCount = 32, float _r = 0.5f, std::vector<float> _c = { 1.0f,1.0f,1.0f });
	void CreateCube(float _h = 1.0f, float _w = 1.0f, float _d = 1.0f, std::vector<float> _c = { 1.0f,1.0f,1.0f });
	void CreateCone(int _sectorCount = 16, float _r = 0.5f, float _h = 1.0f, std::vector<float> _c = { 1.0f,1.0f,1.0f });
	void CreateCilynder(int _sectorCount = 16, float _rT = 0.5f, float _rB = 0.5f, float _h = 1.0f, std::vector<float> _c = { 1.0f,1.0f,1.0f });
	void CreateCapsule(float _h = 1.0f, float _r = 0.5f, std::vector<float> _c = { 1.0f,1.0f,1.0f });

	float h; //height
	float w; //width
	float d; //depth
	float r; //radius
	float rT; //radius top
	float rB; //radius base
	int sectorCount; //sectors
	int stackCount; //stacks

	std::vector<float> c; //color, default to white

	std::vector<GLfloat> verticesList;
	std::vector<GLint> indicesList;
	unsigned int NUM_INDICES = 0;
};