#pragma once

#include <variant>

#include "Meta.h"
#include "ModelMeta.h"
#include "TextureMeta.h"
#include "AudioMeta.h"
#include "ShaderMeta.h"
#include "MeshMeta.h"

namespace Engine
{
	using AssetMeta = std::variant<
		Meta,
		ModelMeta,
		TextureMeta,
		AudioMeta,
		ShaderMeta,
		MeshMeta
		// SceneMeta,
		// ...
	>;
}
