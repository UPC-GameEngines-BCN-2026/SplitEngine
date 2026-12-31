#pragma once
#include <memory>
#include "Component/Component.h"
#include <Geometry/Mesh.h>
#include "Utility/AssetSelector.h"

namespace Engine
{
	class MeshFilter : public Component
	{
	public:
		MeshFilter() { typeId = GetTypeId<MeshFilter>(); }

		bool Init() override;
		void DrawInspectorFields() override;

		void SetMesh(std::shared_ptr<Mesh> newMesh);
		const std::shared_ptr<Mesh>& GetMesh() const { return mesh; }

		std::string meshPath;
		int materialSlot = 0;

	private:
		void SelectMesh(const fs::path& path);
		void ClearMesh();

		std::shared_ptr<Mesh> mesh;
		AssetSelector meshSelector;
	};

	inline void to_json(json& j, const MeshFilter& f)
	{
		j = json{ {"id", f.GetId()}, {"meshPath", f.meshPath}, {"materialIndex", f.materialSlot} };
	}

	inline void from_json(const json& j, MeshFilter& f)
	{
		f.SetID(j["id"]);
		f.meshPath = j.value("meshPath", "");
		f.materialSlot = std::max(0, j.value("materialIndex", 0));
	}
}