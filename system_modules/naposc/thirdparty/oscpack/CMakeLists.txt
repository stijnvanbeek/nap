project(oscpack)

# static target
file(GLOB oscpack_sources
        ${CMAKE_CURRENT_SOURCE_DIR}/source/osc/*.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/source/ip/*.cpp
)
if (WIN32)
    list(APPEND oscpack_sources ${CMAKE_CURRENT_SOURCE_DIR}/source/ip/win32/NetworkingUtils.cpp)
    list(APPEND oscpack_sources ${CMAKE_CURRENT_SOURCE_DIR}/source/ip/win32/UdpSocket.cpp)
else()
    list(APPEND oscpack_sources ${CMAKE_CURRENT_SOURCE_DIR}/source/ip/posix/NetworkingUtils.cpp)
    list(APPEND oscpack_sources ${CMAKE_CURRENT_SOURCE_DIR}/source/ip/posix/UdpSocket.cpp)
endif()

add_library(oscpack_static STATIC ${oscpack_sources})
if (WIN32)
    target_link_libraries(oscpack_static PUBLIC Ws2_32 winmm)
endif()
target_include_directories(oscpack_static PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/source)
