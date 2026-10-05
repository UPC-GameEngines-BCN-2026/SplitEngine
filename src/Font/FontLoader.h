#include <imgui.h>
#include "IconsFontAwesome6.h"

class FontLoader {
public:
	static void LoadFonts() {
		ImGuiIO& io = ImGui::GetIO();

		io.Fonts->AddFontFromFileTTF("fonts/ProggyClean.ttf", 13.0f); // default imgui font
		//io.Fonts->AddFontFromFileTTF("fonts/Roboto-Regular.ttf", 13.0f); // alternative font

		static const ImWchar icons_ranges[] = { ICON_MIN_FA, ICON_MAX_16_FA, 0 };
		ImFontConfig cfg;
		cfg.MergeMode = true;
		cfg.PixelSnapH = true;
		cfg.GlyphMinAdvanceX = 13.0f;

		io.Fonts->AddFontFromFileTTF("fonts/fa-solid-900.ttf", 13.0f, &cfg, icons_ranges);
	}
};