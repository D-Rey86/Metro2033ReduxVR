cmake_minimum_required(VERSION 3.24)
project(MetroVRLauncher LANGUAGES CXX)

if(NOT WIN32 OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "Metro 2033 Redux VR requires Windows x64")
endif()

add_executable(MetroVRLauncher WIN32 Launcher.cpp)
set_target_properties(MetroVRLauncher PROPERTIES OUTPUT_NAME "Metro 2033 Redux VR")
target_link_libraries(MetroVRLauncher PRIVATE advapi32 shell32)

add_library(MetroVRDispatch SHARED OpenVRDispatch.cpp)
set_target_properties(MetroVRDispatch PROPERTIES OUTPUT_NAME openvr_api)
target_include_directories(MetroVRDispatch PRIVATE ../../ThirdParty/openvr/headers)
target_compile_definitions(MetroVRDispatch PRIVATE VR_API_EXPORT)
target_link_libraries(MetroVRDispatch PRIVATE advapi32)

foreach(target MetroVRLauncher MetroVRDispatch)
    target_compile_features(${target} PRIVATE cxx_std_17)
    target_compile_definitions(${target} PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
    set_target_properties(${target} PROPERTIES MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endforeach()
