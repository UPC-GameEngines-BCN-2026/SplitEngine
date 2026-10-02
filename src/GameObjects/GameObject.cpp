//#include "GameObject.h"
//#include <Components/SpriteRenderer.h>
//
//GameObject::GameObject() {}
//
//bool GameObject::Awake()
//{
//	for (auto& c : components)
//		if (c->enabled)
//			c->Awake();
//	return true;
//}
//
//bool GameObject::Start()
//{
//	for (auto& c : components)
//		if (c->enabled)
//			c->Start();
//	return true;
//}
//
//bool GameObject::Update(float dt)
//{
//	for (auto& c : components)
//		if (c->enabled)
//			c->Update(dt);
//	return true;
//}
//
//bool GameObject::Draw(const glm::mat4& view, const glm::mat4& projection)
//{
//	bool hasRender = GetComponent<Render>() != nullptr;
//	bool hasSpriteRenderer = GetComponent<SpriteRenderer>() != nullptr;
//	if (!hasRender && !hasSpriteRenderer) return true;
//	hasRender ? GetComponent<Render>()->Draw(view, projection) : GetComponent<SpriteRenderer>()->Draw(view, projection);
//	return true;
//}
//
//bool GameObject::CleanUp()
//{
//	for (auto& c : components) c->OnDestroy();
//	components.clear();
//
//	return true;
//}
//
//bool GameObject::Destroy() { return true; }
