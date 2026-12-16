#include <opencv2/opencv.hpp>
#include <iostream>

int main() {
    cv::VideoCapture cap(0, cv::CAP_V4L2);
    if(!cap.isOpened()){
        return -1;
    }
    cv::Mat frame;
    int idx = 0;
    while(true){
        cap >> frame;
        if(frame.empty())break;
        
        std::cout << "resolution: " << frame.cols << " x " << frame.rows << "\n";

        int key = cv::waitKey(30);
        cv::imshow("Frame", frame);
        if (key == 27) break;           // ESC 退出
        if (key == ' ') {               // 空格存图
            std::string name = "calib_" + std::to_string(idx++) + ".png";
            cv::imwrite(name, frame);
            std::cout << "saved " << name << std::endl;
        }
    }

    return 0;
}