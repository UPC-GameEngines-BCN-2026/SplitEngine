#pragma once

#include <glad/glad.h>
#include <cstdint>
#include <memory>
#include <vector>
#include <Geometry/Vertex.h>
#include "VAO.h"

namespace Engine
{
    class GPUMesh
    {
    public:
        GPUMesh(const void* vertexData, size_t vertexBytes, const uint32_t* indexData, uint32_t indexCount, const VertexLayout& layout, GLenum usage = GL_STATIC_DRAW)
        {
            vao.Bind();
            vao.AddVBO(std::make_unique<VBO>(vertexData, vertexBytes, usage), layout);
            vao.SetIndexBuffer(std::make_unique<IndexBuffer>(indexData, indexCount));
            VAO::Unbind();
            VBO::Unbind();
        }

        GPUMesh(const std::vector<Vertex>& v, const std::vector<uint32_t>& idx, const VertexLayout& layout) : GPUMesh(v.data(), v.size() * sizeof(Vertex), idx.data(), (uint32_t)idx.size(), layout) {}

        GPUMesh(const GPUMesh&) = delete;
        GPUMesh& operator=(const GPUMesh&) = delete;

        void Draw(GLenum mode = GL_TRIANGLES) const
        {
            if (vao.IndexCount() == 0) return;
            vao.Bind();
            glDrawElements(mode, (GLsizei)vao.IndexCount(), GL_UNSIGNED_INT, nullptr);
            VAO::Unbind();
        }

        uint32_t IndexCount() const { return vao.IndexCount(); }
        VBO& VB() { return vao.VB(); }

    private:
        VAO vao;
    };
}