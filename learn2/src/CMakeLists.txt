add_executable(main main.cpp)
#============================================================
set(OpenCV_DIR "/usr/local/opencv-custom/lib/cmake/opencv4")
#============================================================
find_package(OpenCV REQUIRED)
target_link_libraries(main ${OpenCV_LIBS})