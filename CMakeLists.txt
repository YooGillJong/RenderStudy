cmake_minimum_required(VERSION 3.20)
project(RenderStudy LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# 모든 실행 파일을 한 폴더에 모은다: build/bin/<구성>/
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

if(MSVC)
    add_compile_options(/W4 /utf-8 /permissive-)
else()
    add_compile_options(-Wall -Wextra)
endif()

# Win32 실행 파일 공통 설정
function(study_win32_defaults target)
    target_compile_definitions(${target} PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
    if(MINGW)
        target_link_options(${target} PRIVATE -municode -static)
    endif()
    if(MSVC)
        set_target_properties(${target} PROPERTIES VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:${target}>")
    endif()
endfunction()

# 한 단계 = steps/<폴더>. scene.h는 두 백엔드가 공유한다.
#   <이름>_dx11      dx11/main.cpp + dx11/<이름>.hlsl
#   <이름>_software  software/render.cpp (Windows 창)
#   <이름>_headless  software/render.cpp (이미지 파일, 모든 OS)
# keys는 창 제목에 보여줄 실험 키 안내다.
function(study_step name folder keys)
    set(dir ${CMAKE_SOURCE_DIR}/steps/${folder})
    set(common ${CMAKE_SOURCE_DIR}/common)

    add_executable(${name}_headless ${dir}/software/render.cpp
        ${common}/software/framebuffer.cpp ${common}/software/main_headless.cpp)
    target_include_directories(${name}_headless PRIVATE ${common} ${common}/software ${dir})

    if(WIN32)
        add_executable(${name}_software WIN32 ${dir}/software/render.cpp
            ${common}/software/framebuffer.cpp ${common}/software/main_win32.cpp ${common}/win32/run_app.cpp)
        target_include_directories(${name}_software PRIVATE ${common} ${common}/software ${dir})
        target_link_libraries(${name}_software PRIVATE gdi32)

        add_executable(${name}_dx11 WIN32 ${dir}/dx11/main.cpp ${dir}/dx11/${name}.hlsl
            ${common}/dx11/dx11_app.cpp ${common}/win32/run_app.cpp)
        set_source_files_properties(${dir}/dx11/${name}.hlsl PROPERTIES VS_TOOL_OVERRIDE "None" HEADER_FILE_ONLY ON)
        target_include_directories(${name}_dx11 PRIVATE ${common} ${common}/dx11 ${dir})
        target_link_libraries(${name}_dx11 PRIVATE d3d11 dxgi d3dcompiler)
        # 셰이더는 실행 중에 컴파일하므로 실행 파일 옆 shaders/로 복사한다
        add_custom_target(${name}_shader ALL
            COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:${name}_dx11>/shaders
            COMMAND ${CMAKE_COMMAND} -E copy_if_different ${dir}/dx11/${name}.hlsl $<TARGET_FILE_DIR:${name}_dx11>/shaders/)
        add_dependencies(${name}_dx11 ${name}_shader)

        foreach(t ${name}_software ${name}_dx11)
            study_win32_defaults(${t})
            target_compile_definitions(${t} PRIVATE STUDY_TITLE="${name}" STUDY_KEYS="${keys}")
        endforeach()
    endif()
endfunction()

add_subdirectory(steps/S0_Clear)
study_step(S1 S1_Triangle      "R 감김 뒤집기")
study_step(S2 S2_Interpolation "N 보간 끄기")
study_step(S3 S3_Transform     "방향키 이동 / O 곱 순서 / A 비율 보정 끄기")
study_step(S4 S4_Perspective   "방향키,W/S 카메라 / C 클리핑 끄기(소프트웨어)")
study_step(S5 S5_Depth         "방향키,W/S 카메라 / Z 깊이 테스트 끄기 / O 그리는 순서")
study_step(S6 S6_Culling       "방향키,W/S 카메라 / C 컬링 끄기 / F 와이어프레임 / N 큐브 안 / M 거울 / B 거울 보정")
study_step(S7 S7_Texture       "방향키,W/S 카메라 / P 원근 보정 끄기 / K CLAMP / G sRGB 무시")
