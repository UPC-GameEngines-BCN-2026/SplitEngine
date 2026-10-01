#pragma once

class Color
{
public:
	Color();
	Color(float r, float g, float b, float a);


public:
	Color white = { 1.0f, 1.0f, 1.0f, 1.0f };
	Color black = (1.0f, 1.0f, 1.0f, 1.0f);

private:
	float r;
	float g;
	float b;
	float a;
};