#include "ThemeWindow.h"
#include "WindowRegistry.h"

#include <imgui.h>
#include <glad/glad.h>
#include <SDL3/SDL_version.h>
#include <glm/glm.hpp>
#include <Modules/Engine.h>

#include <algorithm>
#include <cmath>

namespace Editor
{
    namespace
    {
        struct Palette
        {
            ImVec4 text, textDim, bg, bgChild, title, header, accent1, accent2, alt1, alt2;
        };

        inline ImVec4 Rgb(float r, float g, float b) { return ImVec4(r, g, b, 1.0f); }

        const char* const kPresetNames[] = {
            "Cryolamp", "Ocean", "Catppuccin Mocha", "Pastel", "Graphite", "Forest", "Amethyst", "Maroon", "Paper"
        };

        const char* const kColorNames[] = {
            "Cyan", "Red", "Yellow", "Orange", "Lime", "Aqua", "Magenta", "Purple"
        };

        const char* const kShapeNames[] = {
            "Square", "Soft", "Round", "Diamond"
        };

        const Palette kPalettes[] = {
            { Rgb(1.000f, 1.000f, 1.000f), Rgb(0.357f, 0.482f, 0.549f), Rgb(0.110f, 0.149f, 0.169f), Rgb(0.090f, 0.122f, 0.141f), Rgb(0.078f, 0.102f, 0.122f),
              Rgb(0.184f, 0.247f, 0.286f), Rgb(0.000f, 0.490f, 1.000f), Rgb(0.000f, 0.412f, 0.824f), Rgb(0.302f, 0.408f, 0.475f), Rgb(0.251f, 0.337f, 0.392f) },
            { Rgb(0.803f, 0.815f, 0.878f), Rgb(0.576f, 0.584f, 0.654f), Rgb(0.117f, 0.117f, 0.172f), Rgb(0.109f, 0.109f, 0.156f), Rgb(0.067f, 0.067f, 0.106f),
              Rgb(0.200f, 0.207f, 0.286f), Rgb(0.796f, 0.698f, 0.972f), Rgb(0.650f, 0.550f, 0.900f), Rgb(0.247f, 0.254f, 0.337f), Rgb(0.290f, 0.301f, 0.388f) },
            { Rgb(0.900f, 0.930f, 0.950f), Rgb(0.600f, 0.650f, 0.700f), Rgb(0.120f, 0.130f, 0.150f), Rgb(0.100f, 0.100f, 0.120f), Rgb(0.080f, 0.090f, 0.110f),
              Rgb(0.220f, 0.270f, 0.380f), Rgb(0.460f, 0.550f, 0.750f), Rgb(0.380f, 0.470f, 0.660f), Rgb(0.280f, 0.320f, 0.420f), Rgb(0.320f, 0.380f, 0.500f) },
            { Rgb(0.690f, 0.690f, 0.690f), Rgb(0.450f, 0.450f, 0.450f), Rgb(0.180f, 0.180f, 0.180f), Rgb(0.150f, 0.150f, 0.150f), Rgb(0.120f, 0.120f, 0.120f),
              Rgb(0.220f, 0.220f, 0.220f), Rgb(0.490f, 0.490f, 0.490f), Rgb(0.620f, 0.620f, 0.620f), Rgb(0.290f, 0.290f, 0.290f), Rgb(0.390f, 0.390f, 0.390f) },
            { Rgb(0.850f, 0.900f, 0.850f), Rgb(0.500f, 0.550f, 0.500f), Rgb(0.060f, 0.090f, 0.060f), Rgb(0.080f, 0.110f, 0.080f), Rgb(0.050f, 0.080f, 0.050f),
              Rgb(0.150f, 0.270f, 0.150f), Rgb(0.300f, 0.600f, 0.300f), Rgb(0.220f, 0.480f, 0.220f), Rgb(0.250f, 0.380f, 0.250f), Rgb(0.320f, 0.480f, 0.320f) },
            { Rgb(0.950f, 0.930f, 1.000f), Rgb(0.550f, 0.500f, 0.620f), Rgb(0.090f, 0.070f, 0.120f), Rgb(0.070f, 0.050f, 0.100f), Rgb(0.200f, 0.110f, 0.300f),
              Rgb(0.250f, 0.170f, 0.380f), Rgb(0.600f, 0.260f, 0.980f), Rgb(0.490f, 0.150f, 0.850f), Rgb(0.350f, 0.240f, 0.520f), Rgb(0.420f, 0.300f, 0.620f) },
            { Rgb(0.920f, 0.900f, 0.900f), Rgb(0.600f, 0.550f, 0.550f), Rgb(0.090f, 0.040f, 0.040f), Rgb(0.070f, 0.030f, 0.030f), Rgb(0.280f, 0.080f, 0.080f),
              Rgb(0.350f, 0.120f, 0.120f), Rgb(0.800f, 0.280f, 0.280f), Rgb(0.650f, 0.180f, 0.180f), Rgb(0.450f, 0.180f, 0.180f), Rgb(0.550f, 0.240f, 0.240f) },
            { Rgb(0.100f, 0.110f, 0.130f), Rgb(0.500f, 0.520f, 0.550f), Rgb(0.940f, 0.940f, 0.950f), Rgb(0.900f, 0.900f, 0.920f), Rgb(0.820f, 0.830f, 0.860f),
              Rgb(0.820f, 0.840f, 0.880f), Rgb(0.260f, 0.550f, 0.950f), Rgb(0.180f, 0.450f, 0.850f), Rgb(0.740f, 0.770f, 0.840f), Rgb(0.660f, 0.700f, 0.800f) },
        };

