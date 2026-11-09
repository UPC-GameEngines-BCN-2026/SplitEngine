#include "Gizmos.h"
#include <glad/glad.h>;

void Gizmos::DrawFrustum(Vector3 center, float fov, float nearPlane, float farPlane, float aspect)
{
}

void Gizmos::DrawLine(Vector2 from, Vector2 to)
{
	glColor3f(color.r, color.g, color.b);

	glBegin(GL_LINE);
	glVertex2f(from.x, from.y);
	glVertex2f(to.x, to.y);
	glEnd();

	glFlush();
}

void Gizmos::DrawCube(Vector3 center, Vector3 size)
{
}

void Gizmos::DrawWireCube(Vector3 center, Vector3 size)
{
}

void Gizmos::DrawSphere(Vector3 center, Vector3 radius)
{
}

void Gizmos::DrawWireSphere(Vector3 center, Vector3 radius)
{
}