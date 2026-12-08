cmake_minimum_required(VERSION 3.20)
project(Helmke_Library_Management_System C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

# --- GLFW ---
FetchContent_Declare(
        glfw
        GIT_REPOSITORY https://github.com/glfw/glfw.git
        GIT_TAG 3.4
)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(glfw)

# --- ImGui ---
FetchContent_Declare(
        imgui
        GIT_REPOSITORY https://github.com/ocornut/imgui.git
        GIT_TAG v1.91.5
)
FetchContent_MakeAvailable(imgui)
set(IMGUI_DIR ${imgui_SOURCE_DIR})

# --- SQLite (amalgamation) ---
FetchContent_Declare(
        sqlite3
        URL https://www.sqlite.org/2024/sqlite-amalgamation-3460000.zip
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(sqlite3)

add_library(sqlite3_lib STATIC ${sqlite3_SOURCE_DIR}/sqlite3.c)
target_include_directories(sqlite3_lib PUBLIC ${sqlite3_SOURCE_DIR})

# --- OpenGL ---
find_package(OpenGL REQUIRED)

include_directories(include)

add_executable(Helmke_Library_Management_System
        include/database.h
        include/Patron.h
        include/Book.h
        include/LibraryItem.h
        include/Library.h
        include/ui/screens/screen.h
        include/ui/screens/main_screen.h
        include/ui/ui_manager.h

        src/main.cpp
        src/Patron.cpp
        src/Book.cpp
        src/LibraryItem.cpp
        src/Library.cpp
        src/database.cpp
        src/ui/ui_manager.cpp
        src/ui/screens/screen.cpp
        src/ui/screens/main_screen.cpp
        include/ui/theme.h
        src/ui/theme.cpp

        src/messaging/message_bus.cpp
        src/messaging/message_bus_node.cpp

        # ImGui core
        ${IMGUI_DIR}/imgui.cpp
        ${IMGUI_DIR}/imgui_draw.cpp
        ${IMGUI_DIR}/imgui_tables.cpp
        ${IMGUI_DIR}/imgui_widgets.cpp
        ${IMGUI_DIR}/imgui_demo.cpp

        # ImGui backends
        ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
        ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
        include/messaging/message.h
        include/messaging/message_bus.h
        src/messaging/message_bus.cpp
        include/messaging/message_bus_node.h
        src/messaging/message_bus_node.cpp
        include/messaging/events.h
)

target_include_directories(Helmke_Library_Management_System PRIVATE
        ${IMGUI_DIR}
        ${IMGUI_DIR}/backends
)

target_link_libraries(Helmke_Library_Management_System PRIVATE
        glfw
        OpenGL::GL
        sqlite3_lib
)

if (WIN32)
    target_link_libraries(Helmke_Library_Management_System PRIVATE dwmapi)

    set(APP_ICON_RC ${CMAKE_CURRENT_BINARY_DIR}/app_icon.rc)
    file(WRITE ${APP_ICON_RC} "GLFW_ICON ICON \"${CMAKE_CURRENT_SOURCE_DIR}/assets/icons/app.ico\"\n")
    target_sources(Helmke_Library_Management_System PRIVATE ${APP_ICON_RC})
endif()

add_custom_command(TARGET Helmke_Library_Management_System POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                ${CMAKE_SOURCE_DIR}/assets
                $<TARGET_FILE_DIR:Helmke_Library_Management_System>/assets
)
