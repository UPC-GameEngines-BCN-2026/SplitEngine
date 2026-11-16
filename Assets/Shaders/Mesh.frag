#version 460 core

in vec3 vNormal;
in vec2 vUV;

// Only diffuse for now, when the lightining is done I will added the other maps
uniform sampler2D diffuseMap;
uniform int hasDiffuse;
uniform vec3 baseColor;

uniform vec3 lightPosition;
uniform vec3 lightColor;

uniform float ambientStrength = 1.0f;
uniform float brightness = 1.0f;
uniform float isOutline = 0.0f;

out vec4 FragColor;

float near = 0.1f; //should get the values from uniform
float far = 1000.0f;

float linearizeDepth(float depth)
{
	return (2.0 * near * far) / (far + near - (depth * 2.0 - 1.0) * (far - near));
}
	

void main()
{
	//vec3 ambient = ambientStrength * lightColor;

	//vec3 norm = normalize(vNormal);
    //vec3 lightDir = normalize(lightPosition - vUV);
    //float diff = max(dot(norm, lightDir), 0.0);
    //vec3 diffuse = diff * lightColor;
	
    //vec3 result = (ambient + diffuse) * baseColor;

	//FragColor = vec4(result, 1.0);


	vec3 color = (hasDiffuse == 1) ? texture(diffuseMap, vUV).rgb : baseColor; 
	float depth = linearizeDepth(gl_FragCoord.z) / far;

	FragColor = isOutline == 0.0f ? vec4(color * brightness * ambientStrength * (1.0f-depth), 1.0f) : vec4(vec3(0.3f,0.7f,1.0f)* brightness,1.0f);  //need to fix z-fighting
}