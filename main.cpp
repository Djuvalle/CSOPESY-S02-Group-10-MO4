#include "imgui/imgui.h"
#include "imgui/imgui_impl_glfw.h"
#include "imgui/imgui_impl_opengl3.h"
#include <stdio.h>
#define GL_SILENCE_DEPRECATION
#if defined(IMGUI_IMPL_OPENGL_ES2)
#include <GLES2/gl2.h>
#endif
#include <GLFW/glfw3.h> // Will drag system OpenGL headers
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include <ctime>

// [Win32] Our example includes a copy of glfw3.lib pre-compiled with VS2010 to maximize ease of testing and compatibility with old VS compilers.
// To link with VS2010-era libraries, VS2015+ requires linking with legacy_stdio_definitions.lib, which we do using this pragma.
// Your own project should not be affected, as you are likely to link with a newer binary of GLFW that is adequate for your version of Visual Studio.
#if defined(_MSC_VER) && (_MSC_VER >= 1900) && !defined(IMGUI_DISABLE_WIN32_FUNCTIONS)
#pragma comment(lib, "legacy_stdio_definitions")
#endif

// This example can also compile and run with Emscripten! See 'Makefile.emscripten' for details.
#ifdef __EMSCRIPTEN__
#include "../libs/emscripten/emscripten_mainloop_stub.h"
#endif

const ImVec2 IMVEC2_ZERO = ImVec2(0, 0);

static void glfw_error_callback(int error, const char* description)
{
    fprintf(stderr, "GLFW Error %d: %s\n", error, description);
}

// Simple helper function to load an image into a OpenGL texture with common settings
bool LoadTextureFromMemory(const void* data, size_t data_size, GLuint* out_texture, int* out_width, int* out_height)
{
    // Load from file
    int image_width = 0;
    int image_height = 0;
    unsigned char* image_data = stbi_load_from_memory((const unsigned char*)data, (int)data_size, &image_width, &image_height, NULL, 4);
    if (image_data == NULL)
        return false;

    // Create a OpenGL texture identifier
    GLuint image_texture;
    glGenTextures(1, &image_texture);
    glBindTexture(GL_TEXTURE_2D, image_texture);

    // Setup filtering parameters for display
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    // Upload pixels into texture
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, image_width, image_height, 0, GL_RGBA, GL_UNSIGNED_BYTE, image_data);
    stbi_image_free(image_data);

    *out_texture = image_texture;
    *out_width = image_width;
    *out_height = image_height;

    return true;
}

// Open and read a file, then forward to LoadTextureFromMemory()
bool LoadTextureFromFile(const char* file_name, GLuint* out_texture, int* out_width, int* out_height)
{
    FILE* f = fopen(file_name, "rb");
    if (f == NULL)
        return false;
    fseek(f, 0, SEEK_END);
    size_t file_size = (size_t)ftell(f);
    if (file_size == -1)
        return false;
    fseek(f, 0, SEEK_SET);
    void* file_data = IM_ALLOC(file_size);
    fread(file_data, 1, file_size, f);
    fclose(f);
    bool ret = LoadTextureFromMemory(file_data, file_size, out_texture, out_width, out_height);
    IM_FREE(file_data);
    return ret;
}

