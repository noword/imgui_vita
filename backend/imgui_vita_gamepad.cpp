#include <math.h>
#include "imgui_vita_gamepad.h"

#define ANALOG_CENTER 128
#define ANALOG_THRESHOLD 64
#define ANALOG_DEADZONE 7680
#define ANALOG_MAXIMUM 32768
#define SLOWDOWN 2048

void VitaGamepad::Init()
{
    sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG_WIDE);

    _keys.clear();
    _keys.push_back({SCE_CTRL_START, ImGuiKey_GamepadStart});
    _keys.push_back({SCE_CTRL_SELECT, ImGuiKey_GamepadBack});

    _keys.push_back({SCE_CTRL_SQUARE, ImGuiKey_GamepadFaceLeft});
    _keys.push_back({SCE_CTRL_CIRCLE, ImGuiKey_GamepadFaceRight});
    _keys.push_back({SCE_CTRL_TRIANGLE, ImGuiKey_GamepadFaceUp});
    _keys.push_back({SCE_CTRL_CROSS, ImGuiKey_GamepadFaceDown});

    _keys.push_back({SCE_CTRL_LEFT, ImGuiKey_GamepadDpadLeft});
    _keys.push_back({SCE_CTRL_RIGHT, ImGuiKey_GamepadDpadRight});
    _keys.push_back({SCE_CTRL_UP, ImGuiKey_GamepadDpadUp});
    _keys.push_back({SCE_CTRL_DOWN, ImGuiKey_GamepadDpadDown});

    _keys.push_back({SCE_CTRL_L1, ImGuiKey_GamepadL1});
    _keys.push_back({SCE_CTRL_R1, ImGuiKey_GamepadR1});
}

void VitaGamepad::Update()
{
    if (!_usage)
        return;

    SceCtrlData data{0};
    sceCtrlPeekBufferPositive(0, &data, 1);

    data.buttons &= ~_disabled_buttons;

    if (_swap_xo)
    {
        unsigned int buttons = 0;
        if (data.buttons & SCE_CTRL_CIRCLE)
            buttons |= SCE_CTRL_CROSS;
        if (data.buttons & SCE_CTRL_CROSS)
            buttons |= SCE_CTRL_CIRCLE;

        data.buttons &= ~(SCE_CTRL_CIRCLE | SCE_CTRL_CROSS);
        data.buttons |= buttons;
    }

    ImGuiIO &io = ImGui::GetIO();
    for (auto key : _keys)
    {
        io.AddKeyEvent(key.imgui_key, data.buttons & key.psv_key);
    }

    if (_mouse_stick)
    {
        float mouse_x = io.MousePos.x;
        float mouse_y = io.MousePos.y;

        int lx = (data.lx - 127) * 256;
        int ly = (data.ly - 127) * 256;

        float magnitude = sqrt(lx * lx + ly * ly);

        if (magnitude >= ANALOG_DEADZONE)
        {
            const float scaling_factor = ANALOG_MAXIMUM / magnitude * (magnitude - ANALOG_DEADZONE) / (ANALOG_MAXIMUM - ANALOG_DEADZONE);
            lx *= scaling_factor;
            ly *= scaling_factor;
        }
        else
        {
            lx = ly = 0;
        }
        _hires_x += lx;
        _hires_y += ly;
        if (_hires_x != 0 || _hires_y != 0)
        {
            mouse_x += _hires_x / SLOWDOWN;
            mouse_y += _hires_y / SLOWDOWN;
            _hires_x %= SLOWDOWN;
            _hires_y %= SLOWDOWN;
            io.AddMousePosEvent(mouse_x, mouse_y);
        }

        io.AddMouseButtonEvent(ImGuiMouseButton_Left, data.buttons & SCE_CTRL_L1);
        io.AddMouseButtonEvent(ImGuiMouseButton_Right, data.buttons & SCE_CTRL_R1);
    }
    else
    {
        io.AddKeyEvent(ImGuiKey_GamepadDpadLeft, data.lx < ANALOG_CENTER - ANALOG_THRESHOLD);
        io.AddKeyEvent(ImGuiKey_GamepadDpadRight, data.lx > ANALOG_CENTER + ANALOG_THRESHOLD);
        io.AddKeyEvent(ImGuiKey_GamepadDpadUp, data.ly < ANALOG_CENTER - ANALOG_THRESHOLD);
        io.AddKeyEvent(ImGuiKey_GamepadDpadDown, data.ly > ANALOG_CENTER + ANALOG_THRESHOLD);
    }
}