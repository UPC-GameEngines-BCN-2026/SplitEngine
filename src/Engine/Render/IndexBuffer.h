#pragma once

#include <glad/glad.h>
#include <cstdint>

namespace Engine
{
    class IndexBuffer
    {
    public:
        IndexBuffer(const uint32_t* data, uint32_t count) : count(count)
        {
            glCreateBuffers(1, &id);
            glNamedBufferData(id, count * sizeof(uint32_t), data, GL_STATIC_DRAW);
        }
        ~IndexBuffer() { if (id) glDeleteBuffers(1, &id); }

        IndexBuffer(const IndexBuffer&) = delete;
        IndexBuffer& operator=(const IndexBuffer&) = delete;
        IndexBuffer(IndexBuffer&& o) noexcept : id(o.id), count(o.count) { o.id = 0; o.count = 0; }
        IndexBuffer& operator=(IndexBuffer&& o) noexcept
        {
            if (this != &o) { if (id) glDeleteBuffers(1, &id); id = o.id; count = o.count; o.id = 0; o.count = 0; }
            return *this;
        }

        void Bind() const { glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, id); }
        uint32_t GetCount() const { return count; }

    private:
        GLuint id = 0;
        uint32_t count = 0;
    };
}