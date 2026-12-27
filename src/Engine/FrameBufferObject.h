#pragma once

#include "PrintLog/Log.h"
#include <glad/glad.h>

namespace Engine
{
	class FrameBufferObject
	{
	public:
		FrameBufferObject() = default;
		FrameBufferObject(const FrameBufferObject&) = delete;
		FrameBufferObject& operator=(const FrameBufferObject&) = delete;

		// Creates or resizes the buffers
		void Resize(int width, int height)
		{
			if (width <= 0 || height <= 0) return;
			if (fbo != 0 && width == this->width && height == this->height) return;

			const bool isNew = fbo == 0;
			if (isNew)
			{
				glGenFramebuffers(1, &fbo);
				glGenTextures(1, &color);
				glGenRenderbuffers(1, &depthStencil);
			}

			this->width = width;
			this->height = height;

			glBindTexture(GL_TEXTURE_2D, color);
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
			glBindTexture(GL_TEXTURE_2D, 0);

			glBindRenderbuffer(GL_RENDERBUFFER, depthStencil);
			glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, width, height);
			glBindRenderbuffer(GL_RENDERBUFFER, 0);

			if (isNew)
			{
				glBindFramebuffer(GL_FRAMEBUFFER, fbo);
				glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, color, 0);
				glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, depthStencil);

				if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
					LOG_WARNING("Frame buffer incomplete");

				glBindFramebuffer(GL_FRAMEBUFFER, 0);
			}
		}

		void Destroy()
		{
			if (fbo) glDeleteFramebuffers(1, &fbo);
			if (color) glDeleteTextures(1, &color);
			if (depthStencil) glDeleteRenderbuffers(1, &depthStencil);
			fbo = color = depthStencil = 0;
			width = height = 0;
		}

		GLuint Id() const 		{ return fbo; }
		GLuint Texture() const 	{ return color; }
		int Width() const 		{ return width; }
		int Height() const 		{ return height; }

	private:
		GLuint fbo = 0;
		GLuint color = 0;
		GLuint depthStencil = 0;
		int width = 0;
		int height = 0;
	};
}