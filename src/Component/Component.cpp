#include "Component.h"

#include "GameObject.h"

Component::Component(ComponentType type, std::shared_ptr<GameObject> parent) : type(type), parent(parent) {

}

Component::~Component() {

}

virtual void Component::Enable() {
	active = true;
}

virtual void Component::Disable() {
	active = false;
}

ComponentType Component::GetType() const {
	return type;
}

std::shared_ptr<GameObject> Component::GetParent() const {
	return parent;
}

bool Component::IsActive() const {
	return active;
}