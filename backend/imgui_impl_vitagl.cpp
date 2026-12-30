#include <vitasdk.h>
#include <vitaGL.h>
#include "imgui.h"
#include "imgui_impl_opengl2.h"
#include "imgui_impl_vitagl.h"
#include "imgui_vita_touch.h"
#include "imgui_vita_gamepad.h"

#define VITA_WIDTH 960
#define VITA_HEIGHT 544

struct ImGui_ImplVitaGL_Data
{
    VitaTouch touch;
    VitaGamepad gamepad;
};

static ImGui_ImplVitaGL_Data bd;

bool ImGui_ImplVitaGL_Init()
{
    bool result = ImGui_ImplOpenGL2_Init();

    ImGuiIO &io = ImGui::GetIO();

    io.BackendRendererName = "imgui_impl_vitagl";
    io.BackendFlags |= ImGuiBackendFlags_HasGamepad;

    vglIndexPointerDefault();
    bd.gamepad.Init();

    return result;
}

void ImGui_ImplVitaGL_Shutdown()
{
    ImGui_ImplOpenGL2_Shutdown();
}

void ImGui_ImplVitaGL_InvalidateDeviceObjects()
{
    ImGui_ImplOpenGL2_DestroyDeviceObjects();
}

bool ImGui_ImplVitaGL_CreateDeviceObjects()
{
    return ImGui_ImplOpenGL2_CreateDeviceObjects();
}

void ImGui_ImplVitaGL_NewFrame()
{
    ImGui_ImplOpenGL2_NewFrame();
    ImGuiIO &io = ImGui::GetIO();

    io.DisplaySize = ImVec2((float)VITA_WIDTH, (float)VITA_HEIGHT);

    bd.touch.Update();
    bd.gamepad.Update();
}

void ImGui_ImplVitaGL_RenderDrawData(ImDrawData *draw_data)
{
    ImGui_ImplOpenGL2_RenderDrawData(draw_data);
}

void ImGui_ImplVitaGL_UseFrontTouch(bool val)
{
    bd.touch.EnableFront(val);
}

void ImGui_ImplVitaGL_UseRearTouch(bool val)
{
    bd.touch.EnableRear(val);
}

void ImGui_ImplVitaGL_MouseStickUsage(bool val)
{
    bd.gamepad.SetMousestickUsage(val);
}

void ImGui_ImplVitaGL_GamepadUsage(bool val)
{
    bd.gamepad.SetUsage(val);
}

void ImGui_ImplVitaGL_DisableButtons(unsigned int buttons)
{
    bd.gamepad.SetDisableButtons(buttons);
}

void ImGui_ImplVitaGL_SwapXO(bool val)
{
    bd.gamepad.SetSwapXO(val);
}