// Draw an icon-only taskbar button and show its name when hovered.
bool TaskbarIconButton(const char* id, const char* tooltip, int icon, ImVec2 size)
{
    bool clicked = ImGui::InvisibleButton(id, size);
    ImVec2 min = ImGui::GetItemRectMin();
    ImVec2 max = ImGui::GetItemRectMax();
    bool hovered = ImGui::IsItemHovered();
    bool active = ImGui::IsItemActive();

    ImU32 button_color = ImGui::GetColorU32(active ? ImGuiCol_ButtonActive : hovered ? ImGuiCol_ButtonHovered : ImGuiCol_Button);
    const ImU32 icon_colors[] = {
        IM_COL32(78, 200, 216, 255),
        IM_COL32(90, 204, 132, 255),
        IM_COL32(116, 174, 255, 255)
    };
    ImU32 icon_color = icon_colors[icon];
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 center((min.x + max.x) * 0.5f, (min.y + max.y) * 0.5f);
    float button_radius = (size.x < size.y ? size.x : size.y) * 0.5f;
    draw_list->AddCircleFilled(center, button_radius, button_color);

    float icon_size = (size.x < size.y ? size.x : size.y) * 0.42f;
    float thickness = icon_size * 0.10f;

    if (icon == 0) // System information
    {
        ImVec2 roof_left(center.x - icon_size * 0.5f, center.y - icon_size * 0.05f);
        ImVec2 roof_top(center.x, center.y - icon_size * 0.48f);
        ImVec2 roof_right(center.x + icon_size * 0.5f, center.y - icon_size * 0.05f);
        draw_list->AddLine(roof_left, roof_top, icon_color, thickness);
        draw_list->AddLine(roof_top, roof_right, icon_color, thickness);
        draw_list->AddRect(ImVec2(center.x - icon_size * 0.35f, center.y - icon_size * 0.05f),
            ImVec2(center.x + icon_size * 0.35f, center.y + icon_size * 0.45f), icon_color, 0.0f, 0, thickness);
        draw_list->AddRectFilled(ImVec2(center.x - icon_size * 0.08f, center.y + icon_size * 0.18f),
            ImVec2(center.x + icon_size * 0.08f, center.y + icon_size * 0.45f), icon_color);
    }
    else if (icon == 1) // Network status
    {
        draw_list->AddCircle(center, icon_size * 0.48f, icon_color, 0, thickness);
        draw_list->AddCircleFilled(ImVec2(center.x, center.y - icon_size * 0.20f), thickness * 0.9f, icon_color);
        draw_list->AddLine(ImVec2(center.x, center.y - icon_size * 0.02f),
            ImVec2(center.x, center.y + icon_size * 0.28f), icon_color, thickness);
    }
    else // Task Manager
    {
        draw_list->AddRect(ImVec2(center.x - icon_size * 0.48f, center.y - icon_size * 0.38f),
            ImVec2(center.x + icon_size * 0.48f, center.y + icon_size * 0.38f), icon_color, 0.0f, 0, thickness);
        for (int row = 0; row < 3; ++row)
        {
            float y = center.y - icon_size * 0.18f + row * icon_size * 0.18f;
            draw_list->AddLine(ImVec2(center.x - icon_size * 0.27f, y),
                ImVec2(center.x + icon_size * 0.27f, y), icon_color, thickness);
        }
    }

    if (hovered)
        ImGui::SetTooltip("%s", tooltip);
    return clicked;
}

// Main code
int main(int, char**)
{
    glfwSetErrorCallback(glfw_error_callback);
    if (!glfwInit())
        return 1;

    // Select GL version + let the backend select a GLSL version
    const char* glsl_version = nullptr;
#if defined(IMGUI_IMPL_OPENGL_ES2)
    // GL ES 2.0 + GLSL 100 (WebGL 1.0)
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
    glfwWindowHint(GLFW_CLIENT_API, GLFW_OPENGL_ES_API);
#elif defined(IMGUI_IMPL_OPENGL_ES3)
    // GL ES 3.0 + GLSL 300 es (WebGL 2.0)
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
    glfwWindowHint(GLFW_CLIENT_API, GLFW_OPENGL_ES_API);
#elif defined(__APPLE__)
    // GL 3.2 + generally GLSL 150
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 2);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);  // 3.2+ only
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);            // Required on Mac
#else
    // GL 3.0 + generally GLSL 130
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
    //glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);  // 3.2+ only
    //glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);            // 3.0+ only
