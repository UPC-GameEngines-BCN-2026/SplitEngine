#pragma once

#include <glad/glad.h>
#include <cstdint>
#include <memory>
#include <vector>
#include <Geometry/Vertex.h>
#include "VBO.h"
#include "IndexBuffer.h"

namespace Engine
{
    class VAO
    {
    public:
        VAO() { glGenVertexArrays(1, &id); }
        ~VAO() { if (id) glDeleteVertexArrays(1, &id); }

        VAO(const VAO&) = delete;
        VAO& operator=(VAO&& o) noexcept
        {
            if (this != &o) { if (id) glDeleteVertexArrays(1, &id); id = o.id; vbos = std::move(o.vbos); ibo = std::move(o.ibo); o.id = 0; }
            return *this;
        }
        VAO(VAO&& o) noexcept : id(o.id), vbos(std::move(o.vbos)), ibo(std::move(o.ibo)) { o.id = 0; }

        void Bind() const { glBindVertexArray(id); }
        static void Unbind() { glBindVertexArray(0); }

        void AddVBO(std::unique_ptr<VBO> vb, const VertexLayout& layout)
        {
            Bind();
            vb->Bind();
            for (const auto& a : layout.attributes)
            {
                glEnableVertexAttribArray(a.index);
                glVertexAttribPointer(a.index, a.numComponents, GL_FLOAT, GL_FALSE, layout.stride, (const void*)a.offset);
            }
            vbos.push_back(std::move(vb));
        }

        void SetIndexBuffer(std::unique_ptr<IndexBuffer> ib)
        {
            Bind();
            ib->Bind();
            ibo = std::move(ib);
        }

        VBO& VB(size_t i = 0) { return *vbos[i]; }
        uint32_t IndexCount() const { return ibo ? ibo->GetCount() : 0; }

    private:
        GLuint id = 0;
        std::vector<std::unique_ptr<VBO>> vbos;
        std::unique_ptr<IndexBuffer> ibo;
    };
}