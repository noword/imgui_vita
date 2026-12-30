#include <string.h>
#include "imgui.h"
#include "imgui_vita_touch.h"

#define VITA_WIDTH 960
#define VITA_HEIGHT 544

void VitaTouch::Enable(SceTouchPortType port, bool enable)
{
    _enabled[port] = enable;
    sceTouchGetPanelInfo(port, &_panel_info[port]);
    sceTouchSetSamplingState(port, enable ? SCE_TOUCH_SAMPLING_STATE_START : SCE_TOUCH_SAMPLING_STATE_STOP);
    sceClibPrintf("%d %d %d %d %d", port, _panel_info[port].minAaX, _panel_info[port].maxAaX, _panel_info[port].minDispX, _panel_info[port].maxDispX);
    sceClibPrintf("%d %d %d %d %d", port, _panel_info[port].minAaY, _panel_info[port].maxAaY, _panel_info[port].minDispY, _panel_info[port].maxDispY);
}

void VitaTouch::Update()
{
    ImGuiIO &io = ImGui::GetIO();

    for (int port = 0; port < SCE_TOUCH_PORT_MAX_NUM; port++)
    {
        if (_enabled[port])
        {
            SceTouchData data{0};
            if (sceTouchPeek(port, &data, 1) >= SCE_OK && data.reportNum > 0)
            {
                float x, y;
                _ScaleCoord(data, _panel_info[port], &x, &y);

                io.AddMouseSourceEvent(ImGuiMouseSource_TouchScreen);
                io.AddMousePosEvent(x, y);

                if (_old_data[port].reportNum == 0)
                {
                    io.AddMouseSourceEvent(ImGuiMouseSource_TouchScreen);
                    io.AddMouseButtonEvent(ImGuiMouseButton_Left, 1);
                }
            }
            else if (_old_data[port].reportNum > 0)
            {
                io.AddMouseSourceEvent(ImGuiMouseSource_TouchScreen);
                io.AddMouseButtonEvent(ImGuiMouseButton_Left, 0);
            }

            memcpy(&_old_data[port], &data, sizeof(SceTouchData));
        }
    }
}

void VitaTouch::_ScaleCoord(const SceTouchData &data, const SceTouchPanelInfo &info, float *x, float *y)
{
    *x = ((float)(data.report->x - info.minAaX)) * VITA_WIDTH / (info.maxAaX - info.minAaX);
    *y = ((float)(data.report->y - info.minAaY)) * VITA_HEIGHT / (info.maxAaY - info.minAaY);
}