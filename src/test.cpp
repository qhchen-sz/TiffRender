#include <opencv2/opencv.hpp>
#include <iostream>
#include<tiffio.h>
int main() {
    std::vector<cv::Mat> tiffPages;
    // bool ok = cv::imreadmulti("F:/TestData/21_04_29_099_.tiff", tiffPages, cv::IMREAD_ANYDEPTH | cv::IMREAD_ANYCOLOR);
    bool ok = cv::imreadmulti("F:/TestData/21_04_29_099_.tiff", tiffPages,  cv::IMREAD_UNCHANGED);

    if (!ok) {
        std::cout << "读取失败!"  <<  std::endl;
        return -1;
    }

    std::cout << "size of tiff files: " << tiffPages.size() << std::endl;

    if (tiffPages.size() >= 2) {
        cv::Mat gray = tiffPages[0];
        cv::Mat height = tiffPages[1];

        // 显示或合并
        cv::imshow("Gray", gray);
        cv::imshow("Height", height);
        cv::waitKey();
    }
    else {
        cv::Mat height = tiffPages[0];
        // 显示或合并
        cv::imshow("Height", height);
        cv::waitKey();
    }
}
