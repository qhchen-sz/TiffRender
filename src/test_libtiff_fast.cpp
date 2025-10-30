#include <opencv2/opencv.hpp>
#include <iostream>
#include <chrono>
#include <filesystem> // C++17
#include <thread>
#include <future>

namespace fs = std::filesystem;
struct imgpara {
    unsigned char* data;  // 指针
    int wid;              // 宽度
    int hei;              // 高度
    int type;             // OpenCV 图像类型（如 CV_8UC1）
    int step;             // 每行字节数
};

// ⚡ 启用 OpenCL 和 SIMD 优化
void enableOptimizations() {
    cv::setUseOptimized(true);          // 启用优化
    //cv::ocl::setUseOpenCL(true);        // 如果可用则启用 OpenCL
}


imgpara MatToImgPara(cv::Mat& mat) {
    imgpara para;
    para.data = mat.data;
    para.wid = mat.cols;
    para.hei = mat.rows;
    para.type = mat.type();
    para.step = static_cast<int>(mat.step);  // 一般是 cols * elemSize()

    return para;
}

void process_image(const std::string& height_path, const std::string& gray_path, const std::string& save_path) {
    enableOptimizations();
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


    imgpara heightPara = MatToImgPara(height_raw);
    imgpara grayPara = MatToImgPara(gray_raw);

    // 打印信息以验证
    std::cout << "Height Image: "
        << " size = " << heightPara.wid << "x" << heightPara.hei
        << ", type = " << heightPara.type
        << ", step = " << heightPara.step << std::endl;

    std::cout << "Gray Image: "
        << " size = " << grayPara.wid << "x" << grayPara.hei
        << ", type = " << grayPara.type
        << ", step = " << grayPara.step << std::endl;


    //查看图像类型
    std::cout << "height_raw.type(): " << height_raw.type() << std::endl;
    std::cout << "gray_raw.type(): " << gray_raw.type() << std::endl;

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
    std::cout << "gray_bgr.type(): " << gray_bgr.type() << std::endl;
    //// 保存图像
    //cv::imwrite(save_path, gray_bgr);

    auto end = std::chrono::high_resolution_clock::now();
    std::cout << "Processed in "
              << std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count()
              << " ms\n";
}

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
