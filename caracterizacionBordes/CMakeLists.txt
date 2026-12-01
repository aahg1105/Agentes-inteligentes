cmake_minimum_required(VERSION 3.16)
project(caracterizacionBordes LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Official Windows OpenCV build (MSVC). Override with -DOpenCV_DIR=... if needed.
if(NOT OpenCV_DIR)
    set(OpenCV_DIR "C:/opencv/build")
endif()

find_package(OpenCV REQUIRED)

add_executable(caracterizacionBordes
    main.cpp
    comp.cpp
)

target_include_directories(caracterizacionBordes PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(caracterizacionBordes PRIVATE ${OpenCV_LIBS})

if(WIN32)
    file(GLOB OPENCV_DLLS "${OpenCV_DIR}/x64/vc16/bin/*.dll")
    foreach(dll ${OPENCV_DLLS})
        add_custom_command(TARGET caracterizacionBordes POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${dll}"
                $<TARGET_FILE_DIR:caracterizacionBordes>
        )
    endforeach()
endif()
