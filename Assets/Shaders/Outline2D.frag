#version 460 core

const float PI = 3.141592653;
const int DIR = 16;

in vec2 vUv;
out vec4 fragColor;

uniform sampler2D spriteTexture;
uniform vec4 uvRect;
uniform vec2 flip;
uniform vec2 screenSize;
uniform vec4 outlineColor;
uniform float outlineWidth;

float AlphaAt(vec2 uv)
{
	if (uv.x < 0.0 || uv.x > 1.0 || uv.y < 0.0 || uv.y > 1.0) return 0.0;
	if (flip.x > 0.5) uv.x = 1.0 - uv.x;
	if (flip.y > 0.5) uv.y = 1.0 - uv.y;

	return texture(spriteTexture, uvRect.xy + uv * uvRect.zw).a;
}

void main()
{
	float center = AlphaAt(vUv);
	vec2 step = vec2(outlineWidth) / screenSize;

	float neighbor = 0.0;
	for (int i = 1; i <= 2; ++i)
	{
		float p = float(i) * 0.5;
		for (int j = 0; j < DIR; ++j)
		{
			float angle = float(j) * float(2) * PI / float(DIR);
			vec2 dir = vec2(cos(angle), sin(angle));
			neighbor = max(neighbor, AlphaAt(vUv + dir * step * p));
		}
	}

	float a = neighbor * (1.0 - center);
	if (a < 0.01) discard;

	fragColor = vec4(outlineColor.rgb, outlineColor.a * a);
}