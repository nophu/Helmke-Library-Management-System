#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include <GLFW/glfw3.h>
#include <iostream>

#include <memory>

#include "messaging/message_bus.h"
#include "ui/ui_manager.h"
#include "ui/screens/main_screen.h"
#include "Library.h"
#include "ui/theme.h"

int main() {
    if (!glfwInit()) return 1;

    const auto glsl_version = "#version 150";
    
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 2);
    glfwWindowHint(GLFW_SCALE_TO_MONITOR, GLFW_TRUE);
    glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);

    GLFWwindow *window = glfwCreateWindow(
        1280, 720,
        "Helmke Library Management System",
        nullptr, nullptr
    );

    if (!window) {
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1); // vsync
    glfwSetWindowSizeLimits(window, 900, 560, GLFW_DONT_CARE, GLFW_DONT_CARE);
    theme::useNativeDarkTitleBar(window);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    const ImGuiIO &io = ImGui::GetIO();
    const float scale = theme::contentScale(window);
    theme::loadFonts(scale);
    theme::apply(scale);
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init(glsl_version);

    MessageBus bus;
    Library library;
    UIManager uiManager(&bus);

    uiManager.registerScreen("main", [&library, window] {
        return std::make_unique<MainScreen>(library, [window] { glfwSetWindowShouldClose(window, GLFW_TRUE); });
    });
    uiManager.switchTo("main");

    const ImVec4 background = theme::windowBackground();
    bool shown = false;

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        bus.notify();
        uiManager.update(io.DeltaTime);
        uiManager.render();

        ImGui::Render();
        int w, h;
        glfwGetFramebufferSize(window, &w, &h);
        glViewport(0, 0, w, h);
        glClearColor(background.x, background.y, background.z, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);

        if (!shown) {
            glfwShowWindow(window);
            shown = true;
        }
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}