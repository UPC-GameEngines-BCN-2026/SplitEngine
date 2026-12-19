#pragma once

#include <glad/glad.h>
#include <cstddef>

namespace Engine
{
    class VBO
    {
    public:
        VBO(const void* data, size_t size, GLenum usage = GL_STATIC_DRAW) : usage(usage)
        {
            glCreateBuffers(1, &id);
            SetData(data, size);
        }
        ~VBO() { if (id) glDeleteBuffers(1, &id); }

        VBO(const VBO&) = delete;
        VBO& operator=(const VBO&) = delete;
        VBO(VBO&& o) noexcept : id(o.id), usage(o.usage) { o.id = 0; }
        VBO& operator=(VBO&& o) noexcept
        {
            if (this != &o) { if (id) glDeleteBuffers(1, &id); id = o.id; usage = o.usage; o.id = 0; }
            return *this;
        }

        void Bind() const { glBindBuffer(GL_ARRAY_BUFFER, id); }
        static void Unbind() { glBindBuffer(GL_ARRAY_BUFFER, 0); }

        void SetData(const void* d, size_t s) const { glNamedBufferData(id, s, d, usage); }
        void SetSubData(size_t o, const void* d, size_t s) const { glNamedBufferSubData(id, o, s, d); }

        GLuint Id() const { return id; }

    private:
        GLuint id = 0;
        GLenum usage = GL_STATIC_DRAW;
    };
}