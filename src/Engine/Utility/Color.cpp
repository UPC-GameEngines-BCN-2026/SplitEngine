#include "Color.h"

namespace Engine
{
	Color::Color() : r(0), g(0), b(0), a(1) {}
	Color::Color(float r, float g, float b, float a)
	{
		this->r = r;
		this->g = g;
		this->b = b;
		this->a = a;
	}

	const Color Color::white(1.0f, 1.0f, 1.0f, 1.0f);
	const Color Color::black(0.0f, 0.0f, 0.0f, 1.0f);
	const Color Color::red(1.0f, 0.0f, 0.0f, 1.0f);
	const Color Color::green(0.0f, 1.0f, 0.0f, 1.0f);
	const Color Color::blue(0.0f, 0.0f, 1.0f, 1.0f);
	const Color Color::yellow(1.0f, 0.92f, 0.016f, 1.0f);
	const Color Color::cyan(0.0f, 1.0f, 1.0f, 1.0f);
	const Color Color::magenta(1.0f, 0.0f, 1.0f, 1.0f);
	const Color Color::gray(0.5f, 0.5f, 0.5f, 1.0f);
	const Color Color::orange(1.0f, 0.6470588f, 0.0f, 1.0f);
	const Color Color::purple(0.627451f, 0.1254902f, 0.9411765f, 1.0f);
	const Color Color::pink(1.0f, 0.7529413f, 0.7960785f, 1.0f);
	const Color Color::brown(0.6470588f, 0.1647059f, 0.1647059f, 1.0f);
	const Color Color::limeGreen(0.1960784f, 0.8039216f, 0.1960784f, 1.0f);
	const Color Color::navyBlue(0.0f, 0.0f, 0.5019608f, 1.0f);
	const Color Color::skyBlue(0.5294118f, 0.8078432f, 0.9215687f, 1.0f);
	const Color Color::gold(1.0f, 0.8431373f, 0.0f, 1.0f);
	const Color Color::silver(0.7529413f, 0.7529413f, 0.7529413f, 1.0f);
	const Color Color::darkGreen(0.0f, 0.3921569f, 0.0f, 1.0f);
	const Color Color::darkRed(0.545098f, 0.0f, 0.0f, 1.0f);
	const Color Color::lightGray(0.8274511f, 0.8274511f, 0.8274511f, 1.0f);
	const Color Color::darkGray(0.6627451f, 0.6627451f, 0.6627451f, 1.0f);
	const Color Color::lightBlue(0.6784314f, 0.8470589f, 0.9019608f, 1.0f);
	const Color Color::darkBlue(0.0f, 0.0f, 0.5450981f, 1.0f);
	const Color Color::lightGreen(0.5647059f, 0.9333334f, 0.5647059f, 1.0f);
	const Color Color::lightRed(0.9411765f, 0.5019608f, 0.5019608f, 1.0f);
	const Color Color::darkOrange(1.0f, 0.5490196f, 0.0f, 1.0f);
	const Color Color::teal(0.0f, 0.5019608f, 0.5019608f, 1.0f);
	const Color Color::violet(0.9333333f, 0.5098039f, 0.9333333f, 1.0f);
	const Color Color::clear(0.0f, 0.0f, 0.0f, 0.0f);
}