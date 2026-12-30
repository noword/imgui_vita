#pragma once
#include <vitasdk.h>
#include "imgui.h"

#ifndef DEFINE_GET_SET
#define DEFINE_GET_SET(FUNC, VALUE)                 \
    void Set##FUNC(bool enable) { VALUE = enable; } \
    bool Get##FUNC() { return VALUE; }
#endif

struct KEY_BINDING
{
    SceCtrlButtons psv_key;
    ImGuiKey imgui_key;
};

class VitaGamepad
{
public:
    void Init();
    void Update();

    DEFINE_GET_SET(Usage, _usage);
    DEFINE_GET_SET(MousestickUsage, _mouse_stick);
    DEFINE_GET_SET(SwapXO, _swap_xo);

    void SetDisableButtons(uint32_t buttons) { _disabled_buttons = buttons; };
    void SetAnalogRepeatDelay(int delay) { _repeat_delay = delay; };

private:
    bool _usage = false;
    bool _mouse_stick = false;
    bool _swap_xo = false;

    uint32_t _disabled_buttons = 0;
    int _repeat_delay = 50000;

    ImVector<KEY_BINDING> _keys;
    SceCtrlData _pad;

    int _hires_x = 0;
    int _hires_y = 0;
};