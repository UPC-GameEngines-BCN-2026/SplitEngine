#include "RenderModule.h"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <vector>

#include <PrintLog/Log.h>
#include <Utility/ShaderUtils.h>
#include <Utility/Gizmos.h>
#include <Utility/SelectionManager.h>
#include <Scene/Scene.h>
#include <GameObject/GameObject.h>
#include <Components/Mesh.h>
#include <Components/MeshRenderer.h>
#include <Components/SpriteRenderer.h>
#include "Resources/ResourceManager.h"

#include <Utility/MainThread.h>
#include <Components/SubComponents/TextureManager.h>
#include <il.h>
#include <ilu.h>

namespace Engine
{
    namespace
    {
        // pos (x, y, z) + uv (u, v)
        constexpr float kQuadVertices[] = {
            -0.5f, -0.5f, 0.0f,  0.0f, 0.0f,
             0.5f, -0.5f, 0.0f,  1.0f, 0.0f,
             0.5f,  0.5f, 0.0f,  1.0f, 1.0f,
            -0.5f,  0.5f, 0.0f,  0.0f, 1.0f,
        };
        constexpr uint32_t kQuadIndices[] = { 0, 1, 2, 2, 3, 0 };

        // Where the gradient of the outline arrives
        constexpr float kOutlineRadius = 5.0f;
        constexpr float kOutlineThickness = 1.0f;
        constexpr float kOutlineAlpha = 1.0f;

        constexpr bool kOutlineUseScissor = true;

        class ScopedCapability
        {
        public:
            ScopedCapability(GLenum cap, bool enable) : cap(cap), was(glIsEnabled(cap))
            {
                if (enable) glEnable(cap); else glDisable(cap);
            }
            ~ScopedCapability() { if (was) glEnable(cap); else glDisable(cap); }

            ScopedCapability(const ScopedCapability&) = delete;
            ScopedCapability& operator=(const ScopedCapability&) = delete;

        private:
            GLenum cap;
            GLboolean was;
        };

        Matrix4x4 ModelViewProj(const Component& c, const Matrix4x4& view, const Matrix4x4& projection)
        {
            return projection * view * c.GetGameObject()->transform->GetWorldMatrix();
        }

        struct NdcBounds
        {
            float minX = 0.f;
            float minY = 0.f;
            float maxX = 0.f;
            float maxY = 0.f;
            bool valid = false;
        };

        // Item queued for outline rendering
        struct OutlineItem
        {
            MeshRenderer* renderer;
            Matrix4x4 modelViewProj;
            NdcBounds bounds;
        };

        // The mask used to draw outlines
        struct OutlineMask
        {
            GLuint fbo = 0;
            GLuint tex = 0;
            int width = 0;
            int height = 0;
        };

        std::vector<OutlineItem>& OutlineQueue()
        {
            static std::vector<OutlineItem> queue;
            return queue;
        }

        OutlineMask& GetOutlineMask()
        {
            static OutlineMask mask;
            return mask;
        }

        void ReleaseOutlineMask()
        {
            OutlineMask& mask = GetOutlineMask();
            if (mask.fbo) glDeleteFramebuffers(1, &mask.fbo);
            if (mask.tex) glDeleteTextures(1, &mask.tex);
            mask = OutlineMask{};
        }

