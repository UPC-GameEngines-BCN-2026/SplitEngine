#pragma once

#include "PrintLog/Log.h"

#include <glad/glad.h>

namespace Engine
{
	// IDK if this header will stay forever, but will at least be here until game scene is created and working
	struct FrameBufferObject
	{
		GLuint FBO_ID = 0;
		GLuint RENDER_TO_TEXTURE_ID = 0;
		GLuint RBO_DEPTH_STENCIL_ID = 0;
	};

	inline void CreateFBO(int width, int height, FrameBufferObject& frameBufferObject)
	{
		// Generate Frame buffer textures if not done earlier
		if (frameBufferObject.FBO_ID == 0)
		{
			glGenFramebuffers(1, &frameBufferObject.FBO_ID);
			glGenTextures(1, &frameBufferObject.RENDER_TO_TEXTURE_ID);
			glGenRenderbuffers(1, &frameBufferObject.RBO_DEPTH_STENCIL_ID);
		}

		// Bind the frame buffer
		glBindFramebuffer(GL_FRAMEBUFFER, frameBufferObject.FBO_ID);

		// Color texture
		glBindTexture(GL_TEXTURE_2D, frameBufferObject.RENDER_TO_TEXTURE_ID);

		// Setup texture filtering params
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

		// Depth/stencil
		glBindRenderbuffer(GL_RENDERBUFFER, frameBufferObject.RBO_DEPTH_STENCIL_ID);

		glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, width, height);

		// Attach
		glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, frameBufferObject.RENDER_TO_TEXTURE_ID, 0);
		glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, frameBufferObject.RBO_DEPTH_STENCIL_ID);

		if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
		{
			LOG_WARNING("Frame buffer incomplete");
		}

		glBindFramebuffer(GL_FRAMEBUFFER, 0);
		glBindTexture(GL_TEXTURE_2D, 0);
		glBindRenderbuffer(GL_RENDERBUFFER, 0);
	}
}