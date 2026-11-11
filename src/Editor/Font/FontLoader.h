#include <imgui.h>
#include "IconsFontAwesome6.h"
#include "IconsMaterialDesign.h"

class FontLoader {
public:
	static void LoadFonts() {
		ImGuiIO& io = ImGui::GetIO();
		const char* mainFont = "fonts/ProggyClean.ttf"; // "fonts/Roboto-Regular.ttf";
		const char* iconFont = "fonts/fa-solid-900.ttf";
		const char* materialIconFont = "fonts/MaterialIcons-Regular.ttf";

		io.Fonts->AddFontFromFileTTF(mainFont, 13.0f);

		LOG("Font with path '", mainFont, "' loaded successfully.");

		static const ImWchar icons_ranges[] = { ICON_MIN_FA, ICON_MAX_16_FA, 0 };
		ImFontConfig cfg;
		cfg.MergeMode = true;
		cfg.PixelSnapH = true;
		cfg.GlyphMinAdvanceX = 13.0f;
		cfg.GlyphOffset.y = 1.0f;

		io.Fonts->AddFontFromFileTTF(iconFont, 13.0f, &cfg, icons_ranges);

		static const ImWchar mdRange[] = { ICON_MIN_MD, ICON_MAX_16_MD, 0 };

		ImFontConfig mdCfg;
		mdCfg.MergeMode = true;
		mdCfg.PixelSnapH = true;
		mdCfg.GlyphMinAdvanceX = 13.0f;
		mdCfg.GlyphOffset.y = 3.0f;

		io.Fonts->AddFontFromFileTTF(materialIconFont, 13.0f, &mdCfg, mdRange);

		LOG("Icons with path '", iconFont, "' loaded successfully.");
		LOG("Icons with path '", materialIconFont, "' loaded successfully.");
	}
};