#pragma once

#include <glad/glad.h>
#include <string>
#include <unordered_map>
#include "Math/Matrix4x4.h"
#include "Resources/Resource.h"
#include <unordered_set>
#include "Utility/MetaFiles/ShaderMeta.h"
#include "Utility/FileSystem.h"

namespace Engine
{
    class Shader : public Resource
    {
    public:
        explicit Shader(GLuint program = 0, std::string name = "", std::string path = "") : Resource(name, path), id(program) {}
        ~Shader() { if (id) glDeleteProgram(id); }

        Shader(const Shader&) = delete;
        Shader& operator=(const Shader&) = delete;

        bool   IsValid() const { return id != 0; }
        GLuint Id() const { return id; }

        void Bind() const { glUseProgram(id); }
        static void Unbind() { glUseProgram(0); }

        GLint Loc(const char* name) const
        
    public:
        explicit Shader(GLuint program = 0) : id(program) {}
        ~Shader() { if (id) glDeleteProgram(id); }

        Shader(const Shader&) = delete;
        Shader& operator=(const Shader&) = delete;

        bool   IsValid() const { return id != 0; }
        GLuint Id() const { return id; }
        void Release() override;

        static std::shared_ptr<Shader> FromFile(std::string libPath);

        const static std::unordered_set<fs::path> shaderExtensions;

        void Bind() const { glUseProgram(id); }
        static void Unbind() { glUseProgram(0); }

        GLint Loc(const char* name) const
        {
            auto it = cache.find(name);
            if (it != cache.end()) return it->second;
            const GLint loc = glGetUniformLocation(id, name);
            cache.emplace(name, loc);
            return loc;
        }

        void SetMat4(const char* n, const Matrix4x4& m) const { glUniformMatrix4fv(Loc(n), 1, GL_FALSE, m.data()); }
        void SetVec2(const char* n, float x, float y) const { glUniform2f(Loc(n), x, y); }
        void SetVec3(const char* n, float x, float y, float z) const { glUniform3f(Loc(n), x, y, z); }
        void SetVec4(const char* n, float x, float y, float z, float w) const { glUniform4f(Loc(n), x, y, z, w); }
        void SetFloat(const char* n, float v) const { glUniform1f(Loc(n), v); }
        void SetInt(const char* n, int v) const { glUniform1i(Loc(n), v); }

        static std::unique_ptr<Shader> FromFiles(const char* vert, const char* frag, const char* geom = nullptr);

    private:
        GLuint id = 0;
        mutable std::unordered_map<std::string, GLint> cache;
    };
}