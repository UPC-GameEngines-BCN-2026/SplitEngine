#include "Component.h"
#include "Component.h"

#include "Utility/ID.h"

Component::Component() { id = ID::GetID(); }

Component::~Component()
{
	parent = nullptr;
}

