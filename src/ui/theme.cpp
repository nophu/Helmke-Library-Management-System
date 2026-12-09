#include "ui/theme.h"

#include <cfloat>
#include <cstdio>
#include <fstream>
#include <string>

#include <GLFW/glfw3.h>

#ifdef _WIN32
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>
#include <dwmapi.h>
#endif

namespace theme {
    namespace {
        ImFont *g_body = nullptr;
        ImFont *g_bold = nullptr;
        ImFont *g_title = nullptr;
        float g_scale = 1.0f;

        constexpr float kBodySize = 15.0f;
        constexpr float kTitleSize = 21.0f;

        ImVec4 rgb(const int r, const int g, const int b, const float a = 1.0f) {
            return ImVec4(r / 255.0f, g / 255.0f, b / 255.0f, a);
        }

        ImVec4 white(const float a) {
            return ImVec4(1.0f, 1.0f, 1.0f, a);
        }

        bool fileExists(const std::string &path) {
            return std::ifstream(path).good();
        }

        std::string findFontDirectory() {
            const char *candidates[] = {"assets/fonts/", "../assets/fonts/", "../../assets/fonts/"};
            for (const char *candidate : candidates) {
                if (fileExists(std::string(candidate) + "Inter-Regular.ttf")) return candidate;
            }
            return {};
        }

        const ImWchar *glyphRanges() {
            static const ImWchar ranges[] = {
                0x0020, 0x024F,
                0x2000, 0x206F,
                0x20AC, 0x20AC,
                0x2190, 0x21FF,
                0x2260, 0x2265,
                0,
            };
            return ranges;
        }

        ImFont *addFont(const std::string &path, const float size) {
            ImFontConfig config;
            config.OversampleH = 3;
            config.OversampleV = 2;
            config.PixelSnapH = false;
            return ImGui::GetIO().Fonts->AddFontFromFileTTF(path.c_str(), size, &config, glyphRanges());
        }

