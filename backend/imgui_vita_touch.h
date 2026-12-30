#pragma once
#include <vitasdk.h>

class VitaTouch
{
public:
    void EnableFront(bool enable) { Enable(SCE_TOUCH_PORT_FRONT, enable); };
    void EnableRear(bool enable) { Enable(SCE_TOUCH_PORT_BACK, enable); };
    void Enable(SceTouchPortType port, bool enable);
    void Update();

private:
    void _ScaleCoord(const SceTouchData &data, const SceTouchPanelInfo &info, float *x, float *y);

    bool _enabled[SCE_TOUCH_PORT_MAX_NUM]{false};
    SceTouchData _old_data[SCE_TOUCH_PORT_MAX_NUM]{0};
    SceTouchPanelInfo _panel_info[SCE_TOUCH_PORT_MAX_NUM];
};