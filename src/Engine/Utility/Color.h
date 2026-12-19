#pragma once

namespace Engine
{
	class Color
	{
	public:
		Color();
		Color(float r, float g, float b, float a);

	public:
		static const Color white;
		static const Color black;
		static const Color red;
		static const Color green;
		static const Color blue;
		static const Color yellow;
		static const Color cyan;
		static const Color magenta;
		static const Color gray;
		static const Color orange;
		static const Color purple;
		static const Color pink;
		static const Color brown;
		static const Color limeGreen;
		static const Color navyBlue;
		static const Color skyBlue;
		static const Color gold;
		static const Color silver;
		static const Color darkGreen;
		static const Color darkRed;
		static const Color lightGray;
		static const Color darkGray;
		static const Color lightBlue;
		static const Color darkBlue;
		static const Color lightGreen;
		static const Color lightRed;
		static const Color darkOrange;
		static const Color teal;
		static const Color violet;
		static const Color clear;

		float r;
		float g;
		float b;
		float a;
	};
}