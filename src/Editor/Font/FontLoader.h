#include <imgui.h>
#include "IconsFontAwesome6.h"
#include "IconsMaterialDesign.h"
#include "imgui_freetype.h"
#include <PrintLog/Log.h>

namespace Editor
{
	class FontLoader {
	public:
		static void LoadFonts() {
			ImGuiIO& io = ImGui::GetIO();
			const char* mainFont = "fonts/Nunito-Medium.ttf";
			const char* iconFont = "fonts/fa-solid-900.ttf";
			const char* materialIconFont = "fonts/MaterialIcons-Regular.ttf";

			ImFontConfig mainCfg;
			mainCfg.PixelSnapH = true;
			mainCfg.RasterizerMultiply = 1.5f;
			mainCfg.FontBuilderFlags = ImGuiFreeTypeBuilderFlags_LightHinting | ImGuiFreeTypeBuilderFlags_ForceAutoHint;

			io.Fonts->AddFontFromFileTTF(mainFont, 16.0f, &mainCfg);

			LOG("Font with path '", mainFont, "' loaded successfully.");

			static const ImWchar icons_ranges[] = { ICON_MIN_FA, ICON_MAX_16_FA, 0 };
			ImFontConfig cfg;
			cfg.MergeMode = true;
			cfg.PixelSnapH = true;
			cfg.GlyphMinAdvanceX = 13.0f;
			cfg.GlyphOffset.y = 1.0f;
			cfg.FontBuilderFlags = ImGuiFreeTypeBuilderFlags_LightHinting;

			io.Fonts->AddFontFromFileTTF(iconFont, 15.0f, &cfg, icons_ranges);

			LOG("Icons with path '", iconFont, "' loaded successfully.");

			static const ImWchar mdRange[] = { ICON_MIN_MD, ICON_MAX_16_MD, 0 };

			ImFontConfig mdCfg;
			mdCfg.MergeMode = true;
			mdCfg.PixelSnapH = true;
			mdCfg.GlyphMinAdvanceX = 20.0f;
			mdCfg.GlyphOffset.y = 4.0f;
			mdCfg.FontBuilderFlags = ImGuiFreeTypeBuilderFlags_LightHinting;

			io.Fonts->AddFontFromFileTTF(materialIconFont, 15.0f, &mdCfg, mdRange);

			LOG("Icons with path '", materialIconFont, "' loaded successfully.");
		}
	};
}