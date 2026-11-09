#include "Gizmos.h"

void Gizmos::Init()
{
	location = glGetUniformLocation(program, "viewProj");

	glGenVertexArrays(1, &VAO);
	glGenBuffers(1, &VBO);
	glBindVertexArray(VAO);
	glBindBuffer(GL_ARRAY_BUFFER, VBO);

	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(3 * sizeof(float)));

	glBindVertexArray(0);
}

void Gizmos::CleanUp()
{
	glDeleteBuffers(1, &VBO);
	glDeleteVertexArrays(1, &VAO);
	glDeleteProgram(program);
}

void Gizmos::Flush(const Matrix4x4& view, const Matrix4x4& projection)
{
	if (vertices.empty()) return;

	Matrix4x4 viewProj = projection * view;
	glUseProgram(program);
	glUniformMatrix4fv(location, 1, GL_FALSE, viewProj.data());

	glBindVertexArray(VAO);
	glBindBuffer(GL_ARRAY_BUFFER, VBO);
	glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_DYNAMIC_DRAW);
	glDrawArrays(GL_LINES, 0, (GLsizei)vertices.size());
	glBindVertexArray(0);

	vertices.clear();
}

void Gizmos::DrawFrustum(Vector3 center, float fov, float nearPlane, float farPlane, float aspect)
{
}

void Gizmos::DrawLine(Vector3 from, Vector3 to)
{
	vertices.push_back({ from.x, from.y, from.z, color.r, color.g, color.b, color.a });
	vertices.push_back({ to.x, to.y, to.z, color.r, color.g, color.b, color.a });
}

void Gizmos::DrawCube(Vector3 center, Vector3 size)
{
}

void Gizmos::DrawWireCube(Vector3 center, Vector3 size)
{
	Vector3 h = { size.x * 0.5f, size.y * 0.5f, size.z * 0.5f };
	Vector3 p[8] = {
		{ center.x - h.x, center.y - h.y, center.z - h.z },
		{ center.x + h.x, center.y - h.y, center.z - h.z },
		{ center.x + h.x, center.y + h.y, center.z - h.z },
		{ center.x - h.x, center.y + h.y, center.z - h.z },
		{ center.x - h.x, center.y - h.y, center.z + h.z },
		{ center.x + h.x, center.y - h.y, center.z + h.z },
		{ center.x + h.x, center.y + h.y, center.z + h.z },
		{ center.x - h.x, center.y + h.y, center.z + h.z }
	};

	for (int i = 0; i < 4; ++i)
	{
		DrawLine(p[i], p[(i + 1) % 4]);
		DrawLine(p[i + 4], p[(i + 1) % 4 + 4]);
		DrawLine(p[i], p[i + 4]);
	}
}

void Gizmos::DrawSphere(Vector3 center, float radius)
{
	
}

void Gizmos::DrawWireSphere(Vector3 center, float radius)
{
	const int segments = 32;
	const float step = 6.28318530717 / segments;

	for (int i = 0; i < segments; ++i)
	{
		float a = i * step;
		float b = (i + 1) * step;

		DrawLine({ center.x + cosf(a) * radius, center.y + sinf(a) * radius, center.z }, { center.x + cosf(b) * radius, center.y + sinf(b) * radius, center.z });
		DrawLine({ center.x + cosf(a) * radius, center.y, center.z + sinf(a) * radius }, { center.x + cosf(b) * radius, center.y, center.z + sinf(b) * radius });
		DrawLine({ center.x, center.y + cosf(a) * radius, center.z + sinf(a) * radius }, { center.x, center.y + cosf(b) * radius, center.z + sinf(b) * radius });
	}
}