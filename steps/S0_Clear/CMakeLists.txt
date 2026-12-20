# S0 · 창과 화면 지우기

# 소프트웨어 렌더러 코어: OS와 무관한 순수 C++
add_library(S0_software_core STATIC software/Framebuffer.cpp)
target_include_directories(S0_software_core PUBLIC software common)

# 창 없이 이미지 파일로 출력 (모든 OS)
add_executable(S0_software_headless software/main_headless.cpp)
target_link_libraries(S0_software_headless PRIVATE S0_software_core)

if(WIN32)
    # DX11
    add_executable(S0_dx11 WIN32 dx11/main.cpp)
    target_include_directories(S0_dx11 PRIVATE common)
    target_link_libraries(S0_dx11 PRIVATE d3d11 dxgi)
    study_win32_defaults(S0_dx11)

    # 소프트웨어 렌더러, Windows 창 출력
    add_executable(S0_software WIN32 software/main_win32.cpp)
    target_link_libraries(S0_software PRIVATE S0_software_core gdi32)
    study_win32_defaults(S0_software)
endif()
