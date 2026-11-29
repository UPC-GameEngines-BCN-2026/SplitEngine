#pragma once

class ResourceManager
{
public:
	virtual void Init() {};
	virtual void Update(float dt) {};
	virtual void Destroy() {};
};