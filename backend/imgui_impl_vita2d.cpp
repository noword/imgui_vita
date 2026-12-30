#include <vitasdk.h>
#include <vita2d.h>
#include "imgui.h"
#include "imgui_impl_vita2d.h"
#include "imgui_vita_touch.h"
#include "imgui_vita_gamepad.h"

extern SceGxmProgram imgui_v_cg;
extern SceGxmProgram imgui_f_cg;

// #define DEBUG
#ifdef DEBUG
#define LOG sceClibPrintf
#else
#define LOG
#endif

#define VITA2D_VERTEX_SIZE sizeof(vita2d_texture_vertex)

#define VITA_WIDTH 960
#define VITA_HEIGHT 544

#define LEFT 0.f
#define RIGHT VITA_WIDTH
#define TOP 0.f
#define BOTTOM VITA_HEIGHT
#define NEAR 0.f
#define FAR 1.f

static const float OrthoProjMatrix[16] = {2.0f / (RIGHT - LEFT), 0.f, 0.f, 0.f,
                                          0.f, 2.0f / (TOP - BOTTOM), 0.f, 0.f,
                                          0.f, 0.f, -2.0f / (FAR - NEAR), 0.f,
                                          -(RIGHT + LEFT) / (RIGHT - LEFT), -(TOP + BOTTOM) / (TOP - BOTTOM), (FAR + NEAR) / (FAR - NEAR), 1.f};

struct ImGui_ImplVita2D_Data
{
    SceGxmShaderPatcherId vertex_shader_id;
    SceGxmShaderPatcherId fragment_shader_id;
    SceGxmVertexProgram *vertex_program;
    SceGxmFragmentProgram *fragment_program;
    const SceGxmProgramParameter *wvp;
    VitaTouch touch;
    VitaGamepad gamepad;
};

static ImGui_ImplVita2D_Data bd{0};

static void ImGui_ImplVita2D_DestroyTexture(ImTextureData *tex);

bool ImGui_ImplVita2D_CreateDeviceObjects()
{
    if (sceGxmProgramCheck(&imgui_v_cg) != SCE_OK ||
        sceGxmShaderPatcherRegisterProgram(vita2d_get_shader_patcher(), &imgui_v_cg, &bd.vertex_shader_id) != SCE_OK)
        IM_ASSERT("error on register vertex program");

    if (sceGxmProgramCheck(&imgui_f_cg) != SCE_OK ||
        sceGxmShaderPatcherRegisterProgram(vita2d_get_shader_patcher(), &imgui_f_cg, &bd.fragment_shader_id) != SCE_OK)
        IM_ASSERT("error on register fragment program");

    const SceGxmProgramParameter *pos_attr = sceGxmProgramFindParameterByName(&imgui_v_cg, "aPosition");
    const SceGxmProgramParameter *tex_coord_attr = sceGxmProgramFindParameterByName(&imgui_v_cg, "aTexcoord");
    const SceGxmProgramParameter *color_attr = sceGxmProgramFindParameterByName(&imgui_v_cg, "aColor");
    bd.wvp = sceGxmProgramFindParameterByName(&imgui_v_cg, "wvp");

    SceGxmVertexAttribute textureVertexAttributes[3];
    SceGxmVertexStream textureVertexStreams[1];

    /* x,y,z: 3 float 32 bits */
    textureVertexAttributes[0].streamIndex = 0;
    textureVertexAttributes[0].offset = 0;
    textureVertexAttributes[0].format = SCE_GXM_ATTRIBUTE_FORMAT_F32;
    textureVertexAttributes[0].componentCount = 2; // (x, y)
    textureVertexAttributes[0].regIndex = sceGxmProgramParameterGetResourceIndex(pos_attr);

    /* u,v: 2 floats 32 bits */
    textureVertexAttributes[1].streamIndex = 0;
    textureVertexAttributes[1].offset = 8; // (x, y) * 4 = 12 bytes
    textureVertexAttributes[1].format = SCE_GXM_ATTRIBUTE_FORMAT_F32;
    textureVertexAttributes[1].componentCount = 2; // (u, v)
    textureVertexAttributes[1].regIndex = sceGxmProgramParameterGetResourceIndex(tex_coord_attr);

    /* r,g,b,a: 4 int 8 bits */
    textureVertexAttributes[2].streamIndex = 0;
    textureVertexAttributes[2].offset = 16; // (x, y) * 4 + (u, v) * 4 = 20 bytes
    textureVertexAttributes[2].format = SCE_GXM_ATTRIBUTE_FORMAT_U8N;
    textureVertexAttributes[2].componentCount = 4; // (r, g, b, a)
    textureVertexAttributes[2].regIndex = sceGxmProgramParameterGetResourceIndex(color_attr);

    // 16 bit (short) indices
    textureVertexStreams[0].stride = sizeof(ImDrawVert);
    textureVertexStreams[0].indexSource = SCE_GXM_INDEX_SOURCE_INDEX_16BIT;

    if (sceGxmShaderPatcherCreateVertexProgram(vita2d_get_shader_patcher(),
                                               bd.vertex_shader_id,
                                               textureVertexAttributes,
                                               3,
                                               textureVertexStreams,
                                               1,
                                               &bd.vertex_program) != SCE_OK)
        IM_ASSERT("error on create vertex program");

    static SceGxmBlendInfo blend_info{
        SCE_GXM_COLOR_MASK_ALL,                   // uint8_t colorMask
        SCE_GXM_BLEND_FUNC_ADD,                   // uint8_t colorFunc
        SCE_GXM_BLEND_FUNC_ADD,                   // uint8_t alphaFunc
        SCE_GXM_BLEND_FACTOR_SRC_ALPHA,           // uint8_t colorSrc
        SCE_GXM_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA, // uint8_t colorDst
        SCE_GXM_BLEND_FACTOR_SRC_ALPHA,           // uint8_t alphaSrc
        SCE_GXM_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA, // uint8_t alphaDst
    };

    if (sceGxmShaderPatcherCreateFragmentProgram(vita2d_get_shader_patcher(),
                                                 bd.fragment_shader_id,
                                                 SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4,
                                                 SCE_GXM_MULTISAMPLE_NONE,
                                                 &blend_info,
                                                 &imgui_f_cg,
                                                 &bd.fragment_program) != SCE_OK)
        IM_ASSERT("error on create fragment program");

    return true;
}

