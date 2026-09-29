#pragma once

class IGameLoop
{
public:
	virtual void Init() = 0;
	virtual void Start() = 0;
	virtual void PreUpdate() = 0;
	virtual void Update() = 0;
	virtual void PostUpdate() = 0;
	virtual void Render() = 0;
	virtual void Enable() = 0;
	virtual void Disable() = 0;
	virtual void Destroy() = 0;
};