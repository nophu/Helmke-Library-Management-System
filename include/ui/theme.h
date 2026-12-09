#pragma once

#include "imgui.h"

struct GLFWwindow;

namespace theme {
    void setup(GLFWwindow *window);
    void apply(float uiScale);
    void loadFonts(float rasterScale, float displayScale);
    float scaled(float value);
    void useNativeDarkTitleBar(GLFWwindow *window);

    ImFont *bodyFont();
    ImFont *boldFont();
    ImFont *titleFont();

    ImVec4 windowBackground();
    ImVec4 accent();
    ImVec4 selection();
    ImVec4 secondaryText();
    ImVec4 danger();
    ImVec4 success();
    ImVec4 warning();

    bool beginMenu(const char *label);
    bool combo(const char *id, int *current, const char *const items[], int count);
    bool checkbox(const char *label, bool *value);
    bool segmented(const char *id, int *current, const char *const items[], int count);
    void formLabel(const char *label);
    void beginListPanel(const char *id, const ImVec2 &size = ImVec2(0, 0));
    void endListPanel();

    bool primaryButton(const char *label, const ImVec2 &size = ImVec2(0, 0));
    bool dangerButton(const char *label, const ImVec2 &size = ImVec2(0, 0));
    void centeredHint(const char *text);
}
