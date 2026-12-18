#pragma once

#include <memory>
#include <string>
#include <cstdint>

#include "Modules/Module.h"
#include <Utility/ID.h>

namespace Engine
{
	class GameObject;

	// Identifier
	using TypeId = const void*;

	template<class T>
	inline TypeId GetTypeId()
	{
		static const char marker = 0;
		return &marker;
	}

	// Base class of all the components (and scripts)
	class Component : public Module
	{
	public:
		Component() { id = ID::GetID(); }
		virtual ~Component() = default;

		// Game loop
		virtual bool Init() override { return true; }
		virtual void Start() override {}
		virtual void PreUpdate(float dt) override {}
		virtual void Update(float dt) override {}
		virtual void PostUpdate(float dt) override {}
		virtual void Render(const Matrix4x4& view, const Matrix4x4& projection, const std::shared_ptr <Frustum> frustum = nullptr) override {}
		virtual void Destroy() override {}
		//virtual std::string GetComponentTypeName() { return "Component"; } // make abstract later to force override
		virtual void DrawInspectorFields() {} // make abstract later to force override

		virtual void OnEnable() {}
		virtual void OnDisable() {}

		virtual void OnDrawGizmos() {}
		virtual void OnDrawGizmosSelected() {}

		virtual bool CanBeRemoved() const { return true; }
		virtual bool CanBeDisabled() const { return true; }

		virtual void Enable() override { active = true; OnEnable(); }
		virtual void Disable() override { active = false; OnDisable(); }

		// It is a weak pointer to avoid circular references, but we can get a shared pointer with GetGameObject()
		void SetGameObject(std::shared_ptr<GameObject> object) { gameObject = object; }
		std::shared_ptr<GameObject> GetGameObject() const { return !gameObject.expired() ? gameObject.lock() : nullptr; }

		// State and identity
		void SetID(uint64_t id) { this->id = id; }
		bool IsActive() const { return active; }
		uint64_t GetId() const { return id; }
		TypeId GetType() const { return typeId; }

		bool active = true;

	protected:
		uint64_t id = 0;
		std::weak_ptr<GameObject> gameObject;
		friend class GameObject;	// GameObject sets the typeId when adding a component
		TypeId typeId = nullptr;
	};
}