#include <opencv2/opencv.hpp>
#include <iostream>
#include <chrono>
#include <filesystem> // C++17
#include <thread>
#include <future>
//#include <opencv2/cudaimgproc.hpp>
//#include <opencv2/cudaarithm.hpp>
//#include <opencv2/cudacodec.hpp>

namespace fs = std::filesystem;


// ⚡ 启用 OpenCL 和 SIMD 优化
void enableOptimizations() {
    cv::setUseOptimized(true);          // 启用优化
    //cv::ocl::setUseOpenCL(true);        // 如果可用则启用 OpenCL
}

void process_image(const std::string& height_path, const std::string& gray_path, const std::string& save_path) {
    //enableOptimizations();
    int cuda_devices = cv::cuda::getCudaEnabledDeviceCount();
    if (cuda_devices == 0) {
        std::cout << "OpenCV 未启用 CUDA 或未检测到支持 CUDA 的 GPU 设备\n";
    }
    else {
        std::cout << " 检测到 " << cuda_devices << " 个 CUDA 设备，OpenCV 支持 CUDA\n";
    }
    auto start = std::chrono::high_resolution_clock::now();

    auto t1 = std::chrono::high_resolution_clock::now();
    // 🚀 并行异步读取图像
    auto future_height = std::async(std::launch::async, [&]() {
        return cv::imread(height_path, cv::IMREAD_UNCHANGED | cv::IMREAD_ANYDEPTH);
        });

    auto future_gray = std::async(std::launch::async, [&]() {
        return cv::imread(gray_path, cv::IMREAD_GRAYSCALE);
        });

    //method1、 多线程获取图像
    cv::Mat height_raw = future_height.get();
    cv::Mat gray_raw = future_gray.get();
    auto t2 = std::chrono::high_resolution_clock::now();
    std::cout << "Reading image in  "
        << std::chrono::duration_cast<std::chrono::milliseconds>(t2 - t1).count()
        << " ms\n";

    //method2、分别读取图像
    //// 读取高度图并转换为 float
    //cv::Mat height_raw = cv::imread(height_path, cv::IMREAD_UNCHANGED | cv::IMREAD_ANYDEPTH);
    //if (height_raw.empty()) {
    //    std::cerr << "无法读取高度图: " << height_path << "\n";
    //    return;
    //}
    //// 读取灰度图并缩放（如有必要）
    //cv::Mat gray = cv::imread(gray_path, cv::IMREAD_GRAYSCALE);
    //if (gray.empty()) {
    //    std::cerr << "无法读取灰度图: " << gray_path << "\n";
    //    return;
    //}
    if (height_raw.empty() || gray_raw.empty()) {
        std::cerr << "图像读取失败！\n";
        return;
    }
    //first version
    //cv::Mat height_32f;
    //height_raw.convertTo(height_32f, CV_32F);

    //// 快速归一化到 0~1，并直接转换为 8U
    //double minVal, maxVal;
    //cv::minMaxLoc(height_32f, &minVal, &maxVal);
    //float scale = 255.0f / static_cast<float>(maxVal - minVal);
    //cv::Mat height_8u;
    //height_32f.convertTo(height_8u, CV_8U, scale, -minVal * scale);
    
    //fast version 
        // ⏱ 高速转换并归一化为 8U
    double minVal, maxVal;
    cv::minMaxLoc(height_raw, &minVal, &maxVal);
    float scale = 255.0f / static_cast<float>(maxVal - minVal);
    cv::Mat height_8u;
    height_raw.convertTo(height_8u, CV_8U, scale, -minVal * scale);

    // 生成伪彩色图
    cv::Mat height_color;
    cv::applyColorMap(height_8u, height_color, cv::COLORMAP_JET);



    if (gray_raw.size() != height_color.size()) {
        cv::resize(gray_raw, gray_raw, height_color.size(), 0, 0, cv::INTER_AREA);
    }

    // 转换为 BGR
    cv::Mat gray_bgr;
    cv::cvtColor(gray_raw, gray_bgr, cv::COLOR_GRAY2BGR);

    // 混合图像（直接覆盖为避免额外内存分配）
    cv::addWeighted(gray_bgr, 0.4, height_color, 0.6, 0, gray_bgr);

    //// 保存图像
    //cv::imwrite(save_path, gray_bgr);

    auto end = std::chrono::high_resolution_clock::now();
    std::cout << "Processed in "
              << std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count()
              << " ms\n";
}

