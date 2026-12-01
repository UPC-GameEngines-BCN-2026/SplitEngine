#pragma once

#include "Utility/ID.h"

enum ResourceType {
	TEXTURE,
	MESH,
	MODEL,
	SHADER,
	SCENE,
	AUDIO,
	//...
	UNKNOWN
};

class Resource {
public:
	Resource() {};
	Resource(UID id, ResourceType type) : m_id(id), m_type(type), m_referenceCount(0) {}
	virtual ~Resource();
	ResourceType GetType() const { return m_type; }
	void SetType(const ResourceType type) { m_type = type; }
	UID GetID() const { return m_id; }
	void SetID(const UID id) { m_id = id; }

	uint32_t GetReferenceCount() const { return m_referenceCount; }
	void IncrementReferenceCount() { m_referenceCount++; }
	void DecrementReferenceCount() { m_referenceCount--; }
	bool IsLoadedToMemory() const { m_referenceCount > 0; }

	virtual void SaveMeta() const = 0;
	virtual Meta GetMeta() const = 0;

	virtual void Release() = 0;
	virtual void DrawInspector() = 0;

protected:
	UID m_id = 0;
	ResourceType m_type = UNKNOWN;
	uint32_t m_referenceCount = 0;

};