        static_assert(IM_ARRAYSIZE(kPresetNames) == IM_ARRAYSIZE(kPalettes) + 1, "Preset names and palettes are out of sync");

        void ApplyMetrics(int compact01, int border01, int shape0123)
        {
            const bool rounded = shape0123 == 2;

            ImGuiStyle& style = ImGui::GetStyle();

            const float _8 = compact01 ? 4 : 8;
            const float _4 = compact01 ? 2 : 4;
            const float _2 = compact01 ? 0.5 : 1;

            style.Alpha = 1.0f;
            style.DisabledAlpha = 0.3f;

            style.WindowPadding = ImVec2(4, _8);
            style.FramePadding = ImVec2(4, _4);
            style.ItemSpacing = ImVec2(_8, _2 + _2);
            style.ItemInnerSpacing = ImVec2(4, 4);
            style.IndentSpacing = 16;
            style.ScrollbarSize = compact01 ? 12 : 18;
            style.GrabMinSize = compact01 ? 16 : 20;

            style.WindowBorderSize = border01;
            style.ChildBorderSize = border01;
            style.PopupBorderSize = border01;
            style.FrameBorderSize = 0;

            style.WindowRounding = 4;
            style.ChildRounding = 6;
            style.FrameRounding = shape0123 == 0 ? 0 : shape0123 == 1 ? 4 : 12;
            style.PopupRounding = 4;
            style.ScrollbarRounding = rounded * 8 + 4;
            style.GrabRounding = style.FrameRounding;

            style.TabBorderSize = 0;
            style.TabBarBorderSize = 2;
            style.TabBarOverlineSize = 2;
            style.TabCloseButtonMinWidthSelected = -1;
            style.TabCloseButtonMinWidthUnselected = -1;
            style.TabRounding = rounded;

            style.CellPadding = ImVec2(8.0f, 4.0f);

            style.WindowTitleAlign = ImVec2(0.5f, 0.5f);
            style.WindowMenuButtonPosition = ImGuiDir_Right;

            style.ColorButtonPosition = ImGuiDir_Right;
            style.ButtonTextAlign = ImVec2(0.5f, 0.5f);
            style.SelectableTextAlign = ImVec2(0.5f, 0.5f);
            style.SeparatorTextAlign.x = 1.00f;
            style.SeparatorTextBorderSize = 1;
            style.SeparatorTextPadding = ImVec2(0, 0);

            style.WindowMinSize = ImVec2(32.0f, 16.0f);
            style.ColumnsMinSpacing = 6.0f;

            style.CircleTessellationMaxError = shape0123 == 3 ? 4.00f : 0.30f;
        }