void ImGui_ImplVita2D_DestroyDeviceObjects()
{
    sceGxmShaderPatcherReleaseFragmentProgram(vita2d_get_shader_patcher(), bd.fragment_program);
    sceGxmShaderPatcherReleaseVertexProgram(vita2d_get_shader_patcher(), bd.vertex_program);

    sceGxmShaderPatcherUnregisterProgram(vita2d_get_shader_patcher(), bd.fragment_shader_id);
    sceGxmShaderPatcherUnregisterProgram(vita2d_get_shader_patcher(), bd.vertex_shader_id);

    for (ImTextureData *tex : ImGui::GetPlatformIO().Textures)
        if (tex->RefCount == 1)
            ImGui_ImplVita2D_DestroyTexture(tex);
}

void ImGui_ImplVita2D_Init()
{
    ImGuiIO &io = ImGui::GetIO();
    IMGUI_CHECKVERSION();

    io.BackendRendererName = "imgui_impl_vita2d";
    io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures | ImGuiBackendFlags_HasGamepad;

    ImGuiPlatformIO &platform_io = ImGui::GetPlatformIO();
    platform_io.Renderer_TextureMaxWidth = platform_io.Renderer_TextureMaxHeight = 2048;

    bd.gamepad.Init();

    int has_cross_confirm;
    sceAppUtilSystemParamGetInt(SCE_SYSTEM_PARAM_ID_ENTER_BUTTON, (int *)&has_cross_confirm);
    if (has_cross_confirm)
        bd.gamepad.SetSwapXO(true);
}

void ImGui_ImplVita2D_Shutdown()
{
    ImGui_ImplVita2D_DestroyDeviceObjects();

    ImGuiIO &io = ImGui::GetIO();
    io.BackendRendererName = nullptr;
    io.BackendRendererUserData = nullptr;
    io.BackendFlags &= ~ImGuiBackendFlags_RendererHasTextures;

    ImGuiPlatformIO &platform_io = ImGui::GetPlatformIO();
    platform_io.ClearRendererHandlers();
    memset(&bd, 0, sizeof(bd));
}

void ImGui_ImplVita2D_UpdateTexture(ImTextureData *tex)
{

    switch ((tex->Status))
    {
    case ImTextureStatus_WantCreate:
    {
        LOG("ImTextureStatus_WantCreate");
        LOG("%d %d %p %x", tex->Width, tex->Height, tex->GetPixels(), tex->GetSizeInBytes());
        IM_ASSERT(tex->TexID == ImTextureID_Invalid && tex->BackendUserData == nullptr);
        IM_ASSERT(tex->Format == ImTextureFormat_RGBA32);

        vita2d_texture *texture = vita2d_create_empty_texture(tex->Width, tex->Height);
        memcpy(vita2d_texture_get_datap(texture), tex->GetPixels(), tex->GetSizeInBytes());

        tex->SetTexID((ImTextureID)texture);
        tex->SetStatus(ImTextureStatus_OK);
    }
    break;

    case ImTextureStatus_WantUpdates:
    {
        LOG("ImTextureStatus_WantUpdates");
        for (ImTextureRect &r : tex->Updates)
        {
            const int row_pitch = tex->Width * tex->BytesPerPixel;
            const int src_pitch = r.w * tex->BytesPerPixel;

            char *out_p = (char *)vita2d_texture_get_datap((vita2d_texture *)tex->TexID) + row_pitch * r.y + src_pitch;
            char *src_p = (char *)tex->GetPixelsAt(r.x, r.y);

            for (int y = 0; y < r.h; y++)
            {
                memcpy(out_p, src_p, src_pitch);
                out_p += row_pitch;
                src_p += row_pitch;
            }
        }
        tex->SetStatus(ImTextureStatus_OK);
    }
    break;

    case ImTextureStatus_WantDestroy:
        LOG("ImTextureStatus_WantDestroy");
        ImGui_ImplVita2D_DestroyTexture(tex);
        break;

    default:
        break;
    }
}

