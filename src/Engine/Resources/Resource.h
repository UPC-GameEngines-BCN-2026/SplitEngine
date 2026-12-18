#pragma once

#include "Utility/ID.h"

namespace Engine
{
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
		Resource(std::string name, std::string path) : m_name(name), m_path(path) {}

		Resource(UID id, ResourceType type, std::string name, std::string path) : m_id(id), m_type(type), m_referenceCount(0), m_name(name), m_path(path) {}

		virtual ~Resource() {}
		ResourceType GetType() const { return m_type; }
		void SetType(const ResourceType type) { m_type = type; }
		UID GetID() const { return m_id; }
		void SetID(const UID id) { m_id = id; }
		std::string GetName() const { return m_name; }
		void SetName(const std::string name) { m_name = name; }
		std::string GetPath() const { return m_path; }
		void SetPath(const std::string path) { m_path = path; }

		uint32_t GetReferenceCount() const { return m_referenceCount; }
		void IncrementReferenceCount() { m_referenceCount++; }
		void DecrementReferenceCount() { m_referenceCount--; }
		bool IsLoadedToMemory() const { return m_referenceCount > 0; }

		virtual void Release() = 0;

	protected:
		UID m_id = 0;
		ResourceType m_type = UNKNOWN;
		uint32_t m_referenceCount = 0;
		std::string m_name;
		std::string m_path;

	};
}