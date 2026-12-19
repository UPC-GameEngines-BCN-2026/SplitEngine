#pragma once

#include <array>
#include <memory>

#include "Modules/Module.h"
#include "Math/Matrix4x4.h"
#include "Math/Vector3.h"
#include "Camera/Frustum.h"
#include <Components/Material.h>
#include <Render/Shader.h>
#include <Render/GPUMesh.h>
#include <Render/VAO.h>
#include <FrameBufferObject.h>

namespace Engine
{
    class Scene;
    class MeshRenderer;
    class SpriteRenderer;

    enum class ShaderId
    {
        Primitive,
        Mesh,
        Normals,
        MeshOutline,
        SpriteOutline,
        Color,
        Sprite,
        Grid,
        Gizmos,
        Count
    };

    struct RenderContext
    {
        Matrix4x4 view, projection;
        Vector3 cameraPos;
        std::shared_ptr<Frustum> frustum;
        bool is2D = false;
        float worldByPixel = 1.f;
    };

    class RenderModule : public Module
    {
    public:
        static RenderModule& Get() { return *Instance; }

        RenderModule();
        ~RenderModule();
        bool Init() override;
        void Start() override;
        void Destroy() override;

        Shader& GetShader(ShaderId id) { return *shaders[(size_t)id]; }

        void BeginPass(const FrameBufferObject& target, int w, int h, const RenderContext& ctx);
        void BeginOverlay();
        void EndPass();
        const RenderContext& Ctx() const { return ctx; }

        void RenderScene(Scene& scene, const Matrix4x4& view, const Matrix4x4& projection, const std::shared_ptr<Frustum>& frustum);

        void DrawGrid(const RenderContext& c);
        void DrawMeshRenderer(MeshRenderer& r, const Matrix4x4& view, const Matrix4x4& projection);
        void DrawWireframe(MeshRenderer& r, const Matrix4x4& view, const Matrix4x4& projection);
        void DrawOutline(MeshRenderer& r, const Matrix4x4& view, const Matrix4x4& projection);
        void DrawSprite(SpriteRenderer& s, const Matrix4x4& view, const Matrix4x4& projection);
        void Draw2DOutline(SpriteRenderer& s, const Matrix4x4& view, const Matrix4x4& projection);

        void  SetAmbientStrength(float v) { ambientStrength = v; }
        float GetAmbientStrength() const { return ambientStrength; }

    private:
        void DrawNormals(const MeshRenderer& r, const Matrix4x4& modelViewProj);
        void DrawAABBs(const MeshRenderer& r, const Matrix4x4& viewProj);

    private:
        inline static RenderModule* Instance = nullptr;

        RenderContext ctx;
        std::array<std::shared_ptr<Shader>, (size_t)ShaderId::Count> shaders;
        MaterialUniforms meshMaterialUniforms;

        std::unique_ptr<GPUMesh> unitQuad;
        std::unique_ptr<VAO> emptyVao;

        float ambientStrength = 1.0f;
    };
}