static void ImGui_ImplVita2D_DestroyTexture(ImTextureData *tex)
{
    vita2d_free_texture((vita2d_texture *)tex->TexID);
    tex->SetTexID(ImTextureID_Invalid);
    tex->SetStatus(ImTextureStatus_Destroyed);
}

void ImGui_ImplVita2D_NewFrame()
{
    if (!bd.fragment_program)
        if (!ImGui_ImplVita2D_CreateDeviceObjects())
            IM_ASSERT(0 && "ImGui_ImplVita2D_CreateDeviceObjects() failed!");

    ImGuiIO &io = ImGui::GetIO();
    io.DisplaySize = ImVec2((float)VITA_WIDTH, (float)VITA_HEIGHT);

    bd.touch.Update();
    bd.gamepad.Update();
}

void ImGui_ImplVita2D_RenderDrawData(ImDrawData *draw_data)
{
    int fb_width = (int)(draw_data->DisplaySize.x * draw_data->FramebufferScale.x + 0.5f);
    int fb_height = (int)(draw_data->DisplaySize.y * draw_data->FramebufferScale.y + 0.5f);
    if (fb_width <= 0 || fb_height <= 0)
        return;

    ImGuiIO &io = ImGui::GetIO();
    draw_data->ScaleClipRects(io.DisplayFramebufferScale);

    if (draw_data->Textures != nullptr)
        for (ImTextureData *tex : *draw_data->Textures)
            if (tex->Status != ImTextureStatus_OK)
                ImGui_ImplVita2D_UpdateTexture(tex);

    SceGxmContext *vita2d_context = vita2d_get_context();
    vita2d_enable_clipping();
    for (const ImDrawList *draw_list : draw_data->CmdLists)
    {

        const auto vtx_buffer = draw_list->VtxBuffer.Data;
        const auto vtx_size = draw_list->VtxBuffer.Size;
        const auto idx_buffer = draw_list->IdxBuffer.Data;
        const auto idx_size = draw_list->IdxBuffer.Size;

        void *vertices = vita2d_pool_memalign(vtx_size * VITA2D_VERTEX_SIZE, VITA2D_VERTEX_SIZE);
        memcpy(vertices, vtx_buffer, vtx_size * VITA2D_VERTEX_SIZE);

        static_assert(sizeof(ImDrawIdx) == 2);
        auto indices = (uint16_t *)vita2d_pool_memalign(idx_size * sizeof(ImDrawIdx), sizeof(void *));
        memcpy(indices, idx_buffer, idx_size * sizeof(ImDrawIdx));

        for (int cmd_i = 0; cmd_i < draw_list->CmdBuffer.Size; cmd_i++)
        {
            const ImDrawCmd *pcmd = &draw_list->CmdBuffer[cmd_i];
            if (pcmd->UserCallback != nullptr)
            {
                pcmd->UserCallback(draw_list, pcmd);
            }
            else
            {
                vita2d_set_clip_rectangle((int)pcmd->ClipRect.x, (int)pcmd->ClipRect.y, (int)pcmd->ClipRect.z, (int)pcmd->ClipRect.w);
                sceGxmSetVertexProgram(vita2d_context, bd.vertex_program);
                sceGxmSetFragmentProgram(vita2d_context, bd.fragment_program);

                sceGxmSetVertexStream(vita2d_context, 0, vertices);

                void *vertex_wvp_buffer;
                sceGxmReserveVertexDefaultUniformBuffer(vita2d_context, &vertex_wvp_buffer);
                sceGxmSetUniformDataF(vertex_wvp_buffer, bd.wvp, 0, 16, OrthoProjMatrix);

                sceGxmSetFragmentTexture(vita2d_context, 0, &((vita2d_texture *)pcmd->GetTexID())->gxm_tex);
                sceGxmDraw(vita2d_context, SCE_GXM_PRIMITIVE_TRIANGLES, SCE_GXM_INDEX_FORMAT_U16, indices, pcmd->ElemCount);
            }
            indices += pcmd->ElemCount;
        }
    }
    vita2d_disable_clipping();
}

void ImGui_ImplVita2D_UseFrontTouch(bool val)
{
    bd.touch.EnableFront(val);
}

void ImGui_ImplVita2D_UseRearTouch(bool val)
{
    bd.touch.EnableRear(val);
}

void ImGui_ImplVita2D_MouseStickUsage(bool val)
{
    bd.gamepad.SetMousestickUsage(val);
}

void ImGui_ImplVita2D_GamepadUsage(bool val)
{
    bd.gamepad.SetUsage(val);
}

void ImGui_ImplVita2D_DisableButtons(unsigned int buttons)
{
    bd.gamepad.SetDisableButtons(buttons);
}

void ImGui_ImplVita2D_SwapXO(bool val)
{
    bd.gamepad.SetSwapXO(val);
}
