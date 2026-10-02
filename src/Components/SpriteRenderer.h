#pragma once

#include "Component/Component.h"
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

	virtual void Init() override;
	virtual void Start() override;
	virtual void PreUpdate(float dt) override;
	virtual void Update(float dt) override;
	virtual void PostUpdate(float dt) override;
	virtual void Render(const glm::mat4& view, const glm::mat4& projection) override;
	virtual void Enable() override { active = true; }
	virtual void Disable() override { active = false; }
	virtual void Destroy() override;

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