        bool tintedButton(const char *label, const ImVec2 &size, const ImVec4 &base, const ImVec4 &hovered,
                          const ImVec4 &active, const ImVec4 &text) {
            ImGui::PushStyleColor(ImGuiCol_Button, base);
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, hovered);
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, active);
            ImGui::PushStyleColor(ImGuiCol_Text, text);
            ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0, 0, 0, 0));
            const bool pressed = ImGui::Button(label, size);
            ImGui::PopStyleColor(5);
            return pressed;
        }
    }

    void setup(GLFWwindow *window) {
        float contentX = 1.0f;
        float contentY = 1.0f;
        glfwGetWindowContentScale(window, &contentX, &contentY);
        float content = contentX > contentY ? contentX : contentY;
        if (content < 0.5f) content = 1.0f;

        int windowWidth = 0;
        int windowHeight = 0;
        int framebufferWidth = 0;
        int framebufferHeight = 0;
        glfwGetWindowSize(window, &windowWidth, &windowHeight);
        glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);
        float pixelRatio = windowWidth > 0 ? static_cast<float>(framebufferWidth) / static_cast<float>(windowWidth) : 1.0f;
        if (pixelRatio < 0.5f) pixelRatio = 1.0f;

        loadFonts(content, pixelRatio);
        apply(content / pixelRatio);
    }

    float scaled(const float value) {
        return value * g_scale;
    }

    ImVec4 windowBackground() { return rgb(38, 38, 40); }
    ImVec4 accent() { return rgb(10, 132, 255); }
    ImVec4 selection() { return rgb(0, 92, 208); }
    ImVec4 secondaryText() { return rgb(235, 235, 245, 0.55f); }
    ImVec4 danger() { return rgb(255, 69, 58); }
    ImVec4 success() { return rgb(48, 209, 88); }
    ImVec4 warning() { return rgb(255, 159, 10); }

    void apply(const float scale) {
        g_scale = scale;
        ImGuiStyle &style = ImGui::GetStyle();
        style = ImGuiStyle();

        style.WindowPadding = ImVec2(14, 14);
        style.FramePadding = ImVec2(10, 6);
        style.CellPadding = ImVec2(8, 6);
        style.ItemSpacing = ImVec2(10, 8);
        style.ItemInnerSpacing = ImVec2(8, 6);
        style.IndentSpacing = 18;
        style.ScrollbarSize = 10;
        style.GrabMinSize = 12;

        style.WindowBorderSize = 1;
        style.ChildBorderSize = 1;
        style.PopupBorderSize = 1;
        style.FrameBorderSize = 1;
        style.TabBorderSize = 0;
        style.SeparatorTextBorderSize = 1;

        style.WindowRounding = 10;
        style.ChildRounding = 10;
        style.FrameRounding = 6;
        style.PopupRounding = 8;
        style.ScrollbarRounding = 8;
        style.GrabRounding = 6;
        style.TabRounding = 6;

        style.WindowTitleAlign = ImVec2(0.5f, 0.5f);
        style.WindowMenuButtonPosition = ImGuiDir_None;
        style.SelectableTextAlign = ImVec2(0.0f, 0.5f);
        style.DisabledAlpha = 0.4f;
        style.AntiAliasedLines = true;
        style.AntiAliasedFill = true;

        style.ScaleAllSizes(scale);

        ImVec4 *c = style.Colors;
        const ImVec4 text = white(0.88f);
        const ImVec4 control = rgb(58, 58, 60);
        const ImVec4 controlHovered = rgb(72, 72, 74);
        const ImVec4 controlActive = rgb(84, 84, 86);
        const ImVec4 field = rgb(30, 30, 32);
        const ImVec4 hairline = white(0.10f);

        c[ImGuiCol_Text] = text;
        c[ImGuiCol_TextDisabled] = secondaryText();
        c[ImGuiCol_WindowBg] = windowBackground();
        c[ImGuiCol_ChildBg] = rgb(30, 30, 32);
        c[ImGuiCol_PopupBg] = rgb(44, 44, 46);
        c[ImGuiCol_Border] = hairline;
        c[ImGuiCol_BorderShadow] = ImVec4(0, 0, 0, 0);

        c[ImGuiCol_FrameBg] = field;
        c[ImGuiCol_FrameBgHovered] = rgb(36, 36, 38);
        c[ImGuiCol_FrameBgActive] = rgb(40, 40, 42);

        c[ImGuiCol_TitleBg] = rgb(44, 44, 46);
        c[ImGuiCol_TitleBgActive] = rgb(44, 44, 46);
        c[ImGuiCol_TitleBgCollapsed] = rgb(44, 44, 46);
        c[ImGuiCol_MenuBarBg] = rgb(46, 46, 48);

        c[ImGuiCol_ScrollbarBg] = ImVec4(0, 0, 0, 0);
        c[ImGuiCol_ScrollbarGrab] = white(0.22f);
        c[ImGuiCol_ScrollbarGrabHovered] = white(0.32f);
        c[ImGuiCol_ScrollbarGrabActive] = white(0.42f);

        c[ImGuiCol_CheckMark] = accent();
        c[ImGuiCol_SliderGrab] = accent();
        c[ImGuiCol_SliderGrabActive] = rgb(64, 156, 255);

        c[ImGuiCol_Button] = control;
        c[ImGuiCol_ButtonHovered] = controlHovered;
        c[ImGuiCol_ButtonActive] = controlActive;

        c[ImGuiCol_Header] = selection();
        c[ImGuiCol_HeaderHovered] = accent();
        c[ImGuiCol_HeaderActive] = rgb(0, 110, 230);

        c[ImGuiCol_Separator] = hairline;
        c[ImGuiCol_SeparatorHovered] = white(0.25f);
        c[ImGuiCol_SeparatorActive] = accent();

        c[ImGuiCol_ResizeGrip] = ImVec4(0, 0, 0, 0);
        c[ImGuiCol_ResizeGripHovered] = white(0.2f);
        c[ImGuiCol_ResizeGripActive] = accent();

        c[ImGuiCol_Tab] = control;
        c[ImGuiCol_TabHovered] = controlHovered;
        c[ImGuiCol_TabSelected] = controlActive;
        c[ImGuiCol_TabSelectedOverline] = accent();
        c[ImGuiCol_TabDimmed] = control;
        c[ImGuiCol_TabDimmedSelected] = controlHovered;
        c[ImGuiCol_TabDimmedSelectedOverline] = ImVec4(0, 0, 0, 0);

        c[ImGuiCol_TableHeaderBg] = rgb(44, 44, 46);
        c[ImGuiCol_TableBorderStrong] = hairline;
        c[ImGuiCol_TableBorderLight] = white(0.06f);
        c[ImGuiCol_TableRowBg] = ImVec4(0, 0, 0, 0);
        c[ImGuiCol_TableRowBgAlt] = white(0.03f);

        c[ImGuiCol_TextSelectedBg] = rgb(10, 132, 255, 0.45f);
        c[ImGuiCol_DragDropTarget] = accent();
        c[ImGuiCol_NavCursor] = accent();
        c[ImGuiCol_NavWindowingHighlight] = white(0.7f);
        c[ImGuiCol_NavWindowingDimBg] = rgb(0, 0, 0, 0.4f);
        c[ImGuiCol_ModalWindowDimBg] = rgb(0, 0, 0, 0.45f);
    }

    void loadFonts(const float scale, const float displayScale) {
        ImGuiIO &io = ImGui::GetIO();
        io.FontGlobalScale = 1.0f / displayScale;
        const std::string directory = findFontDirectory();

        if (directory.empty()) {
            std::fprintf(stderr, "Inter font not found in assets/fonts; using the built-in font.\n");
            ImFontConfig config;
            config.SizePixels = 13.0f * scale;
            g_body = io.Fonts->AddFontDefault(&config);
            g_bold = g_body;
            g_title = g_body;
            return;
        }

        g_body = addFont(directory + "Inter-Regular.ttf", kBodySize * scale);
        const std::string boldPath = directory + "Inter-SemiBold.ttf";
        const bool hasBold = fileExists(boldPath);
        g_bold = hasBold ? addFont(boldPath, kBodySize * scale) : g_body;
        g_title = hasBold ? addFont(boldPath, kTitleSize * scale) : g_body;
        io.FontDefault = g_body;
    }

    void useNativeDarkTitleBar(GLFWwindow *window) {
#ifdef _WIN32
        HWND hwnd = glfwGetWin32Window(window);
        if (!hwnd) return;

        const BOOL dark = TRUE;
        if (FAILED(DwmSetWindowAttribute(hwnd, 20, &dark, sizeof(dark)))) {
            DwmSetWindowAttribute(hwnd, 19, &dark, sizeof(dark));
        }

        const COLORREF caption = RGB(46, 46, 48);
        DwmSetWindowAttribute(hwnd, 35, &caption, sizeof(caption));
        const COLORREF border = RGB(46, 46, 48);
        DwmSetWindowAttribute(hwnd, 34, &border, sizeof(border));
#else
        (void)window;
#endif
    }

    ImFont *bodyFont() { return g_body ? g_body : ImGui::GetFont(); }
    ImFont *boldFont() { return g_bold ? g_bold : ImGui::GetFont(); }
    ImFont *titleFont() { return g_title ? g_title : ImGui::GetFont(); }

    bool primaryButton(const char *label, const ImVec2 &size) {
        return tintedButton(label, size, accent(), rgb(48, 151, 255), rgb(0, 110, 230), white(1.0f));
    }

    bool dangerButton(const char *label, const ImVec2 &size) {
        const ImGuiStyle &style = ImGui::GetStyle();
        return tintedButton(label, size, style.Colors[ImGuiCol_Button], style.Colors[ImGuiCol_ButtonHovered],
                            style.Colors[ImGuiCol_ButtonActive], danger());
    }

    bool beginMenu(const char *label) {
        ImGui::SetNextWindowSizeConstraints(ImVec2(180.0f * g_scale, 0.0f), ImVec2(FLT_MAX, FLT_MAX));
        return ImGui::BeginMenu(label);
    }

    bool combo(const char *id, int *current, const char *const items[], const int count) {
        ImGui::PushStyleColor(ImGuiCol_Button, accent());
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, rgb(48, 151, 255));
        ImGui::PushStyleColor(ImGuiCol_FrameBg, rgb(58, 58, 60));
        ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, rgb(66, 66, 68));
        const bool changed = ImGui::Combo(id, current, items, count);
        ImGui::PopStyleColor(4);
        return changed;
    }

    bool checkbox(const char *label, bool *value) {
        const ImGuiStyle &style = ImGui::GetStyle();
        const float boxPadding = (ImGui::GetFontSize() * 1.2f - ImGui::GetFontSize()) * 0.5f;
        ImGui::AlignTextToFramePadding();
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(style.FramePadding.x, boxPadding));
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, style.FrameRounding * 0.7f);
        if (*value) {
            ImGui::PushStyleColor(ImGuiCol_FrameBg, accent());
            ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, rgb(48, 151, 255));
            ImGui::PushStyleColor(ImGuiCol_FrameBgActive, rgb(0, 110, 230));
            ImGui::PushStyleColor(ImGuiCol_CheckMark, white(1.0f));
        } else {
            ImGui::PushStyleColor(ImGuiCol_FrameBg, rgb(58, 58, 60));
            ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, rgb(72, 72, 74));
            ImGui::PushStyleColor(ImGuiCol_FrameBgActive, rgb(84, 84, 86));
            ImGui::PushStyleColor(ImGuiCol_CheckMark, white(1.0f));
        }
        const bool changed = ImGui::Checkbox(label, value);
        ImGui::PopStyleColor(4);
        ImGui::PopStyleVar(2);
        return changed;
    }

    bool segmented(const char *id, int *current, const char *const items[], const int count) {
        const ImGuiStyle &style = ImGui::GetStyle();
        const float height = ImGui::GetFrameHeight();
        float segment = 0.0f;
        for (int i = 0; i < count; ++i) {
            const float width = ImGui::CalcTextSize(items[i]).x + style.FramePadding.x * 3.0f;
            segment = width > segment ? width : segment;
        }

        const float available = ImGui::GetContentRegionAvail().x;
        if (segment * count > available) segment = available / count;

        ImGui::PushID(id);
        const ImVec2 origin = ImGui::GetCursorScreenPos();
        ImDrawList *draw = ImGui::GetWindowDrawList();
        const float rounding = style.FrameRounding;
        const float inset = 2.0f * g_scale;
        draw->AddRectFilled(origin, ImVec2(origin.x + segment * count, origin.y + height),
                            ImGui::GetColorU32(rgb(44, 44, 46)), rounding);

        bool changed = false;
        for (int i = 0; i < count; ++i) {
            const ImVec2 min(origin.x + segment * i, origin.y);
            const ImVec2 max(min.x + segment, min.y + height);
            ImGui::SetCursorScreenPos(min);
            if (ImGui::InvisibleButton(items[i], ImVec2(segment, height)) && *current != i) {
                *current = i;
                changed = true;
            }
            const bool selected = *current == i;
            if (selected) {
                draw->AddRectFilled(ImVec2(min.x + inset, min.y + inset), ImVec2(max.x - inset, max.y - inset),
                                    ImGui::GetColorU32(rgb(99, 99, 102)), rounding - inset);
            } else if (ImGui::IsItemHovered()) {
                draw->AddRectFilled(ImVec2(min.x + inset, min.y + inset), ImVec2(max.x - inset, max.y - inset),
                                    ImGui::GetColorU32(white(0.06f)), rounding - inset);
            }
            if (i > 0 && !selected && *current != i - 1) {
                const float gap = height * 0.25f;
                draw->AddLine(ImVec2(min.x, min.y + gap), ImVec2(min.x, max.y - gap), ImGui::GetColorU32(white(0.14f)));
            }

            const ImVec2 textSize = ImGui::CalcTextSize(items[i]);
            const ImVec2 textPos(min.x + (segment - textSize.x) * 0.5f, min.y + (height - textSize.y) * 0.5f);
            const ImVec4 clip(min.x, min.y, max.x, max.y);
            draw->AddText(ImGui::GetFont(), ImGui::GetFontSize(), textPos,
                          ImGui::GetColorU32(selected ? white(1.0f) : white(0.75f)), items[i], nullptr, 0.0f, &clip);
        }

        ImGui::SetCursorScreenPos(origin);
        ImGui::Dummy(ImVec2(segment * count, height));
        ImGui::PopID();
        return changed;
    }

    void formLabel(const char *label) {
        const std::string text = std::string(label) + ":";
        const float column = ImGui::CalcTextSize("Call number:").x;
        const float width = ImGui::CalcTextSize(text.c_str()).x;
        ImGui::AlignTextToFramePadding();
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (column > width ? column - width : 0.0f));
        ImGui::TextUnformatted(text.c_str());
        ImGui::SameLine();
    }

    void beginListPanel(const char *id, const ImVec2 &size) {
        const ImGuiStyle &style = ImGui::GetStyle();
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(style.ItemSpacing.x * 0.5f, 0.0f));
        const ImGuiChildFlags border = size.x > 0.0f ? ImGuiChildFlags_Borders : ImGuiChildFlags_None;
        ImGui::BeginChild(id, size, ImGuiChildFlags_AlwaysUseWindowPadding | border);
        ImGui::PopStyleVar();
    }

    void endListPanel() {
        ImGui::EndChild();
    }

    void centeredHint(const char *text) {
        const ImVec2 available = ImGui::GetContentRegionAvail();
        const ImVec2 textSize = ImGui::CalcTextSize(text, nullptr, false, available.x);
        const ImVec2 start = ImGui::GetCursorPos();
        ImGui::SetCursorPos(ImVec2(start.x + (available.x - textSize.x) * 0.5f,
                                   start.y + (available.y - textSize.y) * 0.45f));
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + available.x);
        ImGui::TextDisabled("%s", text);
        ImGui::PopTextWrapPos();
    }
}