        void ApplyPalette(const Engine::EditorSettings& cfg)
        {
            Palette p = kPalettes[cfg.themePreset - 1];

            auto adjust = [&](ImVec4 c) {
                float h, s, v;
                ImGui::ColorConvertRGBtoHSV(c.x, c.y, c.z, h, s, v);
                h = std::fmod(h + cfg.themeHueShift, 1.0f);
                s = std::clamp(s * cfg.themeSaturation, 0.0f, 1.0f);
                ImGui::ColorConvertHSVtoRGB(h, s, v, c.x, c.y, c.z);
                return c;
                };

            p.text = adjust(p.text);
            p.textDim = adjust(p.textDim);
            p.bg = adjust(p.bg);
            p.bgChild = adjust(p.bgChild);
            p.title = adjust(p.title);
            p.header = adjust(p.header);
            p.accent1 = adjust(p.accent1);
            p.accent2 = adjust(p.accent2);
            p.alt1 = adjust(p.alt1);
            p.alt2 = adjust(p.alt2);

            if (cfg.themeCustomAccent)
            {
                p.accent1 = ImVec4(cfg.themeAccentR, cfg.themeAccentG, cfg.themeAccentB, 1.0f);
                p.accent2 = ImVec4(cfg.themeAccentR * 0.8f, cfg.themeAccentG * 0.8f, cfg.themeAccentB * 0.8f, 1.0f);
            }

            auto fade = [&](ImVec4 c) { c.w *= cfg.themeTransparency; return c; };
            auto alpha = [](ImVec4 c, float a) { c.w = a; return c; };

            const ImVec4 clear(0.0f, 0.0f, 0.0f, 0.0f);
            const ImVec4 bg = fade(p.bg);
            const ImVec4 child = fade(p.bgChild);
            const ImVec4 title = fade(p.title);
            const ImVec4 header = fade(p.header);

            ImVec4* col = ImGui::GetStyle().Colors;

            col[ImGuiCol_Text] = p.text;
            col[ImGuiCol_TextDisabled] = p.textDim;
            col[ImGuiCol_WindowBg] = bg;
            col[ImGuiCol_ChildBg] = child;
            col[ImGuiCol_PopupBg] = p.bgChild;
            col[ImGuiCol_Border] = p.title;
            col[ImGuiCol_BorderShadow] = clear;
            col[ImGuiCol_FrameBg] = header;
            col[ImGuiCol_FrameBgHovered] = p.alt1;
            col[ImGuiCol_FrameBgActive] = p.alt2;
            col[ImGuiCol_TitleBg] = header;
            col[ImGuiCol_TitleBgActive] = title;
            col[ImGuiCol_TitleBgCollapsed] = header;
            col[ImGuiCol_MenuBarBg] = child;
            col[ImGuiCol_ScrollbarBg] = title;
            col[ImGuiCol_ScrollbarGrab] = p.header;
            col[ImGuiCol_ScrollbarGrabHovered] = p.alt1;
            col[ImGuiCol_ScrollbarGrabActive] = p.alt2;
            col[ImGuiCol_CheckMark] = p.accent1;
            col[ImGuiCol_SliderGrab] = p.accent1;
            col[ImGuiCol_SliderGrabActive] = p.accent2;
            col[ImGuiCol_Button] = header;
            col[ImGuiCol_ButtonHovered] = p.accent1;
            col[ImGuiCol_ButtonActive] = p.accent2;
            col[ImGuiCol_Header] = header;
            col[ImGuiCol_HeaderHovered] = p.accent1;
            col[ImGuiCol_HeaderActive] = p.accent2;
            col[ImGuiCol_Separator] = p.header;
            col[ImGuiCol_SeparatorHovered] = p.accent1;
            col[ImGuiCol_SeparatorActive] = p.accent2;
            col[ImGuiCol_ResizeGrip] = p.header;
            col[ImGuiCol_ResizeGripHovered] = p.accent1;
            col[ImGuiCol_ResizeGripActive] = p.accent2;
            col[ImGuiCol_TabHovered] = p.accent1;
            col[ImGuiCol_Tab] = child;
            col[ImGuiCol_TabSelected] = header;
            col[ImGuiCol_TabSelectedOverline] = p.accent1;
            col[ImGuiCol_TabDimmed] = child;
            col[ImGuiCol_TabDimmedSelected] = bg;
            col[ImGuiCol_TabDimmedSelectedOverline] = p.alt1;
            col[ImGuiCol_DockingPreview] = alpha(p.accent1, 0.5f);
            col[ImGuiCol_DockingEmptyBg] = bg;
            col[ImGuiCol_PlotLines] = p.textDim;
            col[ImGuiCol_PlotLinesHovered] = p.accent1;
            col[ImGuiCol_PlotHistogram] = p.textDim;
            col[ImGuiCol_PlotHistogramHovered] = p.accent1;
            col[ImGuiCol_TableHeaderBg] = child;
            col[ImGuiCol_TableBorderStrong] = p.title;
            col[ImGuiCol_TableBorderLight] = p.header;
            col[ImGuiCol_TableRowBg] = clear;
            col[ImGuiCol_TableRowBgAlt] = alpha(p.text, 0.05f);
            col[ImGuiCol_TextLink] = p.accent1;
            col[ImGuiCol_TextSelectedBg] = alpha(p.accent1, 0.35f);
            col[ImGuiCol_DragDropTarget] = p.accent1;
            col[ImGuiCol_NavCursor] = p.accent1;
            col[ImGuiCol_NavWindowingHighlight] = p.accent1;
            col[ImGuiCol_NavWindowingDimBg] = ImVec4(0.0f, 0.0f, 0.0f, 0.5f);
            col[ImGuiCol_ModalWindowDimBg] = ImVec4(0.0f, 0.0f, 0.0f, 0.5f);
        }
    }

