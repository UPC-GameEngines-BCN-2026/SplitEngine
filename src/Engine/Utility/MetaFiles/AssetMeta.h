#pragma once

#include <variant>

#include "Meta.h"
#include "ModelMeta.h"
#include "TextureMeta.h"

using AssetMeta = std::variant<
	Meta,
	ModelMeta,
	TextureMeta
	// ShaderMeta,
	// AudioMeta,
	// SceneMeta,
	// ...
>;