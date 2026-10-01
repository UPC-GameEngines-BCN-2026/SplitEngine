#include "Color.h"
#include <SDL3\SDL_timer.h>

Color::Color() : r(0), g(0), b(0), a(1) {}
Color::Color(float r, float g, float b, float a)
{
	this->r = r;
	this->g = g;
	this->b = b;
	this->a = a;
}

