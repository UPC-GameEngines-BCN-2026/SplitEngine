#pragma once

#include <memory>
#include <nlohmann/json.hpp>

#include "UndoManager.h"
#include "GameObject/GameObject.h"
#include "Component/ComponentRegistry.h"

using json = nlohmann::json;

namespace Editor
{
	class ModifyComponentCommand : public Command
	{
	public:
		ModifyComponentCommand(uint64_t objectId, uint64_t componentId, json before, json after) :
			objectId(objectId), componentId(componentId), before(std::move(before)), after(std::move(after)) {
		}

		void Undo() override { Apply(before); }
		void Redo() override { Apply(after); }

		static uint64_t Key(const Component& component)
		{
			return component.GetType() == GetTypeId<Transform>() ? 0 : component.GetId();
		}

		static json Snapshot(const Component& component)
		{
			const auto* serializer = ComponentRegistry::Get().GetSerializerByTypeId(component.GetType());
			return { { "active", component.active }, { "data", serializer ? serializer->save(component) : json::object() } };
		}

	private:
		void Apply(const json& snapshot) const
		{
			auto go = GameObject::FindById(objectId);
			if (!go) return;

			std::shared_ptr<Component> component = componentId == 0 ? go->transform : go->GetComponent(componentId);
			if (!component) return;

			const auto* serializer = ComponentRegistry::Get().GetSerializerByTypeId(component->GetType());
			if (!serializer) return;

			component->active = snapshot["active"];
			serializer->apply(*component, snapshot["data"]);
		}

		uint64_t objectId, componentId;
		json before, after;
	};

	class ModifyGameObjectCommand : public Command
	{
	public:
		ModifyGameObjectCommand(uint64_t objectId, json before, json after) :
			objectId(objectId), before(std::move(before)), after(std::move(after)) {
		}

		void Undo() override { Apply(before); }
		void Redo() override { Apply(after); }

		static json Snapshot(const GameObject& go)
		{
			return { { "name", go.name }, { "active", go.active }, { "tag", go.tag }, { "layer", go.layer } };
		}

	private:
		void Apply(const json& snapshot) const
		{
			auto go = GameObject::FindById(objectId);
			if (!go) return;

			go->name = snapshot["name"];
			go->active = snapshot["active"];
			go->tag = snapshot["tag"];
			go->layer = snapshot["layer"];
		}

		uint64_t objectId;
		json before, after;
	};
}