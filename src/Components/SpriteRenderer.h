#pragma once

#include "Component.h"
#include "Utility/Color.h"
#include "SubComponents/Sprite.h"
#include "Vectors/Vector2.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/fwd.hpp>

class SpriteRenderer : public Component
{
public:
	SpriteRenderer();

	void Draw(const glm::mat4& view, const glm::mat4& projection);

private:
	void Awake() override;
	void Start() override;
	void Update(float dt) override;
	void OnDestroy() override;

public:
	enum class Space { World, Screen };
	Space space = Space::Screen;

	Sprite sprite;
	glm::vec4 uvRect{ 0,0,1,1 }; // For an Sprite Sheet

	Color color = Color::white;
	int sortingOrder = 0;


	bool flipH = false;
	bool flipV = false;

private:

};