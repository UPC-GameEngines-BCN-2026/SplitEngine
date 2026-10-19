#include "Component.h"

#include "Utility/ID.h"

Component::Component() 
{
	id = ID::GetID();
	ID::Reserve(id);
}

Component::~Component() = default;