    using ThemeWindow = Editor::ThemeWindow;
    using EngineClass = Engine::Engine;

    ThemeWindow::ThemeWindow() { this->name = "Theme"; }

    void ThemeWindow::DrawWindow()
    {
        if (!showWindow) return;

        if (ImGui::Begin("Theme Window"))
        {
            CreateTheme();
        }
        ImGui::End();
    }

    void ThemeWindow::LoadTheme()
    {
        auto& cfg = EngineClass::Get().editorSettings;
        cfg.themePreset = std::clamp(cfg.themePreset, 0, IM_ARRAYSIZE(kPresetNames) - 1);
        cfg.themeHue = std::clamp(cfg.themeHue, 0, 7);
        cfg.themeAlt = std::clamp(cfg.themeAlt, 0, 7);
        cfg.themeNav = std::clamp(cfg.themeNav, 0, 7);
        cfg.themeShape = std::clamp(cfg.themeShape, 0, 3);
        cfg.themeHueShift = std::clamp(cfg.themeHueShift, 0.0f, 1.0f);
        cfg.themeSaturation = std::clamp(cfg.themeSaturation, 0.0f, 2.0f);
        cfg.themeTransparency = std::clamp(cfg.themeTransparency, 0.3f, 1.0f);

        ApplyTheme();
    }

    void ThemeWindow::ApplyTheme()
    {
        const auto& cfg = EngineClass::Get().editorSettings;

        if (cfg.themePreset <= 0)
        {
            igThemeV3(cfg.themeHue, cfg.themeAlt, cfg.themeNav, cfg.themeLight, cfg.themeCompact, cfg.themeBorder, cfg.themeShape);
        }
        else
        {
            ApplyMetrics(cfg.themeCompact, cfg.themeBorder, cfg.themeShape);
            ApplyPalette(cfg);
        }
    }

    void ThemeWindow::ResetDefaults()
    {
        auto& cfg = EngineClass::Get().editorSettings;
        const Engine::EditorSettings defaults;

        cfg.themePreset = defaults.themePreset;
        cfg.themeHue = defaults.themeHue;
        cfg.themeAlt = defaults.themeAlt;
        cfg.themeNav = defaults.themeNav;
        cfg.themeLight = defaults.themeLight;
        cfg.themeCompact = defaults.themeCompact;
        cfg.themeBorder = defaults.themeBorder;
        cfg.themeShape = defaults.themeShape;
        cfg.themeHueShift = defaults.themeHueShift;
        cfg.themeSaturation = defaults.themeSaturation;
        cfg.themeTransparency = defaults.themeTransparency;
        cfg.themeCustomAccent = defaults.themeCustomAccent;
        cfg.themeAccentR = defaults.themeAccentR;
        cfg.themeAccentG = defaults.themeAccentG;
        cfg.themeAccentB = defaults.themeAccentB;
    }

