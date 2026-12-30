#pragma once

#include "imgui.h"

IMGUI_IMPL_API void ImGui_ImplVita2D_Init();
IMGUI_IMPL_API void ImGui_ImplVita2D_Shutdown();
IMGUI_IMPL_API void ImGui_ImplVita2D_NewFrame();
IMGUI_IMPL_API void ImGui_ImplVita2D_RenderDrawData(ImDrawData *draw_data);

IMGUI_IMPL_API bool ImGui_ImplVita2D_CreateDeviceObjects();
IMGUI_IMPL_API void ImGui_ImplVita2D_DestroyDeviceObjects();

IMGUI_IMPL_API void ImGui_ImplVita2D_UpdateTexture(ImTextureData *tex);

// turn front panel touch on or off
void ImGui_ImplVita2D_UseFrontTouch(bool val);

// turn rear panel touch on or off
void ImGui_ImplVita2D_UseRearTouch(bool val);

// Left mouse stick and trigger buttons control  mouse pointer
void ImGui_ImplVita2D_MouseStickUsage(bool val);

// GamepadUsage uses the Vita buttons to navigate and interact with UI elements
void ImGui_ImplVita2D_GamepadUsage(bool val);

void ImGui_ImplVita2D_DisableButtons(unsigned int buttons);

void ImGui_ImplVita2D_SwapXO(bool val);
