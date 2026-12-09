#include "RenderModule.h"

#include <algorithm>
#include <cmath>

#include <PrintLog/Log.h>
#include <Utility/ShaderUtils.h>
#include <Utility/Gizmos.h>
#include <Utility/SelectionManager.h>
#include <Scene/Scene.h>
#include <GameObject/GameObject.h>
#include <Components/Mesh.h>
#include <Components/MeshRenderer.h>
#include <Components/SpriteRenderer.h>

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
}

RenderModule::RenderModule() { Instance = this; }
RenderModule::~RenderModule() { if (Instance == this) Instance = nullptr; }

bool RenderModule::Init()
{
    glEnable(GL_DEBUG_OUTPUT);
    glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);

    glDebugMessageCallback([](GLenum, GLenum type, GLuint id, GLenum severity, GLsizei, const GLchar* msg, const void*)
        {
            if (severity == GL_DEBUG_SEVERITY_NOTIFICATION) return;
            LOG_ERROR("OpenGL [", id, "] ", (type == GL_DEBUG_TYPE_ERROR ? "ERROR: " : ""), msg);
        }, nullptr);

    glClipControl(GL_LOWER_LEFT, GL_ZERO_TO_ONE);

    auto load = [&](ShaderId id, const char* v, const char* f, const char* g = nullptr)
        {
            shaders[(size_t)id] = Shader::FromFiles(v, f, g);
        };

    load(ShaderId::Gizmos,      "Assets/Shaders/Gizmos.vert", "Assets/Shaders/Gizmos.frag");
    load(ShaderId::Primitive,   "Assets/Shaders/Source.vert", "Assets/Shaders/Source.frag");
    load(ShaderId::Sprite,      "Assets/Shaders/Sprite.vert", "Assets/Shaders/Sprite.frag");
    load(ShaderId::Mesh,        "Assets/Shaders/Mesh.vert", "Assets/Shaders/Mesh.frag");
    load(ShaderId::Normals,     "Assets/Shaders/Normals.vert", "Assets/Shaders/Normals.frag", "Assets/Shaders/Normals.geom");
    load(ShaderId::Color,       "Assets/Shaders/Color.vert", "Assets/Shaders/Color.frag");
    load(ShaderId::Outline,     "Assets/Shaders/Color.vert", "Assets/Shaders/Outline.frag");
    load(ShaderId::Grid,        "Assets/Shaders/Grid.vert", "Assets/Shaders/Grid.frag");

    meshMaterialUniforms.CacheUniforms(GetShader(ShaderId::Mesh).Id());

    VertexLayout quadLayout{};
    quadLayout.stride = 5 * sizeof(float);
    quadLayout.attributes = { {0, 3, 0}, {1, 2, 3 * sizeof(float)} };
    unitQuad = std::make_unique<GPUMesh>(kQuadVertices, sizeof(kQuadVertices), kQuadIndices, 6, quadLayout);

    emptyVao = std::make_unique<VAO>();

    Gizmos::Init(&GetShader(ShaderId::Gizmos));
    return true;
}

void RenderModule::Destroy()
{
    Gizmos::CleanUp();
    unitQuad.reset();
    emptyVao.reset();
    for (auto& s : shaders) s.reset();
}

void RenderModule::BeginPass(const FrameBufferObject& target, int w, int h, const RenderContext& c)
{
    ctx = c;

    glBindFramebuffer(GL_FRAMEBUFFER, target.FBO_ID);
    glViewport(0, 0, w, h);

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

    scene.UpdateVisibility(frustum);

    scene.ForEachActive([&](const std::shared_ptr<GameObject>& go)
        {
            auto* sr = go->TryGetComponent<SpriteRenderer>();
            bool visible = !frustum || go->GetVisible();
            if (!visible && sr)
            {
                if (go->GetBodyType() != BodyType::STATIC)  visible = frustum->IsInFrustum(sr->GetAABB());
            }
            if (visible)
            {
                go->RenderComponents(view, projection, frustum);

                if (auto* mr = go->TryGetComponent<MeshRenderer>())
                {
                    if (wireframe) DrawWireframe(*mr, view, projection);

                    const bool selected = go->GetSelected() || std::find(selection.begin(), selection.end(), go) != selection.end();
                    if (selected) DrawOutline(*mr, view, projection);
                }
            }

            glClear(GL_STENCIL_BUFFER_BIT);
        });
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
    const bool model = r.IsModel();
    GPUMesh* primitive = model ? nullptr : r.GetPrimitive();
    if (!model && !primitive) return;

    Shader& shader = GetShader(model ? ShaderId::Mesh : ShaderId::Primitive);
    if (!shader.IsValid()) return;

    shader.Bind();
    shader.SetMat4("modelViewProj", ModelViewProj(r, view, projection));
    shader.SetFloat("isOutline", 1.f);

    ScopedCapability offset(GL_POLYGON_OFFSET_LINE, true);
    glPolygonOffset(0.f, -1000.f);
    glLineWidth(1.f);
    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);

    if (model) { for (const auto& m : r.GetMeshes()) if (m) m->Draw(); }
    else primitive->Draw();

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
}

void RenderModule::DrawOutline(MeshRenderer& r, const Matrix4x4& view, const Matrix4x4& projection)
{
    if (!r.IsModel()) return;

    Shader& shader = GetShader(ShaderId::Outline);
    if (!shader.IsValid()) return;

    glStencilFunc(GL_NOTEQUAL, 1, 0xFF);
    glStencilMask(0x00);
    {
        ScopedCapability depth(GL_DEPTH_TEST, false);

        shader.Bind();
        shader.SetMat4("modelViewProj", ModelViewProj(r, view, projection));
        shader.SetVec3("pickingColor", 0.2f, 0.9f, 0.7f);

        glLineWidth(10.f);
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        for (const auto& m : r.GetMeshes()) if (m) m->Draw();
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        glLineWidth(1.f);
    }
    glStencilOp(GL_KEEP, GL_REPLACE, GL_REPLACE);
    glStencilFunc(GL_ALWAYS, 1, 0xFF);
    glStencilMask(0xFF);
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

    const auto transform = s.GetGameObject()->transform;
    const float width = s.sprite.GetWidth() * transform->localScale.x;
    const float height = s.sprite.GetHeight() * transform->localScale.y;

    shader.Bind();
    shader.SetMat4("modelViewProj", projection * view * transform->GetWorldMatrix());
    shader.SetInt("screenMode", 0);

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

    const Vector2 h = s.GetHalfExtents();
    shader.SetVec2("screenSize", h.x * 2.0f, h.y * 2.0f);
    shader.SetVec4("color", s.color.r, s.color.g, s.color.b, s.color.a);
    shader.SetVec4("uvRect", s.uvRect.x, s.uvRect.y, s.uvRect.z, s.uvRect.w);

    s.sprite.texture->Bind(0);
    shader.SetInt("spriteTexture", 0);

    ScopedCapability blend(GL_BLEND, true);
    ScopedCapability cull(GL_CULL_FACE, false);
    ScopedCapability depth(GL_DEPTH_TEST, (bool)glIsEnabled(GL_DEPTH_TEST));
    //ScopedCapability depth(GL_DEPTH_TEST, s.space == Space::World ? (bool)glIsEnabled(GL_DEPTH_TEST) : false); // UI
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    unitQuad->Draw();
}