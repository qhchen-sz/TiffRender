#include <opencv2/opencv.hpp>
#include <iostream>
#include<chrono>
#include <filesystem> // C++17

namespace fs = std::filesystem;

int main() {

    std::string folder = "C:/Users/Administrator/Desktop/RCornerTiffs/split_images"; // 修改为你的路径
    std::string save_folder = "C:/Users/Administrator/Desktop/dgh_results/";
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
            auto start = std::chrono::high_resolution_clock::now();
            // 路径自行替换
            //std::string height_path = "C:\\Users\\Administrator\\Desktop\\HeightImage.tiff";
            //std::string gray_path = "C:\\Users\\Administrator\\Desktop\\GrayImage.tiff";
            std::string height_path = path;
            std::string gray_path = grayFile;

            // 读取高度图（16位或32位，保持原格式）
            auto t3 = std::chrono::high_resolution_clock::now();
            cv::Mat height_raw = cv::imread(height_path, cv::IMREAD_UNCHANGED);
            auto t4 = std::chrono::high_resolution_clock::now();
            auto duration2 = std::chrono::duration_cast<std::chrono::milliseconds>(t4 - t3);
            std::cout << "time passed read : " << duration2.count() << " ms" << std::endl;
            if (height_raw.empty()) {
                std::cerr << "无法读取高度图\n";
                return -1;
            }

            // 转换为 float 类型便于归一化
            cv::Mat height_float;
            height_raw.convertTo(height_float, CV_32F);

            // 归一化高度图到 [0, 1]
            cv::Mat height_norm;
            cv::normalize(height_float, height_norm, 0.0f, 1.0f, cv::NORM_MINMAX);


            auto t1 = std::chrono::high_resolution_clock::now();
            // 创建颜色图：低（绿色） → 高（红色）
            cv::Mat height_color(height_norm.size(), CV_8UC3);
            for (int y = 0; y < height_norm.rows; ++y) {
                for (int x = 0; x < height_norm.cols; ++x) {
                    float val = height_norm.at<float>(y, x);
                    // R = val, G = 1 - val, B = 0
                    uchar r = static_cast<uchar>(val * 255);
                    uchar g = static_cast<uchar>((1.0f - val) * 255);
                    height_color.at<cv::Vec3b>(y, x) = cv::Vec3b(0, g, r);
                }
            }
            auto t2 = std::chrono::high_resolution_clock::now();
            auto duration1 = std::chrono::duration_cast<std::chrono::milliseconds>(t2 - t1);
            std::cout << "time passed for : " << duration1.count() << " ms" << std::endl;

            // 读取灰度图（8位）
            cv::Mat gray = cv::imread(gray_path, cv::IMREAD_GRAYSCALE);
            if (gray.empty()) {
                std::cerr << "无法读取灰度图\n";
                return -1;
            }

            // 确保尺寸一致
            if (gray.size() != height_color.size()) {
                std::cerr << "图像尺寸不一致，进行缩放...\n";
                cv::resize(gray, gray, height_color.size());
            }

            // 转换灰度图为BGR
            cv::Mat gray_bgr;
            cv::cvtColor(gray, gray_bgr, cv::COLOR_GRAY2BGR);

            // 混合两个图像
            cv::Mat blended;
            cv::addWeighted(gray_bgr, 0.4, height_color, 0.6, 0, blended);
            auto end = std::chrono::high_resolution_clock::now();
            // 计算耗时（单位：毫秒）
            auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
            std::cout << "time passed: " << duration.count() << " ms" << std::endl;
            //// 显示结果
            //cv::imshow("Height Color Map", height_color);
            //cv::imshow("Blended Result", blended);
            //cv::waitKey(0);
            //保存结果
            std::string save_path = save_folder + baseName + ".png";
            cv::imwrite(save_path, blended);
            return 0;
        }
    }
}
