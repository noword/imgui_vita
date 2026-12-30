#pragma once
#include "imgui.h"

IMGUI_API bool ImGui_ImplVitaGL_Init();
IMGUI_API void ImGui_ImplVitaGL_Shutdown();
IMGUI_API void ImGui_ImplVitaGL_NewFrame();
IMGUI_API void ImGui_ImplVitaGL_RenderDrawData(ImDrawData *draw_data);

// Use if you want to reset your rendering device without losing ImGui state.
IMGUI_API void ImGui_ImplVitaGL_InvalidateDeviceObjects();
IMGUI_API bool ImGui_ImplVitaGL_CreateDeviceObjects();

// turn front panel touch on or off
void ImGui_ImplVitaGL_UseFrontTouch(bool val);

// turn rear panel touch on or off
void ImGui_ImplVitaGL_UseRearTouch(bool val);

// Left mouse stick and trigger buttons control  mouse pointer
void ImGui_ImplVitaGL_MouseStickUsage(bool val);

// GamepadUsage uses the Vita buttons to navigate and interact with UI elements
void ImGui_ImplVitaGL_GamepadUsage(bool val);

void ImGui_ImplVitaGL_DisableButtons(unsigned int buttons);

void ImGui_ImplVitaGL_SwapXO(bool val);