#pragma once

#include "PrintLog/Log.h"

#include <glad/glad.h>

// IDK if this header will stay forever, but will at least be here until game scene is created and working
struct FrameBufferObject
{
	GLuint FBO_ID = 0;
	GLuint RENDER_TO_TEXTURE_ID = 0;
	GLuint RBO_DEPTH_STENCIL_ID = 0;
};

inline void CreateFBO(int width, int height, FrameBufferObject& fbo)
{
    // Create frame buffer object if it didnt exist
    if (fbo.FBO_ID == 0)
    {
        // Create FrameBuffer objects
        glGenFramebuffers(1, &fbo.FBO_ID);
        glBindFramebuffer(GL_FRAMEBUFFER, fbo.FBO_ID);

        glGenTextures(1, &fbo.RENDER_TO_TEXTURE_ID);
        glBindTexture(GL_TEXTURE_2D, fbo.RENDER_TO_TEXTURE_ID);

        glGenRenderbuffers(1, &fbo.RBO_DEPTH_STENCIL_ID);
        glBindRenderbuffer(GL_RENDERBUFFER, fbo.RBO_DEPTH_STENCIL_ID);

        // Setup texture filtering params
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        // Attach color + depth&stencil buffers
        // We can attach more than one color fragment shader output simultanously. For our purpose, we only attach one. 
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fbo.RENDER_TO_TEXTURE_ID, 0);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, fbo.RBO_DEPTH_STENCIL_ID);
    }

    // Bind Render to Texture for resizing
    glBindTexture(GL_TEXTURE_2D, fbo.RENDER_TO_TEXTURE_ID);
    // glTexImage2D only reallocates color data within GPU memory inside existing ID
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

    // Bind Depth&Stencil for resizing
    glBindRenderbuffer(GL_RENDERBUFFER, fbo.RBO_DEPTH_STENCIL_ID);
    // glRenderbufferStorage only reallocates depth&stencil data within GPU memory inside existing ID
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, width, height);

    // Validation for creation/reuse of frame buffer
    glBindFramebuffer(GL_FRAMEBUFFER, fbo.FBO_ID);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    {
        LOG_ERROR("Frame buffer incomplete");
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}