cmake_minimum_required(VERSION 3.12)

if(NOT CMAKE_GENERATOR MATCHES "Makefiles")
    message(FATAL_ERROR "run cmake with -G \"Unix Makefiles\"")
endif()

set(CMAKE_TOOLCHAIN_FILE "$ENV{VITASDK}/share/vita.toolchain.cmake" CACHE PATH "toolchain file")
include("$ENV{VITASDK}/share/vita.cmake" REQUIRED)

function(embed_binary FILE_PATH SYMBOL)
    get_filename_component(FILE_NAME ${FILE_PATH} NAME)
    get_filename_component(FILE_DIR ${FILE_PATH} DIRECTORY)
    string(REGEX REPLACE "[^a-zA-Z0-9]" "_" CLEAN_NAME ${FILE_NAME})
    set(OBJ_FILE ${CMAKE_CURRENT_BINARY_DIR}/${SYMBOL}.o)
    add_custom_command(
        OUTPUT ${OBJ_FILE}
        COMMAND ${CMAKE_LINKER} -r -b binary -o ${OBJ_FILE} ${FILE_NAME}
        COMMAND ${CMAKE_OBJCOPY} ${OBJ_FILE} --redefine-sym _binary_${CLEAN_NAME}_start=${SYMBOL}
        WORKING_DIRECTORY ${FILE_DIR}
        DEPENDS ${FILE_PATH}
    )
endfunction()

project(imgui_vita)

find_program(CCACHE_PROGRAM ccache)

if(CCACHE_PROGRAM)
    set(CMAKE_CXX_COMPILER_LAUNCHER "${CCACHE_PROGRAM}")
    set(CMAKE_C_COMPILER_LAUNCHER "${CCACHE_PROGRAM}")
endif()

add_compile_options(
    -marm -march=armv7-a+simd -mfpu=neon -mfloat-abi=hard
    -mword-relocations -fno-optimize-sibling-calls -fsingle-precision-constant
    -ffast-math -ftree-vectorize -O3
    -mvectorize-with-neon-quad
    -fno-rtti -fno-exceptions
    -flto=auto -fno-fat-lto-objects
)
set(LTO_CACHE_DIR ${CMAKE_CURRENT_BINARY_DIR}/lto)
file(MAKE_DIRECTORY "${LTO_CACHE_DIR}")
set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -flto-incremental=\"${LTO_CACHE_DIR}\"")

set(IMGUI_PATH ${CMAKE_CURRENT_SOURCE_DIR}/imgui)
set(IMGUI_SRC
    ${IMGUI_PATH}/imgui.cpp
    ${IMGUI_PATH}/imgui_draw.cpp
    ${IMGUI_PATH}/imgui_tables.cpp
    ${IMGUI_PATH}/imgui_widgets.cpp)
set(IMGUI_DEMO_SRC ${IMGUI_PATH}/imgui_demo.cpp)

set(BACKEND_PATH ${CMAKE_CURRENT_SOURCE_DIR}/backend)
set(EXAMPLE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/example)

# --- vita2d ----
embed_binary(${BACKEND_PATH}/imgui_f_cg.gxp imgui_f_cg)
embed_binary(${BACKEND_PATH}/imgui_v_cg.gxp imgui_v_cg)
add_library(imgui_vita2d STATIC
    ${IMGUI_SRC}
    ${BACKEND_PATH}/imgui_impl_vita2d.cpp
    ${BACKEND_PATH}/imgui_vita_touch.cpp
    ${BACKEND_PATH}/imgui_vita_gamepad.cpp
    ${CMAKE_CURRENT_BINARY_DIR}/imgui_v_cg.o
    ${CMAKE_CURRENT_BINARY_DIR}/imgui_f_cg.o
)
target_include_directories(imgui_vita2d PRIVATE ${IMGUI_PATH} ${BACKEND_PATH})
target_compile_definitions(imgui_vita2d PRIVATE IMGUI_DISABLE_DEFAULT_SHELL_FUNCTIONS)

add_executable(imgui_vita2d_example ${IMGUI_DEMO_SRC} ${EXAMPLE_PATH}/vita2d_main.cpp)
target_include_directories(imgui_vita2d_example PRIVATE ${IMGUI_PATH} ${BACKEND_PATH})
target_link_libraries(imgui_vita2d_example PRIVATE
    imgui_vita2d
    vita2d
    SceDisplay_stub
    SceGxm_stub
    SceCommonDialog_stub
    SceAppMgr_stub
    SceTouch_stub
    SceCtrl_stub
    SceAppUtil_stub)

vita_create_self(eboot_vita2d.bin imgui_vita2d_example STRIPPED)
vita_create_vpk(imgui_vita2d_example.vpk IMGUIVT2D eboot_vita2d.bin)

# --- vitaGL ----
add_library(imgui_vitagl STATIC
    ${IMGUI_SRC}
    ${IMGUI_PATH}/backends/imgui_impl_opengl2.cpp
    ${BACKEND_PATH}/imgui_impl_vitagl.cpp
    ${BACKEND_PATH}/imgui_vita_touch.cpp
    ${BACKEND_PATH}/imgui_vita_gamepad.cpp)
target_include_directories(imgui_vitagl PRIVATE ${IMGUI_PATH}/backends ${IMGUI_PATH} ${BACKEND_PATH})
target_compile_definitions(imgui_vitagl PRIVATE IMGUI_DISABLE_DEFAULT_SHELL_FUNCTIONS)

add_executable(imgui_vitagl_example ${IMGUI_DEMO_SRC} ${EXAMPLE_PATH}/vitagl_main.cpp)
target_include_directories(imgui_vitagl_example PRIVATE ${IMGUI_PATH} ${BACKEND_PATH})
target_link_libraries(imgui_vitagl_example PRIVATE
    imgui_vitagl
    vitaGL
    mathneon
    taihen_stub
    vitashark
    SceDisplay_stub
    SceGxm_stub
    SceCommonDialog_stub
    SceAppMgr_stub
    SceTouch_stub
    SceCtrl_stub
    SceAppUtil_stub
    SceKernelDmacMgr_stub
    SceShaccCgExt
    SceShaccCg_stub)

vita_create_self(eboot_vitagl.bin imgui_vitagl_example STRIPPED)
vita_create_vpk(imgui_vitagl_example.vpk IMGUIVTGL eboot_vitagl.bin)