    void ThemeWindow::CreateTheme()
    {
        auto& cfg = EngineClass::Get().editorSettings;

        bool changed = false;

        changed |= ImGui::Combo("Preset", &cfg.themePreset, kPresetNames, IM_ARRAYSIZE(kPresetNames));

        ImGui::SeparatorText("Colors");

        if (cfg.themePreset == 0)
        {
            changed |= ImGui::Combo("Hue", &cfg.themeHue, kColorNames, IM_ARRAYSIZE(kColorNames));
            changed |= ImGui::Combo("Alt", &cfg.themeAlt, kColorNames, IM_ARRAYSIZE(kColorNames));
            changed |= ImGui::Combo("Nav", &cfg.themeNav, kColorNames, IM_ARRAYSIZE(kColorNames));
            changed |= ImGui::Checkbox("Light", &cfg.themeLight);
        }
        else
        {
            changed |= ImGui::SliderFloat("Hue shift", &cfg.themeHueShift, 0.0f, 1.0f);
            changed |= ImGui::SliderFloat("Saturation", &cfg.themeSaturation, 0.0f, 2.0f);
            changed |= ImGui::SliderFloat("Transparency", &cfg.themeTransparency, 0.3f, 1.0f);

            changed |= ImGui::Checkbox("Custom accent", &cfg.themeCustomAccent);

            ImGui::BeginDisabled(!cfg.themeCustomAccent);
            float accent[3] = { cfg.themeAccentR, cfg.themeAccentG, cfg.themeAccentB };
            if (ImGui::ColorEdit3("Accent", accent))
            {
                cfg.themeAccentR = accent[0];
                cfg.themeAccentG = accent[1];
                cfg.themeAccentB = accent[2];
                changed = true;
            }
            ImGui::EndDisabled();
        }

        ImGui::SeparatorText("Layout");

        changed |= ImGui::Combo("Shape", &cfg.themeShape, kShapeNames, IM_ARRAYSIZE(kShapeNames));
        changed |= ImGui::Checkbox("Compact", &cfg.themeCompact);
        changed |= ImGui::Checkbox("Borders", &cfg.themeBorder);

        ImGui::Spacing();

        if (ImGui::Button("Reset to default"))
        {
            ResetDefaults();
            changed = true;
        }

        if (changed)
        {
            ApplyTheme();
            dirty = true;
        }

        if (dirty && !ImGui::IsAnyItemActive())
        {
            EngineClass::Get().SaveEditorSettings();
            dirty = false;
        }
    }