//void process_image_cuda(const std::string& height_path, const std::string& gray_path, const std::string& save_path) {
//    auto start = std::chrono::high_resolution_clock::now();
//    // 🔄 并发加载图像到 CPU 内存
//    auto future_height = std::async(std::launch::async, [&]() {
//        return cv::imread(height_path, cv::IMREAD_UNCHANGED | cv::IMREAD_ANYDEPTH);
//    });
//    auto future_gray = std::async(std::launch::async, [&]() {
//        return cv::imread(gray_path, cv::IMREAD_GRAYSCALE);
//    });
//
//    // 📥 获取图像数据
//    cv::Mat height_raw = future_height.get();
//    cv::Mat gray_raw = future_gray.get();
//
//    if (height_raw.empty() || gray_raw.empty()) {
//        std::cerr << "读取图像失败！" << std::endl;
//        return;
//    }
//
//    // 检查图像是否为16位或32位深度
//    if (height_raw.depth() != CV_16U && height_raw.depth() != CV_32F) {
//        std::cerr << "高度图应为16位或32位图像！" << std::endl;
//        return;
//    }
//
//    // 🎯 转 float32（在CPU上，CUDA暂不支持所有格式转换）
//    cv::Mat height_float;
//    height_raw.convertTo(height_float, CV_32F);
//
//    // 🎯 手动归一化高度图（CPU）→ 8U
//    double minVal, maxVal;
//    cv::minMaxLoc(height_float, &minVal, &maxVal);
//    float scale = 255.0f / static_cast<float>(maxVal - minVal);
//    cv::Mat height_8u;
//    height_float.convertTo(height_8u, CV_8U, scale, -minVal * scale);
//
//    // 📤 将图像上传到 GPU
//    cv::cuda::GpuMat d_height_8u(height_8u);
//    cv::cuda::GpuMat d_gray(gray_raw);
//
//    // 🎨 applyColorMap (CUDA)
//    cv::cuda::GpuMat d_color;
//    cv::cuda::applyColorMap(d_height_8u, d_color, cv::COLORMAP_JET);
//
//    // ✅ 尺寸对齐（GPU）
//    if (d_gray.size() != d_color.size()) {
//        cv::cuda::GpuMat d_resized;
//        cv::cuda::resize(d_gray, d_resized, d_color.size(), 0, 0, cv::INTER_AREA);
//        d_gray = d_resized;
//    }
//
//    // 🎨 灰度转 BGR（CUDA）
//    cv::cuda::GpuMat d_gray_bgr;
//    cv::cuda::cvtColor(d_gray, d_gray_bgr, cv::COLOR_GRAY2BGR);
//
//    // 💡 混合图像（addWeighted）CUDA
//    cv::cuda::GpuMat d_blended;
//    cv::cuda::addWeighted(d_gray_bgr, 0.4, d_color, 0.6, 0.0, d_blended);
//
//    // ⬇️ 下载到 CPU
//    cv::Mat result;
//    d_blended.download(result);
//
//    // 💾 保存结果
//    // cv::imwrite(save_path, result);
//
//    auto end = std::chrono::high_resolution_clock::now();
//    std::cout << "Processed with CUDA in "
//              << std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count()
//              << " ms" << std::endl;
//}

int main() {
    
    std::string folder = "C:/Users/Administrator/Desktop/RCornerTiffs/split_images"; // 修改为你的路径
    std::string save_folder = "C:/Users/Administrator/Desktop/dgh_results2/";
    for (const auto& entry : fs::directory_iterator(folder)) {
        std::string path = entry.path().string();

        // 判断是否为高度图
        if (path.find("Height") != std::string::npos && entry.path().extension() == ".tiff") {
            std::string baseName = entry.path().stem().string(); // 不含扩展名
            std::string grayPath = entry.path().parent_path().string() + "/" + baseName;
            std::string grayFile = grayPath;
            // 替换 "Height" 为 "Gray"
            size_t pos = grayFile.find("Height");
            if (pos != std::string::npos)
                grayFile.replace(pos, 6, "Gray");

            grayFile += ".tiff";

            std::cout << "processing: " << path << std::endl;
            std::cout << "processing:" << grayFile << std::endl;
            // 路径自行替换
            //std::string height_path = "C:\\Users\\Administrator\\Desktop\\HeightImage.tiff";
            //std::string gray_path = "C:\\Users\\Administrator\\Desktop\\GrayImage.tiff";
            std::string height_path = path;
            std::string gray_path = grayFile;
            std::string save_path = save_folder + baseName + ".png";

            process_image(height_path, gray_path, save_path);
        }
    }
    return 0;
}
