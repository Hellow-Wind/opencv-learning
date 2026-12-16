#include <opencv2/opencv.hpp>
#include <iostream>
#include <vector>

int main() {
    const cv::Size patternSize(6, 9);
    const float square = 0.020f;

    std::vector<cv::Point3f> obj;
    for(int r=0; r<patternSize.height; ++r){
        for(int c=0; c<patternSize.width; ++c){
            obj.emplace_back(c * square, r * square, 0.f);
        }
    }
//==============
    std::vector<std::vector<cv::Point3f>> objPts;
    std::vector<std::vector<cv::Point2f>> imgPts;
    cv::Size imgSize;

    for(int i=0; ; ++i){
        std::string path = "calib_" + std::to_string(i) + ".png";
        cv::Mat img = cv::imread(path, cv::IMREAD_GRAYSCALE);
        if(img.empty()) break;

        imgSize = img.size();
        std::vector<cv::Point2f> corners;
        bool ok = cv::findChessboardCornersSB(
            img, patternSize, corners,
            cv::CALIB_CB_ADAPTIVE_THRESH | cv::CALIB_CB_NORMALIZE_IMAGE
        );
        if(!ok){
            std::cout << "failed to find corners in " << path << std::endl;
            continue;
        }

        cv::cornerSubPix(
            img, corners, {11, 11}, {-1, -1},
            cv::TermCriteria(cv::TermCriteria::EPS + cv::TermCriteria::COUNT, 30, 0.001)
        );
        objPts.push_back(obj);
        imgPts.push_back(corners);
        std::cout << "found corners in " << path << std::endl;
    }
    std::cout << "found corners in " << objPts.size() << " images" << std::endl;
    if(objPts.size() < 5){
        std::cout << "not enough images" << std::endl;
        return -1;
    }
    cv::Mat K, D;
    std::vector<cv::Mat> rvecs, tvecs;
    double rms = cv::calibrateCamera(
        objPts, imgPts, imgSize, K, D, rvecs, tvecs
    );
    std::cout << "rms: " << rms << std::endl;
    std::cout << "K: " << K << std::endl;
    std::cout << "D: " << D << std::endl;

    cv::FileStorage fs("cam.yml", cv::FileStorage::WRITE);
    fs << "K" << K;
    fs << "D" << D;
    std::cout << "saved cam.yml" << std::endl;

    return 0;
}