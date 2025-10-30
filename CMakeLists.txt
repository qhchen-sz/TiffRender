cmake_minimum_required(VERSION 3.10)
project(TIFFRender)

# 设置 C++ 标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_PREFIX_PATH ${CMAKE_PREFIX_PATH} "D:/software/opencv-4.8.0/build")

# 查找 OpenCV
find_package(OpenCV REQUIRED)


set(INCLUDE_DIRS
"D:/software/opencv-4.8.0/build/include"
)
include_directories(${INCLUDE_DIRS})
# # 包含头文件路径
# include_directories(${OpenCV_INCLUDE_DIRS})

# 查找 tiff
find_package(TIFF REQUIRED)

# 源文件
add_executable(test_tiff src/test.cpp)
if(TIFF_FOUND)
    target_link_libraries(test_tiff PRIVATE TIFF::TIFF)
endif()

# 链接 OpenCV 库
target_link_libraries(test_tiff PRIVATE ${OpenCV_LIBS})


# 源文件
add_executable(test_libtiff src/test_libtiff.cpp)
if(TIFF_FOUND)
    target_link_libraries(test_libtiff PRIVATE TIFF::TIFF)
endif()
# 链接 OpenCV 库
target_link_libraries(test_libtiff PRIVATE ${OpenCV_LIBS})

# 源文件
add_executable(test_libtiff_fast src/test_libtiff_fast.cpp)
if(TIFF_FOUND)
    target_link_libraries(test_libtiff_fast PRIVATE TIFF::TIFF)
endif()
# 链接 OpenCV 库
target_link_libraries(test_libtiff_fast PRIVATE ${OpenCV_LIBS})

# 源文件
add_executable(test_libtiff_cuda src/test_libtiff_cuda.cpp)
if(TIFF_FOUND)
    target_link_libraries(test_libtiff_cuda PRIVATE TIFF::TIFF)
endif()
# 链接 OpenCV 库
target_link_libraries(test_libtiff_cuda PRIVATE ${OpenCV_LIBS})

# Windows 下的字符集设置（可选）
if (WIN32)
    add_definitions(-DUNICODE -D_UNICODE)
endif()
