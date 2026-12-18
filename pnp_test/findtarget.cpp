#include<opencv2/opencv.hpp>
#include<iostream>
#include<vector>
#include<algorithm>
#include<string>
//g++ findtarget.cpp -o findtarget $(pkg-config --cflags --libs opencv4)


void sortCorners(std::vector<cv::Point2f>& pts){
    //y小的在上面
    std::sort(pts.begin(), pts.end(), [](const cv::Point2f& a, const cv::Point2f& b){
        return a.y < b.y;
    });

    //x小的在左边
    if(pts[0].x > pts[1].x)std::swap(pts[0], pts[1]);
    if(pts[2].x < pts[3].x)std::swap(pts[2], pts[3]);
}


int main(){
    //读取相机内参
    cv::FileStorage fs("/home/ka2e/OpenCV/pnp_test/cam.yml", cv::FileStorage::READ);
    if(!fs.isOpened()){
        std::cout << "无法读取相机内参" << std::endl;
        return -1;
    }
    cv::Mat K, D;
    fs["K"] >> K;
    fs["D"] >> D;

    //定义物体坐标
    const float half = 0.1f/2.0f;
    std::vector<cv::Point3f> objPts = {
        {-half,  half, 0}, // 左上
        { half,  half, 0}, // 右上
        { half, -half, 0}, // 右下
        {-half, -half, 0}  // 左下
    };

    // ========== 卡尔曼滤波初始化 ==========
    // 状态 [x, y, vx, vy]，观测 [x, y]
    cv::KalmanFilter kf(4, 2, 0);
    kf.transitionMatrix = (cv::Mat_<float>(4,4) <<
        1,0,1,0,
        0,1,0,1,
        0,0,1,0,
        0,0,0,1);
    kf.measurementMatrix = (cv::Mat_<float>(2,4) <<
        1,0,0,0,
        0,1,0,0);
    kf.processNoiseCov     = cv::Mat::eye(4,4,CV_32F) * 1e-1f;//q预测
    kf.measurementNoiseCov = cv::Mat::eye(2,2,CV_32F) * 1e-1f;//r抖动
    kf.errorCovPost        = cv::Mat::eye(4,4,CV_32F);
    // =====================================


    //相机
    cv::VideoCapture cap(0, cv::CAP_V4L2);
    if(!cap.isOpened())return -1;

    cv::Mat frame;
    while(1){
        cap >> frame;
        if(frame.empty())break;

        cv::Mat hsv, mask1, mask2, mask;
        cv::cvtColor(frame, hsv, cv::COLOR_BGR2HSV);
        cv::inRange(hsv, cv::Scalar(0, 100, 100), cv::Scalar(10, 255, 255), mask1);
        cv::inRange(hsv, cv::Scalar(160, 100, 100), cv::Scalar(180, 255, 255), mask2);
        cv::bitwise_or(mask1, mask2, mask);

        std::vector<std::vector<cv::Point>> contours;
        cv::findContours(mask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

        double maxArea = 0;
        cv::RotatedRect bestRect;
        bool found = false;

        for (const auto& c : contours){
            double area = contourArea(c);
            if(area > 500 && area > maxArea){
                maxArea = area;
                bestRect = minAreaRect(c);
                found = true;
            }
        }

        // ========== 卡尔曼预测（每帧都做） ==========
        cv::Mat pred = kf.predict();
        cv::Point2f predPt(pred.at<float>(0), pred.at<float>(1));
        cv::circle(frame, predPt, 6, cv::Scalar(255, 0, 0), 2);  // 蓝色圈 = 预测
        // ============================================

        if (found){
            cv::Point2f pts[4];
            bestRect.points(pts);
            std::vector<cv::Point2f> imgPts = {pts[0], pts[1], pts[2], pts[3]};
            sortCorners(imgPts);

            for(int j=0; j<4; j++){
                line(frame, imgPts[j], imgPts[(j+1)%4], cv::Scalar(0, 255, 0), 2);
            }
            //pnp求解位姿
            cv::Mat rvec, tvec;
            bool ok = cv::solvePnP(objPts, imgPts, K, D, rvec, tvec, false, cv::SOLVEPNP_IPPE_SQUARE);
            if(ok){
                double distance = tvec.at<double>(2);
                std::string text = "Z: " + std::to_string(distance).substr(0, 5) + " m";
                cv::putText(frame, text, cv::Point(20, 50), cv::FONT_HERSHEY_SIMPLEX, 1.0, cv::Scalar(0, 255, 255), 2);

                cv::drawFrameAxes(frame, K, D, rvec, tvec, 0.05f);
            }

            // ========== 用检测中心更新卡尔曼 ==========
            cv::Point2f c = bestRect.center;
            cv::Mat meas = (cv::Mat_<float>(2,1) << c.x, c.y);
            cv::Mat est = kf.correct(meas);
            cv::Point2f smoothPt(est.at<float>(0), est.at<float>(1));
            cv::circle(frame, smoothPt, 4, cv::Scalar(0, 255, 255), -1);  // 黄色实点 = 滤波后
            // ==========================================

        }

        cv::imshow("findtarget", frame);
        if(cv::waitKey(30) >= 0)break;
    }
    return 0;
}