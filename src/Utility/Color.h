#pragma once

class Color
{
public:
	Color();
	Color(float r, float g, float b, float a);


public:
	static const Color white;
	static const Color black;

private:
	float r;
	float g;
	float b;
	float a;
};