#endif

    // Create window with graphics context
    float main_scale = ImGui_ImplGlfw_GetContentScaleForMonitor(glfwGetPrimaryMonitor()); // Valid on GLFW 3.3+ only
    GLFWwindow* window = glfwCreateWindow((int)(1280 * main_scale), (int)(800 * main_scale), "Dear ImGui GLFW+OpenGL3 example", nullptr, nullptr);
    if (window == nullptr)
        return 1;
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1); // Enable vsync

    // Setup Dear ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;     // Enable Keyboard Controls
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;      // Enable Gamepad Controls

    // Setup Dear ImGui style
    ImGui::StyleColorsDark();
    //ImGui::StyleColorsLight();

    // Setup scaling
    ImGuiStyle& style = ImGui::GetStyle();
    style.ScaleAllSizes(main_scale);        // Bake a fixed style scale. (until we have a solution for dynamic style scaling, changing this requires resetting Style + calling this again)
    style.FontScaleDpi = main_scale;        // Set initial font scale. (in docking branch: using io.ConfigDpiScaleFonts=true automatically overrides this for every window depending on the current monitor)

    // Setup Platform/Renderer backends
    ImGui_ImplGlfw_InitForOpenGL(window, true);
#ifdef __EMSCRIPTEN__
    ImGui_ImplGlfw_InstallEmscriptenCallbacks(window, "#canvas");
#endif
    ImGui_ImplOpenGL3_Init(glsl_version);

    // Load Fonts
    // - If fonts are not explicitly loaded, Dear ImGui will select an embedded font: either AddFontDefaultVector() or AddFontDefaultBitmap().
    //   This selection is based on (style.FontSizeBase * style.FontScaleMain * style.FontScaleDpi) reaching a small threshold.
    // - You can load multiple fonts and use ImGui::PushFont()/PopFont() to select them.
    // - If a file cannot be loaded, AddFont functions will return a nullptr. Please handle those errors in your code (e.g. use an assertion, display an error and quit).
    // - Read 'docs/FONTS.md' for more instructions and details.
    // - Use '#define IMGUI_ENABLE_FREETYPE' in your imconfig file to use FreeType for higher quality font rendering.
    // - Remember that in C/C++ if you want to include a backslash \ in a string literal you need to write a double backslash \\ !
    // - Our Emscripten build process allows embedding fonts to be accessible at runtime from the "fonts/" folder. See Makefile.emscripten for details.
    //style.FontSizeBase = 20.0f;
    //io.Fonts->AddFontDefaultVector();
    //io.Fonts->AddFontDefaultBitmap();
    //io.Fonts->AddFontFromFileTTF("c:\\Windows\\Fonts\\segoeui.ttf");
    //io.Fonts->AddFontFromFileTTF("../../misc/fonts/DroidSans.ttf");
    //io.Fonts->AddFontFromFileTTF("../../misc/fonts/Roboto-Medium.ttf");
    //io.Fonts->AddFontFromFileTTF("../../misc/fonts/Cousine-Regular.ttf");
    //ImFont* font = io.Fonts->AddFontFromFileTTF("c:\\Windows\\Fonts\\ArialUni.ttf");
    //IM_ASSERT(font != nullptr);

    // Our state
    // windows
    bool show_demo_window = true;
    bool show_another_window = false;
    // taskbar buttons
    bool show_system_info = false;
    bool show_network_status = false;
    bool show_task_manager = false;
    ImVec4 clear_color = ImVec4(0.45f, 0.55f, 0.60f, 1.00f);

    // Load Images
    int bg_image_width = 0;
    int bg_image_height = 0;
    GLuint bg_image_texture = 0;
    bool ret = LoadTextureFromFile("images/background.jpg", &bg_image_texture, &bg_image_width, &bg_image_height);
    IM_ASSERT(ret);

    // Main loop
#ifdef __EMSCRIPTEN__
    // For an Emscripten build we are disabling file-system access, so let's not attempt to do a fopen() of the imgui.ini file.
    // You may manually call LoadIniSettingsFromMemory() to load settings from your own storage.
    io.IniFilename = nullptr;
    EMSCRIPTEN_MAINLOOP_BEGIN
#else
    while (!glfwWindowShouldClose(window))
