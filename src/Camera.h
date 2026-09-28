#pragma once

class Camera
{
public:
	Camera();

	void GatherCameraInput();

private:
	bool leftCLick = false;
	bool rightClick = false;
	bool middleClick = false;
	bool middleScroll = false;
	bool leftAlt = false;
};