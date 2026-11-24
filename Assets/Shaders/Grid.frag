#version 460 core

in vec2 uv;
out vec4 FragColor;

uniform mat4 InvViewProj;
uniform vec3 CameraPos;

uniform float GridSize;
uniform float MajorGridSize;
uniform float FadeDistance;

uniform vec3 GridColor;
uniform vec3 MajorGridColor;
uniform vec3 XAxisColor;
uniform vec3 ZAxisColor;

uniform bool GridXY;

float getLineIntensity(vec2 worldPosition, float gridSpacing)
{
    vec2 gridCoord = worldPosition / gridSpacing;
    vec2 lineDistance = abs(fract(gridCoord));
    vec2 lineWidth = max(fwidth(gridCoord), vec2(0.00001));
    vec2 lineIntensity = 1.0 - smoothstep(lineWidth * 0.5, lineWidth * 1.5, lineDistance);
    return max(lineIntensity.x, lineIntensity.y);
}

void main()
{
    // Pixel position in normalized device coordinates, from -1 to 1
    vec2 normalizedCoords = uv * 2.0 - 1.0;

    vec3 worldPosition;
    float distanceFade = 1.0;

    if (GridXY)
    {
        vec4 p = InvViewProj * vec4(normalizedCoords, 0.0, 1.0);
        worldPosition = vec3(p.xy / p.w, 0.0);
    }
    else
    {
        // Calculate world position with a ray
        vec4 nearClipPosition = InvViewProj * vec4(normalizedCoords, -1.0, 1.0);
        vec4 farClipPosition  = InvViewProj * vec4(normalizedCoords,  1.0, 1.0);

        vec3 nearWorldPosition = nearClipPosition.xyz / nearClipPosition.w;
        vec3 farWorldPosition  = farClipPosition.xyz / farClipPosition.w;

        vec3 rayDirection = farWorldPosition - nearWorldPosition;
        if (abs(rayDirection.y) < 0.00001) discard;

        float intersectionDistance = -nearWorldPosition.y / rayDirection.y;
        if (intersectionDistance < 0.0) discard;

        worldPosition = nearWorldPosition + intersectionDistance * rayDirection;

        // Fade based on distance from the camera
        float cameraDistance = length(worldPosition - CameraPos);
        if (cameraDistance >= FadeDistance) discard;
        distanceFade = 1.0 - smoothstep(FadeDistance * 0.1, FadeDistance, cameraDistance);
    }

    vec2 planePos = GridXY ? worldPosition.xy : worldPosition.xz;

    // Calculate grid lines color
    float minorLineIntensity = getLineIntensity(planePos, GridSize);
    float majorLineIntensity = getLineIntensity(planePos, MajorGridSize);
    vec3 gridLineColor = mix(GridColor, MajorGridColor, majorLineIntensity * 0.8);

    // Calculate transparency
    float gridAlpha = max(minorLineIntensity * 0.4, majorLineIntensity * 0.6) * distanceFade;
    if (gridAlpha < 0.001) discard;

    // TODO: Highlight X and Z world axis with XAxisColor and ZAxisColor

    FragColor = vec4(gridLineColor, gridAlpha);
}