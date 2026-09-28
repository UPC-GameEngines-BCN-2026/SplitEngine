#include "Camera.h"
#include "Utility/Log.h"
#include <SDL3/SDL.h>

Camera::Camera() 
{

}

void Camera::GatherCameraInput()
{
    int numKeys;
    const bool* keys = SDL_GetKeyboardState(&numKeys);


    if (keys[SDL_SCANCODE_LALT]) LOG("Alt");
}