    int ThemeWindow::igThemeV3(int hue07, int alt07, int nav07, int lit01, int compact01, int border01, int shape0123)
    {
        ApplyMetrics(compact01, border01, shape0123);

        ImGuiStyle& style = ImGui::GetStyle();

        auto dim = [&](ImVec4 hi) {
            float h, s, v; ImGui::ColorConvertRGBtoHSV(hi.x, hi.y, hi.z, h, s, v);
            ImVec4 dim = ImColor::HSV(h, s, lit01 ? v * 0.65 : v * 0.65, hi.w).Value;
            if (hi.z > hi.x && hi.z > hi.y) return ImVec4(dim.x, dim.y, hi.z, dim.w);
            return dim;
            };

        const ImVec4 cyan = ImVec4(000 / 255.f, 192 / 255.f, 255 / 255.f, 1.00f);
        const ImVec4 red = ImVec4(230 / 255.f, 000 / 255.f, 000 / 255.f, 1.00f);
        const ImVec4 yellow = ImVec4(240 / 255.f, 210 / 255.f, 000 / 255.f, 1.00f);
        const ImVec4 orange = ImVec4(255 / 255.f, 144 / 255.f, 000 / 255.f, 1.00f);
        const ImVec4 lime = ImVec4(192 / 255.f, 255 / 255.f, 000 / 255.f, 1.00f);
        const ImVec4 aqua = ImVec4(000 / 255.f, 255 / 255.f, 192 / 255.f, 1.00f);
        const ImVec4 magenta = ImVec4(255 / 255.f, 000 / 255.f, 88 / 255.f, 1.00f);
        const ImVec4 purple = ImVec4(192 / 255.f, 000 / 255.f, 255 / 255.f, 1.00f);

        ImVec4 alt = cyan;
        /**/ if (alt07 == 0 || alt07 == 'C') alt = cyan;
        else if (alt07 == 1 || alt07 == 'R') alt = red;
        else if (alt07 == 2 || alt07 == 'Y') alt = yellow;
        else if (alt07 == 3 || alt07 == 'O') alt = orange;
        else if (alt07 == 4 || alt07 == 'L') alt = lime;
        else if (alt07 == 5 || alt07 == 'A') alt = aqua;
        else if (alt07 == 6 || alt07 == 'M') alt = magenta;
        else if (alt07 == 7 || alt07 == 'P') alt = purple;
        if (lit01) alt = dim(alt);

        ImVec4 hi = cyan, lo = dim(cyan);
        /**/ if (hue07 == 0 || hue07 == 'C') lo = dim(hi = cyan);
        else if (hue07 == 1 || hue07 == 'R') lo = dim(hi = red);
        else if (hue07 == 2 || hue07 == 'Y') lo = dim(hi = yellow);
        else if (hue07 == 3 || hue07 == 'O') lo = dim(hi = orange);
        else if (hue07 == 4 || hue07 == 'L') lo = dim(hi = lime);
        else if (hue07 == 5 || hue07 == 'A') lo = dim(hi = aqua);
        else if (hue07 == 6 || hue07 == 'M') lo = dim(hi = magenta);
        else if (hue07 == 7 || hue07 == 'P') lo = dim(hi = purple);

        ImVec4 nav = orange;
        /**/ if (nav07 == 0 || nav07 == 'C') nav = cyan;
        else if (nav07 == 1 || nav07 == 'R') nav = red;
        else if (nav07 == 2 || nav07 == 'Y') nav = yellow;
        else if (nav07 == 3 || nav07 == 'O') nav = orange;
        else if (nav07 == 4 || nav07 == 'L') nav = lime;
        else if (nav07 == 5 || nav07 == 'A') nav = aqua;
        else if (nav07 == 6 || nav07 == 'M') nav = magenta;
        else if (nav07 == 7 || nav07 == 'P') nav = purple;
        if (lit01) nav = dim(nav);

        const ImVec4
            link = ImVec4(0.26f, 0.59f, 0.98f, 1.00f),
            grey0 = ImVec4(0.04f, 0.05f, 0.07f, 1.00f),
            grey1 = ImVec4(0.08f, 0.09f, 0.11f, 1.00f),
            grey2 = ImVec4(0.10f, 0.11f, 0.13f, 1.00f),
            grey3 = ImVec4(0.12f, 0.13f, 0.15f, 1.00f),
            grey4 = ImVec4(0.16f, 0.17f, 0.19f, 1.00f),
            grey5 = ImVec4(0.18f, 0.19f, 0.21f, 1.00f);

#define Luma(v,a) ImVec4((v)/100.f,(v)/100.f,(v)/100.f,(a)/100.f)

        style.Colors[ImGuiCol_Text] = Luma(100, 100);
        style.Colors[ImGuiCol_TextDisabled] = Luma(39, 100);
        style.Colors[ImGuiCol_WindowBg] = grey1;
        style.Colors[ImGuiCol_ChildBg] = ImVec4(0.09f, 0.10f, 0.12f, 1.00f);
        style.Colors[ImGuiCol_PopupBg] = grey1;
        style.Colors[ImGuiCol_Border] = grey4;
        style.Colors[ImGuiCol_BorderShadow] = grey1;
        style.Colors[ImGuiCol_FrameBg] = ImVec4(0.11f, 0.13f, 0.15f, 1.00f);
        style.Colors[ImGuiCol_FrameBgHovered] = grey4;
        style.Colors[ImGuiCol_FrameBgActive] = grey4;
        style.Colors[ImGuiCol_TitleBg] = grey0;
        style.Colors[ImGuiCol_TitleBgActive] = grey0;
        style.Colors[ImGuiCol_TitleBgCollapsed] = grey1;
        style.Colors[ImGuiCol_MenuBarBg] = grey2;
        style.Colors[ImGuiCol_ScrollbarBg] = grey0;
        style.Colors[ImGuiCol_ScrollbarGrab] = grey3;
        style.Colors[ImGuiCol_ScrollbarGrabHovered] = lo;
        style.Colors[ImGuiCol_ScrollbarGrabActive] = hi;
        style.Colors[ImGuiCol_CheckMark] = alt;
        style.Colors[ImGuiCol_SliderGrab] = lo;
        style.Colors[ImGuiCol_SliderGrabActive] = hi;
        style.Colors[ImGuiCol_Button] = ImVec4(0.10f, 0.11f, 0.14f, 1.00f);
        style.Colors[ImGuiCol_ButtonHovered] = lo;
        style.Colors[ImGuiCol_ButtonActive] = grey5;
        style.Colors[ImGuiCol_Header] = ImVec4(alt.x, alt.y, alt.z, 0.35f);
        style.Colors[ImGuiCol_HeaderHovered] = lo;
        style.Colors[ImGuiCol_HeaderActive] = hi;
        style.Colors[ImGuiCol_Separator] = ImVec4(0.13f, 0.15f, 0.19f, 1.00f);
        style.Colors[ImGuiCol_SeparatorHovered] = lo;
        style.Colors[ImGuiCol_SeparatorActive] = hi;
        style.Colors[ImGuiCol_ResizeGrip] = Luma(15, 100);
        style.Colors[ImGuiCol_ResizeGripHovered] = lo;
        style.Colors[ImGuiCol_ResizeGripActive] = hi;
        style.Colors[ImGuiCol_TabHovered] = grey3;
        style.Colors[ImGuiCol_Tab] = grey1;
        style.Colors[ImGuiCol_TabSelected] = grey3;
        style.Colors[ImGuiCol_TabSelectedOverline] = hi;
        style.Colors[ImGuiCol_TabDimmed] = grey1;
        style.Colors[ImGuiCol_TabDimmedSelected] = grey1;
        style.Colors[ImGuiCol_TabDimmedSelectedOverline] = lo;
        style.Colors[ImGuiCol_DockingPreview] = grey1;
        style.Colors[ImGuiCol_DockingEmptyBg] = Luma(20, 100);
        style.Colors[ImGuiCol_PlotLines] = grey5;
        style.Colors[ImGuiCol_PlotLinesHovered] = lo;
        style.Colors[ImGuiCol_PlotHistogram] = grey5;
        style.Colors[ImGuiCol_PlotHistogramHovered] = lo;
        style.Colors[ImGuiCol_TableHeaderBg] = grey0;
        style.Colors[ImGuiCol_TableBorderStrong] = grey0;
        style.Colors[ImGuiCol_TableBorderLight] = grey0;
        style.Colors[ImGuiCol_TableRowBg] = grey3;
        style.Colors[ImGuiCol_TableRowBgAlt] = grey2;
        style.Colors[ImGuiCol_TextLink] = link;
        style.Colors[ImGuiCol_TextSelectedBg] = Luma(39, 100);
        style.Colors[ImGuiCol_DragDropTarget] = nav;
        style.Colors[ImGuiCol_NavCursor] = nav;
        style.Colors[ImGuiCol_NavWindowingHighlight] = lo;
        style.Colors[ImGuiCol_NavWindowingDimBg] = Luma(0, 63);
        style.Colors[ImGuiCol_ModalWindowDimBg] = Luma(0, 63);

        if (lit01) {
            for (int i = 0; i < ImGuiCol_COUNT; i++) {
                float H, S, V;
                ImVec4& col = style.Colors[i];
                ImGui::ColorConvertRGBtoHSV(col.x, col.y, col.z, H, S, V);
                if (S < 0.5) V = 1.0 - V, S *= 0.15;
                ImGui::ColorConvertHSVtoRGB(H, S, V, col.x, col.y, col.z);
            }
        }

#undef Luma
        return 0;
    }

    namespace
    {
        bool registered = Editor::WindowRegistry::Register([]() -> std::unique_ptr<Editor::WindowsManager> { return std::make_unique<Editor::ThemeWindow>(); });
    }
}