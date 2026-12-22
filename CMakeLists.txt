cmake_minimum_required(VERSION 3.20)
project(RenderStudy LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# 모든 실행 파일을 한 폴더에 모은다: build/bin/<구성>/
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

if(MSVC)
    add_compile_options(/W4 /utf-8 /permissive-)
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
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
        target_compile_definitions(${name}_headless PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    endif()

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

        # 창 제목에 쓸 문자열 (한글이 있어 컴파일 옵션 대신 헤더로 넘긴다)
        file(GENERATE OUTPUT ${CMAKE_BINARY_DIR}/generated/${name}/study_info.h
            CONTENT "#pragma once\n#define STUDY_TITLE \"${name}\"\n#define STUDY_KEYS \"${keys}\"\n")
        foreach(t ${name}_software ${name}_dx11)
            study_win32_defaults(${t})
            target_include_directories(${t} PRIVATE ${CMAKE_BINARY_DIR}/generated/${name})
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
study_step(S8 S8_Mipmap        "1 Point / 2 Bilinear / 3 Trilinear / 4 비등방성 / M 밉 레벨 색 / Space 정지")
study_step(S9 S9_Obj           "방향키,W/S 카메라 / R 감김 그대로 / F 와이어프레임 / B 법선 보기")
study_step(S10 S10_Diffuse      "방향키,W/S 카메라 / B 법선 보기 / X 비균등 스케일 / M 잘못된 법선 행렬 / H 정규화 빼기")
study_step(S11 S11_Specular     "방향키,W/S 카메라 / G Gouraud / P Phong / O 스페큘러 끄기")
study_step(S12 S12_ShadowPass   "방향키,W/S 카메라 / B 광원 상자 크게")
study_step(S13 S13_Shadow       "방향키,W/S 카메라 / 1 bias 0 / 2 보통 / 3 과다 / P PCF 끄기 / B 광원 상자 크게 / A 앰비언트도 가리기")

# 모델 파일을 실행 파일 옆 assets/로 복사
add_custom_target(study_assets ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:S9_headless>/assets)
foreach(step S9 S10 S11 S12 S13)
    foreach(kind headless software dx11)
        if(TARGET ${step}_${kind})
            add_dependencies(${step}_${kind} study_assets)
        endif()
    endforeach()
endforeach()
