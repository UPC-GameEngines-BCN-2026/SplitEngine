#include <imgui.h>
#include "IconsFontAwesome6.h"

class FontLoader {
public:
	static void LoadFonts() {
		ImGuiIO& io = ImGui::GetIO();
		const char* mainFont = "fonts/ProggyClean.ttf"; // "fonts/Roboto-Regular.ttf";
		const char* iconFont = "fonts/fa-solid-900.ttf";

		io.Fonts->AddFontFromFileTTF(mainFont, 13.0f);

		LOG("Font with path '", mainFont, "' loaded successfully.");

		static const ImWchar icons_ranges[] = { ICON_MIN_FA, ICON_MAX_16_FA, 0 };
		ImFontConfig cfg;
		cfg.MergeMode = true;
		cfg.PixelSnapH = true;
		cfg.GlyphMinAdvanceX = 13.0f;

		io.Fonts->AddFontFromFileTTF(iconFont, 13.0f, &cfg, icons_ranges);

		LOG("Icons with path '", iconFont, "' loaded successfully.");
	}
};