        // Create the mask
        bool EnsureOutlineMask(int width, int height)
        {
            OutlineMask& mask = GetOutlineMask();
            if (mask.fbo && mask.width == width && mask.height == height) return true;

            ReleaseOutlineMask();

            glCreateTextures(GL_TEXTURE_2D, 1, &mask.tex);
            glTextureStorage2D(mask.tex, 1, GL_R8, width, height);
            glTextureParameteri(mask.tex, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
            glTextureParameteri(mask.tex, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
            glTextureParameteri(mask.tex, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTextureParameteri(mask.tex, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

            glCreateFramebuffers(1, &mask.fbo);
            glNamedFramebufferTexture(mask.fbo, GL_COLOR_ATTACHMENT0, mask.tex, 0);

            if (glCheckNamedFramebufferStatus(mask.fbo, GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
            {
                LOG_ERROR("Outline mask framebuffer is incomplete.");
                ReleaseOutlineMask();
                return false;
            }

            mask.width = width;
            mask.height = height;
            return true;
        }

        // Calculate the rectangle that the object occupies on the screen 
        NdcBounds ComputeNdcBounds(const Bounds& b, const Matrix4x4& viewProj)
        {
            NdcBounds out;
            if (!b.valid) return out;

            Matrix4x4 m = viewProj;
            const float* d = m.data();

            float minX = FLT_MAX;
            float minY = FLT_MAX;
            float maxX = -FLT_MAX;
            float maxY = -FLT_MAX;

            for (int i = 0; i < 8; ++i)
            {
                const Vector3 p = b.GetCorner(i);
                const float cx = d[0] * p.x + d[4] * p.y + d[8] * p.z + d[12];
                const float cy = d[1] * p.x + d[5] * p.y + d[9] * p.z + d[13];
                const float cw = d[3] * p.x + d[7] * p.y + d[11] * p.z + d[15];

                if (cw <= 0.0001f) return out;

                const float nx = std::clamp(cx / cw, -1000.f, 1000.f);
                const float ny = std::clamp(cy / cw, -1000.f, 1000.f);
                minX = std::min(minX, nx);
                minY = std::min(minY, ny);
                maxX = std::max(maxX, nx);
                maxY = std::max(maxY, ny);
            }

            out = { minX, minY, maxX, maxY, true };
            return out;
        }

        // Draws all the queued objects into the outline mask, then draws the outline over the scene
        void FlushOutlines(Shader& maskShader, Shader& outlineShader, VAO& fullscreenVao)
        {
            std::vector<OutlineItem>& queue = OutlineQueue();
            if (queue.empty()) return;

            if (!maskShader.IsValid() || !outlineShader.IsValid())
            {
                queue.clear();
                return;
            }

            GLint currentFbo = 0;
            GLint viewport[4];
            glGetIntegerv(GL_FRAMEBUFFER_BINDING, &currentFbo);
            glGetIntegerv(GL_VIEWPORT, viewport);

            if (viewport[2] <= 0 || viewport[3] <= 0 || !EnsureOutlineMask(viewport[2], viewport[3]))
            {
                queue.clear();
                return;
            }

            int scissorX = 0;
            int scissorY = 0;
            int scissorW = viewport[2];
            int scissorH = viewport[3];
            bool useScissor = kOutlineUseScissor;

            if (useScissor)
            {
                float minX = FLT_MAX;
                float minY = FLT_MAX;
                float maxX = -FLT_MAX;
                float maxY = -FLT_MAX;

                // Unify all the rectangles of all objects
                for (const OutlineItem& item : queue)
                {
                    if (!item.bounds.valid)
                    {
                        useScissor = false;
                        break;
                    }

                    minX = std::min(minX, item.bounds.minX);
                    minY = std::min(minY, item.bounds.minY);
                    maxX = std::max(maxX, item.bounds.maxX);
                    maxY = std::max(maxY, item.bounds.maxY);
                }

                if (useScissor)
                {
                    const float w = (float)viewport[2];
                    const float h = (float)viewport[3];

                    const int pad = (int)std::ceil(kOutlineRadius) + 2;

                    const int x0 = std::max(0, (int)std::floor((minX * 0.5f + 0.5f) * w) - pad);
                    const int y0 = std::max(0, (int)std::floor((minY * 0.5f + 0.5f) * h) - pad);
                    const int x1 = std::min(viewport[2], (int)std::ceil((maxX * 0.5f + 0.5f) * w) + pad);
                    const int y1 = std::min(viewport[3], (int)std::ceil((maxY * 0.5f + 0.5f) * h) + pad);

                    if (x1 <= x0 || y1 <= y0)
                    {
                        queue.clear();
                        return;
                    }

                    scissorX = x0;
                    scissorY = y0;
                    scissorW = x1 - x0;
                    scissorH = y1 - y0;
                }
            }

            OutlineMask& mask = GetOutlineMask();

            // Draws the selected objects into the mask texture
            {
                ScopedCapability depth(GL_DEPTH_TEST, false);
                ScopedCapability stencil(GL_STENCIL_TEST, false);
                ScopedCapability blend(GL_BLEND, false);
                ScopedCapability cull(GL_CULL_FACE, false);
                ScopedCapability scissor(GL_SCISSOR_TEST, false);

                glBindFramebuffer(GL_FRAMEBUFFER, mask.fbo);
                glViewport(0, 0, viewport[2], viewport[3]);
                glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

                const GLfloat clear[4] = { 0.f, 0.f, 0.f, 0.f };
                glClearNamedFramebufferfv(mask.fbo, GL_COLOR, 0, clear);

                maskShader.Bind();
                maskShader.SetVec3("pickingColor", 1.f, 1.f, 1.f);

                for (const OutlineItem& item : queue)
                {
                    maskShader.SetMat4("modelViewProj", item.modelViewProj);
                    item.renderer->DrawGeometry();
                }
            }

            glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)currentFbo);
            glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);

            // Draws the outline over the scene, using the mask texture and the scissor rectangle
            {
                ScopedCapability depth(GL_DEPTH_TEST, false);
                ScopedCapability stencil(GL_STENCIL_TEST, false);
                ScopedCapability blend(GL_BLEND, true);
                ScopedCapability cull(GL_CULL_FACE, false);
                ScopedCapability scissor(GL_SCISSOR_TEST, useScissor);

                GLint previousScissor[4];
                glGetIntegerv(GL_SCISSOR_BOX, previousScissor);

                if (useScissor) glScissor(viewport[0] + scissorX, viewport[1] + scissorY, scissorW, scissorH);

                glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
                glBindTextureUnit(0, mask.tex);

                outlineShader.Bind();
                outlineShader.SetInt("maskTex", 0);
                outlineShader.SetVec3("outlineColor", 0.2f, 0.9f, 0.7f);
                outlineShader.SetFloat("radius", kOutlineRadius);
                outlineShader.SetFloat("thickness", kOutlineThickness);
                outlineShader.SetFloat("maxAlpha", kOutlineAlpha);

                fullscreenVao.Bind();
                glDrawArrays(GL_TRIANGLES, 0, 3);
                VAO::Unbind();

                glScissor(previousScissor[0], previousScissor[1], previousScissor[2], previousScissor[3]);

                queue.clear();
            }
        }

        void SetSpriteUniforms(Shader& shader, SpriteRenderer& s, const Matrix4x4& mvp)
        {
            const Vector2 h = s.GetHalfExtents();
            shader.SetMat4("modelViewProj", mvp);
            shader.SetVec2("screenSize", h.x * 2.0f, h.y * 2.0f);
            shader.SetVec4("uvRect", s.uvRect.x, s.uvRect.y, s.uvRect.z, s.uvRect.w);

            s.sprite.texture->Bind(0);
            shader.SetInt("spriteTexture", 0);
        }
    }

    RenderModule::RenderModule() { Instance = this; }
    RenderModule::~RenderModule() { if (Instance == this) Instance = nullptr; }

    bool RenderModule::Init()
    {
        ilInit();
        iluInit();
        return true;
    }

    void RenderModule::Start()
    {
        glEnable(GL_DEBUG_OUTPUT);
        glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);

        glDebugMessageCallback([](GLenum, GLenum type, GLuint id, GLenum severity, GLsizei, const GLchar* msg, const void*)
            {
                if (severity == GL_DEBUG_SEVERITY_NOTIFICATION) return;
                while (glGetError() != GL_NO_ERROR) {}
                LOG_ERROR("OpenGL [", id, "] ", (type == GL_DEBUG_TYPE_ERROR ? "ERROR: " : ""), msg);
            }, nullptr);

        glClipControl(GL_LOWER_LEFT, GL_ZERO_TO_ONE);

        auto load = [&](ShaderId id, const char* shaderFile)
            {
                std::error_code ec;
                UID uid = Json::Load<Meta>(FileSystem::GetMetaPath(shaderFile, ec).string().c_str()).m_guid;
                shaders[(size_t)id] = ResourceManager::Get().RequestResource<Shader>(uid);
            };

        load(ShaderId::Gizmos,        "Assets/Shaders/Gizmos.shader");
        load(ShaderId::Primitive,     "Assets/Shaders/Source.shader");
        load(ShaderId::Sprite,        "Assets/Shaders/Sprite.shader");
        load(ShaderId::Mesh,          "Assets/Shaders/Mesh.shader");
        load(ShaderId::Normals,       "Assets/Shaders/Normals.shader");
        load(ShaderId::Color,         "Assets/Shaders/Color.shader");
        load(ShaderId::MeshOutline,   "Assets/Shaders/Outline3D.shader");
        load(ShaderId::SpriteOutline, "Assets/Shaders/Outline2D.shader");
        load(ShaderId::Grid,          "Assets/Shaders/Grid.shader");

        meshMaterialUniforms.CacheUniforms(GetShader(ShaderId::Mesh).Id());

        VertexLayout quadLayout{};
        quadLayout.stride = 5 * sizeof(float);
        quadLayout.attributes = { {0, 3, 0}, {1, 2, 3 * sizeof(float)} };
        unitQuad = std::make_unique<GPUMesh>(kQuadVertices, sizeof(kQuadVertices), kQuadIndices, 6, quadLayout);

        emptyVao = std::make_unique<VAO>();

        Gizmos::Init(&GetShader(ShaderId::Gizmos));
    }

    void RenderModule::Destroy()
    {
        ReleaseOutlineMask();
        OutlineQueue().clear();
        Gizmos::CleanUp();
        unitQuad.reset();
        emptyVao.reset();
        for (auto& s : shaders) s.reset();
        MainThread::ClearTasks();
        TextureManager::Clear();
    }

    void RenderModule::BeginPass(const FrameBufferObject& target, const RenderContext& c)
    {
        ctx = c;

        glBindFramebuffer(GL_FRAMEBUFFER, target.Id());
        glViewport(0, 0, target.Width(), target.Height());

        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glDepthMask(GL_TRUE);
        glStencilMask(0xFF);

        glEnable(GL_DEPTH_TEST);
        glEnable(GL_STENCIL_TEST);
        glClearColor(0.2f, 0.2f, 0.2f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

        glStencilFunc(GL_ALWAYS, 1, 0xFF);
        glStencilOp(GL_KEEP, GL_REPLACE, GL_REPLACE);
    }

    void RenderModule::BeginOverlay()
    {
        glDisable(GL_STENCIL_TEST);
        glDisable(GL_DEPTH_TEST);
    }

    void RenderModule::EndPass()
    {
        glDisable(GL_STENCIL_TEST);
        glDisable(GL_DEPTH_TEST);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }

    void RenderModule::RenderScene(Scene& scene, const Matrix4x4& view, const Matrix4x4& projection, const std::shared_ptr<Frustum>& frustum)
    {
        const DrawMode mode = scene.GetDrawMode();
        const bool wireframe = mode == WIREFRAME || mode == TEXTURED_WIREFRAME;
        const auto& selection = SelectionManager::Get().GetSelection();

        const auto isSelected = [&](const std::shared_ptr<GameObject>& go)
            {
                return go->GetSelected() || std::find(selection.begin(), selection.end(), go) != selection.end();
            };

        scene.UpdateVisibility(frustum);

        scene.ForEachActive([&](const std::shared_ptr<GameObject>& go)
            {
                auto* mr = go->TryGetComponent<MeshRenderer>();
                auto* sr = go->TryGetComponent<SpriteRenderer>();

                bool visible = !frustum || go->GetVisible();
                if (!visible && sr && go->GetBodyType() != BodyType::STATIC)
                    visible = frustum->IsInFrustum(sr->GetAABB());
                if (!visible) return;

                go->RenderComponents(view, projection, frustum);

                if (mr)
                {
                    if (wireframe) DrawWireframe(*mr, view, projection);
                    if (isSelected(go)) DrawOutline(*mr, view, projection);
                }
                else if (sr && isSelected(go)) Draw2DOutline(*sr, view, projection);
            });

        FlushOutlines(GetShader(ShaderId::Color), GetShader(ShaderId::MeshOutline), *emptyVao);
    }

    void RenderModule::DrawGrid(const RenderContext& c)
    {
        Shader& shader = GetShader(ShaderId::Grid);
        if (!shader.IsValid()) return;

        const Matrix4x4 invViewProj = (c.projection * c.view).Inverse();

        float minor = 1.0f, major = 10.0f;
        if (c.is2D)
        {
            minor = powf(10.0f, ceilf(log10f(c.worldByPixel * 12.0f)));
            major = minor * 10.0f;
        }

        shader.Bind();
        shader.SetInt("GridXY", c.is2D ? 1 : 0);
        shader.SetMat4("InvViewProj", invViewProj);
        shader.SetVec3("CameraPos", c.cameraPos.x, c.cameraPos.y, c.cameraPos.z);
        shader.SetFloat("GridSize", minor);
        shader.SetFloat("MajorGridSize", major);
        shader.SetFloat("FadeDistance", 200.0f);
        shader.SetVec3("GridColor", 0.4f, 0.4f, 0.4f);
        shader.SetVec3("MajorGridColor", 0.5f, 0.5f, 0.5f);
        shader.SetVec3("XAxisColor", 0.9f, 0.1f, 0.1f);
        shader.SetVec3("ZAxisColor", 0.3f, 0.5f, 0.9f);

        ScopedCapability depth(GL_DEPTH_TEST, true);
        ScopedCapability blend(GL_BLEND, true);
        ScopedCapability cull(GL_CULL_FACE, false);

        glDepthFunc(GL_LESS);
        glDepthMask(GL_FALSE);
        glStencilMask(0x00);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        emptyVao->Bind();
        glDrawArrays(GL_TRIANGLES, 0, 3);
        VAO::Unbind();

        glDepthMask(GL_TRUE);
        glStencilMask(0xFF);
    }

    void RenderModule::DrawMeshRenderer(MeshRenderer& r, const Matrix4x4& view, const Matrix4x4& projection)
    {
        const Matrix4x4 viewProj = ModelViewProj(r, view, projection);

        if (r.IsModel())
        {
            Shader& shader = GetShader(ShaderId::Mesh);
            if (!shader.IsValid()) return;

            shader.Bind();
            shader.SetMat4("modelViewProj", viewProj);
            shader.SetFloat("isOutline", 0.f);
            shader.SetFloat("ambientStrength", ambientStrength);
            glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

            for (const auto& mesh : r.GetMeshes())
            {
                if (!mesh) continue;
                r.GetMaterial(*mesh).Bind(meshMaterialUniforms);
                mesh->Draw();
            }

            if (r.DrawsVertexNormals() || r.DrawsTriangleNormals()) DrawNormals(r, viewProj);
            if (r.DrawsAABB()) DrawAABBs(r, projection * view);
        }
        else if (GPUMesh* primitive = r.GetPrimitive())
        {
            Shader& shader = GetShader(ShaderId::Primitive);
            if (!shader.IsValid()) return;

            shader.Bind();
            shader.SetMat4("modelViewProj", viewProj);
            shader.SetFloat("isOutline", 0.f);
            glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
            primitive->Draw();
        }
    }

    void RenderModule::DrawWireframe(MeshRenderer& r, const Matrix4x4& view, const Matrix4x4& projection)
    {
        if (!r.HasGeometry()) return;

        Shader& shader = GetShader(r.IsModel() ? ShaderId::Mesh : ShaderId::Primitive);
        if (!shader.IsValid()) return;

        shader.Bind();
        shader.SetMat4("modelViewProj", ModelViewProj(r, view, projection));
        shader.SetFloat("isOutline", 1.f);

        ScopedCapability offset(GL_POLYGON_OFFSET_LINE, true);
        glPolygonOffset(0.f, -1000.f);
        glLineWidth(1.f);
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);

        r.DrawGeometry();

        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }

    void RenderModule::DrawOutline(MeshRenderer& r, const Matrix4x4& view, const Matrix4x4& projection)
    {
        if (!r.HasGeometry()) return;

        NdcBounds bounds;
        if (kOutlineUseScissor) bounds = ComputeNdcBounds(r.GetWorldBounds(), projection * view);

        OutlineQueue().push_back({ &r, ModelViewProj(r, view, projection), bounds });
    }

    void RenderModule::DrawNormals(const MeshRenderer& r, const Matrix4x4& modelViewProj)
    {
        Shader& shader = GetShader(ShaderId::Normals);
        if (!shader.IsValid()) return;

        shader.Bind();
        shader.SetMat4("modelViewProj", modelViewProj);
        shader.SetFloat("isVertex", r.DrawsVertexNormals() ? 1.f : 0.f);
        shader.SetFloat("isTriangle", r.DrawsTriangleNormals() ? 1.f : 0.f);

        glLineWidth(1.f);
        for (const auto& m : r.GetMeshes()) if (m) m->Draw();
    }

    void RenderModule::DrawAABBs(const MeshRenderer& r, const Matrix4x4& viewProj)
    {
        Shader& shader = GetShader(ShaderId::Color);
        if (!shader.IsValid()) return;

        shader.Bind();
        shader.SetMat4("modelViewProj", viewProj);
        shader.SetVec3("pickingColor", 0.8f, 0.8f, 0.6f);

        glLineWidth(1.5f);
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        for (const auto& m : r.GetMeshes())
            if (m) if (const GPUMesh* box = m->GetAABBGPU()) box->Draw();
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        glLineWidth(1.f);
    }

    void RenderModule::DrawSprite(SpriteRenderer& s, const Matrix4x4& view, const Matrix4x4& projection)
    {
        Shader& shader = GetShader(ShaderId::Sprite);
        if (!shader.IsValid() || !unitQuad || !s.sprite.texture) return;

        shader.Bind();
        SetSpriteUniforms(shader, s, projection * view * s.GetGameObject()->transform->GetWorldMatrix());
        shader.SetInt("screenMode", 0);
        shader.SetVec4("color", s.color.r, s.color.g, s.color.b, s.color.a);

        // Use when UI is added
        /*if (s.space == Space::World)
        {
            shader.SetMat4("modelViewProj", projection * view * transform->GetWorldMatrix());
            shader.SetInt("screenMode", 0);
        }
        else
        {
            GLint vp[4];
            glGetIntegerv(GL_VIEWPORT, vp);
            shader.SetInt("screenMode", 1);
            shader.SetVec2("screenPos", transform->localPosition.x, transform->localPosition.y);
            shader.SetVec2("viewportSize", (float)vp[2], (float)vp[3]);
        }*/

        ScopedCapability blend(GL_BLEND, true);
        ScopedCapability cull(GL_CULL_FACE, false);
        ScopedCapability depth(GL_DEPTH_TEST, (bool)glIsEnabled(GL_DEPTH_TEST));
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        unitQuad->Draw();
    }

    void RenderModule::Draw2DOutline(SpriteRenderer& s, const Matrix4x4& view, const Matrix4x4& projection)
    {
        Shader& shader = GetShader(ShaderId::SpriteOutline);
        if (!shader.IsValid() || !unitQuad || !s.sprite.texture) return;

        shader.Bind();
        SetSpriteUniforms(shader, s, projection * view * s.GetGameObject()->transform->GetWorldMatrix());
        shader.SetVec2("flip", 0.0f, 0.0f);
        shader.SetFloat("outlineWidth", kOutlineThickness * ctx.worldByPixel);
        shader.SetVec4("outlineColor", 0.2f, 0.9f, 0.7f, 1.0f);

        ScopedCapability blend(GL_BLEND, true);
        ScopedCapability cull(GL_CULL_FACE, false);
        ScopedCapability depth(GL_DEPTH_TEST, (bool)glIsEnabled(GL_DEPTH_TEST));
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        unitQuad->Draw();
    }
}