#endif
    {
        // Poll and handle events (inputs, window resize, etc.)
        // You can read the io.WantCaptureMouse, io.WantCaptureKeyboard flags to tell if dear imgui wants to use your inputs.
        // - When io.WantCaptureMouse is true, do not dispatch mouse input data to your main application, or clear/overwrite your copy of the mouse data.
        // - When io.WantCaptureKeyboard is true, do not dispatch keyboard input data to your main application, or clear/overwrite your copy of the keyboard data.
        // Generally you may always pass all inputs to dear imgui, and hide them from your application based on those two flags.
        glfwPollEvents();
        if (glfwGetWindowAttrib(window, GLFW_ICONIFIED) != 0)
        {
            ImGui_ImplGlfw_Sleep(10);
            continue;
        }

        // Start the Dear ImGui frame
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        /* Load and use image example
        int my_image_width = 0;
        int my_image_height = 0;
        GLuint my_image_texture = 0;
        bool ret = LoadTextureFromFile("images/background.jpg", &my_image_texture, &my_image_width, &my_image_height);
        IM_ASSERT(ret);

        ImGui::Image((ImTextureID)(intptr_t)my_image_texture, ImVec2(my_image_width, my_image_height));
        */

        // Desktop Background
        ImGuiViewport* viewport = ImGui::GetMainViewport();
        ImVec2 bg_size = viewport->WorkSize;
        ImGui::SetNextWindowPos(IMVEC2_ZERO);
        ImGui::SetNextWindowSize(bg_size);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, IMVEC2_ZERO);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0);
        ImGui::Begin("Desktop Background", nullptr,
            ImGuiWindowFlags_NoDecoration |
            ImGuiWindowFlags_NoBringToFrontOnFocus |
            ImGuiWindowFlags_NoInputs |
            ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoSavedSettings
        );
        ImGui::Image((ImTextureID)(intptr_t)bg_image_texture, bg_size);
        ImGui::End();
        ImGui::PopStyleVar(2);


        // 1. Show the big demo window (Most of the sample code is in ImGui::ShowDemoWindow()! You can browse its code to learn more about Dear ImGui!).
        if (show_demo_window)
            ImGui::ShowDemoWindow(&show_demo_window);

        // 2. Show a simple window that we create ourselves. We use a Begin/End pair to create a named window.
        {
            static float f = 0.0f;
            static int counter = 0;

            ImGui::Begin("Hello, world!");                          // Create a window called "Hello, world!" and append into it.

            ImGui::Text("This is some useful text.");               // Display some text (you can use a format strings too)
            ImGui::Checkbox("Demo Window", &show_demo_window);      // Edit bools storing our window open/close state
            ImGui::Checkbox("Another Window", &show_another_window);

            ImGui::SliderFloat("float", &f, 0.0f, 1.0f);            // Edit 1 float using a slider from 0.0f to 1.0f
            ImGui::ColorEdit3("clear color", (float*)&clear_color); // Edit 3 floats representing a color

            if (ImGui::Button("Button"))                            // Buttons return true when clicked (most widgets return true when edited/activated)
                counter++;
            ImGui::SameLine();
            ImGui::Text("counter = %d", counter);

            ImGui::Text("Application average %.3f ms/frame (%.1f FPS)", 1000.0f / io.Framerate, io.Framerate);
            ImGui::End();
        }


        if (show_another_window)
        {
            ImGui::Begin("Another Window", &show_another_window);   
            ImGui::Text("Hello from another window!");
            if (ImGui::Button("Close Me"))
                show_another_window = false;
            ImGui::End();
        }

       
        if (show_system_info)
        {
            ImGui::SetNextWindowSize(ImVec2(420, 250), ImGuiCond_FirstUseEver);
            if (ImGui::Begin("System Information", &show_system_info))
            {
                ImGui::Text("MO4 Desktop Shell");
                ImGui::Separator();
                ImGui::Text("Operating system: MockOS");
                ImGui::Text("User: Mark Jose Antoiney Lee");
                ImGui::Text("Display: 1280 x 800");
            }
            ImGui::End();
        }

        if (show_network_status)
        {
            ImGui::SetNextWindowSize(ImVec2(420, 250), ImGuiCond_FirstUseEver);
            if (ImGui::Begin("Network Status", &show_network_status))
            {
                ImGui::Text("Network connection: Connected");
                ImGui::Separator();
                ImGui::Text("Network name: AnimoConnect");
                ImGui::Text("IP address: 192.168.1.100");
                ImGui::Text("Signal strength: 4 / 5 bars");
            }
            ImGui::End();
        }

        if (show_task_manager)
        {
            ImGui::SetNextWindowSize(ImVec2(760, 440), ImGuiCond_FirstUseEver);
            if (ImGui::Begin("Task Manager", &show_task_manager))
            {
                ImGui::BeginChild("TaskManagerNavigation", ImVec2(145, 0), ImGuiChildFlags_Borders);
                ImGui::Spacing();
                ImGui::Selectable("Processes", true);
                ImGui::BeginDisabled();
                ImGui::Selectable("Performance", false);
                ImGui::Selectable("App history", false);
                ImGui::Selectable("Startup apps", false);
                ImGui::Selectable("Users", false);
                ImGui::Selectable("Details", false);
                ImGui::Selectable("Services", false);
                ImGui::EndDisabled();
                ImGui::EndChild();

                ImGui::SameLine();
                ImGui::BeginChild("TaskManagerContent", ImVec2(0, 0));
                ImGui::Text("Processes");
                ImGui::SameLine();
                ImGui::TextDisabled("4 processes");
                ImGui::TextDisabled("CPU:");
                ImGui::SameLine();
                ImGui::Text("4.4%%");
                ImGui::SameLine();
                ImGui::TextDisabled("Memory:");
                ImGui::SameLine();
                ImGui::Text("170 MB");
                ImGui::Separator();
                ImGui::BeginDisabled();
                ImGui::Button("Run new task");
                ImGui::SameLine();
                ImGui::Button("End task");
                ImGui::EndDisabled();
                ImGui::Spacing();

                if (ImGui::BeginTable("ProcessTable", 4,
                    ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_Resizable |
                    ImGuiTableFlags_SizingStretchProp))
                {
                    ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch, 2.5f);
                    ImGui::TableSetupColumn("Status", ImGuiTableColumnFlags_WidthStretch, 1.0f);
                    ImGui::TableSetupColumn("CPU", ImGuiTableColumnFlags_WidthStretch, 0.8f);
                    ImGui::TableSetupColumn("Memory", ImGuiTableColumnFlags_WidthStretch, 1.0f);
                    ImGui::TableHeadersRow();

                    const char* process_names[] = { "Desktop Shell", "Window Manager", "System Monitor", "File Service" };
                    const char* cpu_usage[] = { "2.4%", "1.1%", "0.6%", "0.3%" };
                    const char* memory_usage[] = { "84 MB", "42 MB", "18 MB", "26 MB" };
                    for (int row = 0; row < 4; ++row)
                    {
                        ImGui::TableNextRow();
                        ImGui::TableSetColumnIndex(0);
                        ImGui::TextUnformatted(process_names[row]);
                        ImGui::TableSetColumnIndex(1);
                        ImGui::TextUnformatted("Running");
                        ImGui::TableSetColumnIndex(2);
                        ImGui::TextUnformatted(cpu_usage[row]);
                        ImGui::TableSetColumnIndex(3);
                        ImGui::TextUnformatted(memory_usage[row]);
                    }
                    ImGui::EndTable();
                }
                ImGui::Spacing();
                ImGui::TextDisabled("CPU and memory values are simulated.");
                ImGui::EndChild();
            }
            ImGui::End();
        }

        // Taskbar
        const float TASKBAR_HEIGHT_RATIO = 0.1;
        const float TASKBAR_HEIGHT = viewport->Size.y * TASKBAR_HEIGHT_RATIO;
        ImGui::SetNextWindowPos(ImVec2(0, viewport->Pos.y + viewport->Size.y - TASKBAR_HEIGHT));
        ImGui::SetNextWindowSize(ImVec2(viewport->Size.x, TASKBAR_HEIGHT + 2)); // Added more offset to fill the small gap
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, IMVEC2_ZERO);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0);
        ImGui::Begin("Taskbar", nullptr,
            ImGuiWindowFlags_NoDecoration |
            ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoSavedSettings
        );
        
        // Taskbar controls
        const float TASKBAR_BUTTON_SIZE = TASKBAR_HEIGHT;
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 100);
        ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(255, 0, 0, 255));
        if (ImGui::Button("PWR", ImVec2(TASKBAR_BUTTON_SIZE, TASKBAR_BUTTON_SIZE)))
            glfwSetWindowShouldClose(window, GLFW_TRUE);
        ImGui::PopStyleColor();
        ImGui::PopStyleVar();

        ImGui::SameLine(0, 8.0f);
        if (TaskbarIconButton("SystemInfoButton", "System Information", 0, ImVec2(TASKBAR_BUTTON_SIZE, TASKBAR_BUTTON_SIZE)))
            show_system_info = true;
        ImGui::SameLine(0, 8.0f);
        if (TaskbarIconButton("NetworkStatusButton", "Network Status", 1, ImVec2(TASKBAR_BUTTON_SIZE, TASKBAR_BUTTON_SIZE)))
            show_network_status = true;
        ImGui::SameLine(0, 8.0f);
        if (TaskbarIconButton("TaskManagerButton", "Task Manager", 2, ImVec2(TASKBAR_BUTTON_SIZE, TASKBAR_BUTTON_SIZE)))
            show_task_manager = true;

        // Date and time
        const float CLOCK_PANEL_WIDTH = TASKBAR_HEIGHT * 3.0f;
        const float CLOCK_PANEL_HEIGHT = TASKBAR_HEIGHT * 0.85f;
        ImGui::SameLine(0, 8.0f);
        ImGui::SetCursorPosX(ImGui::GetWindowWidth() - CLOCK_PANEL_WIDTH);
        ImGui::SetCursorPosY((TASKBAR_HEIGHT - CLOCK_PANEL_HEIGHT) * 0.5f);

        std::time_t current_time = std::time(nullptr);
        std::tm* local_time = std::localtime(&current_time);
        char date_text[64] = {};
        char time_text[32] = {};
        if (local_time != nullptr)
        {
            std::strftime(date_text, sizeof(date_text), "%A, %b %d, %Y", local_time);
            std::strftime(time_text, sizeof(time_text), "%I:%M:%S %p", local_time);
        }

        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 10.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12.0f, 7.0f));
        ImGui::PushStyleColor(ImGuiCol_ChildBg, IM_COL32(18, 20, 28, 255));
        ImGui::BeginChild("ClockPanel", ImVec2(CLOCK_PANEL_WIDTH, CLOCK_PANEL_HEIGHT), ImGuiChildFlags_Borders);

        const float date_scale = 0.95f;
        const float time_scale = 1.45f;
        const float base_line_height = ImGui::GetTextLineHeight();
        const float line_gap = 2.0f;
        const float text_group_height = base_line_height * (date_scale + time_scale) + line_gap;
        const float panel_width = ImGui::GetWindowWidth();
        ImGui::SetCursorPosY((ImGui::GetWindowHeight() - text_group_height) * 0.5f);

        ImGui::SetWindowFontScale(date_scale);
        const float date_width = ImGui::CalcTextSize(date_text).x;
        ImGui::SetCursorPosX((panel_width - date_width) * 0.5f);
        ImGui::TextDisabled("%s", date_text);

        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + line_gap);
        ImGui::SetWindowFontScale(time_scale);
        const float time_width = ImGui::CalcTextSize(time_text).x;
        ImGui::SetCursorPosX((panel_width - time_width) * 0.5f);
        ImGui::TextColored(ImVec4(0.55f, 0.83f, 0.96f, 1.0f), "%s", time_text);
        ImGui::SetWindowFontScale(1.0f);
        ImGui::EndChild();
        ImGui::PopStyleColor();
        ImGui::PopStyleVar(2);

        ImGui::End();
        ImGui::PopStyleVar(2);

        // Rendering
        ImGui::Render();
        int display_w, display_h;
        glfwGetFramebufferSize(window, &display_w, &display_h);
        glViewport(0, 0, display_w, display_h);
        glClearColor(clear_color.x * clear_color.w, clear_color.y * clear_color.w, clear_color.z * clear_color.w, clear_color.w);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
    }
#ifdef __EMSCRIPTEN__
    EMSCRIPTEN_MAINLOOP_END;
#endif

    // Cleanup
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}
