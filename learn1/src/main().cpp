#include <opencv2/opencv.hpp>
#include <iostream>
#include <libserial/SerialStream.h>
using namespace LibSerial;

SerialStream serial;

int main()
{
    serial.Open("/dev/ttyUSB0");
    serial.SetBaudRate(LibSerial::BaudRate::BAUD_115200);

    cv::VideoCapture cap(0,cv::CAP_V4L2);
    if(!cap.isOpened())return -1;
    
    //加载人脸模型
    cv::CascadeClassifier face_cascade;
    face_cascade.load("/usr/share/opencv4/haarcascades/haarcascade_frontalface_alt.xml");
    if(face_cascade.empty()){
        std::cout<<"加载人脸模型失败"<<std::endl;
        return -1;
    }

    cv::Mat frame;
    double last_send = 0;   // 上次发送时间（毫秒）

    while(true)
    {
        cap>>frame;
        if(frame.empty())break;

        cv::Mat gray;
        cv::cvtColor(frame,gray,cv::COLOR_BGR2GRAY);

        std::vector<cv::Rect> faces;
        face_cascade.detectMultiScale(gray,faces,1.1,3,0,cv::Size(50,50));

        // 只取第一张脸
        if (!faces.empty())
        {
            cv::Rect face = faces[0];
            cv::rectangle(frame, face, cv::Scalar(0, 255, 0), 2);

            // 人脸中心
            int cx = face.x + face.width / 2;
            int cy = face.y + face.height / 2;

            // 画面中心
            int frame_cx = frame.cols / 2;
            int frame_cy = frame.rows / 2;

            // 偏移量
            int dx = cx - frame_cx;
            int dy = cy - frame_cy;

            // 死区 1/6
            int dead_zone_x = frame.cols / 6;
            int dead_zone_y = frame.rows / 6;

            if (abs(dx) < dead_zone_x) dx = 0;
            if (abs(dy) < dead_zone_y) dy = 0;

            // 水平 0.5，垂直 0.9
            dx = -dx / 2;
            dy = (int)(dy * 0.9f);

            // 每 200ms 发一次，休息一会
            double now = cv::getTickCount() / cv::getTickFrequency() * 1000;
            if (now - last_send > 200)
            {
                if (dx != 0 || dy != 0)
                {
                    uint8_t buffer[10];
                    buffer[0] = 0xAA;
                    buffer[1] = 0x55;
                    buffer[2] = dx & 0xFF;
                    buffer[3] = (dx >> 8) & 0xFF;
                    buffer[4] = dy & 0xFF;
                    buffer[5] = (dy >> 8) & 0xFF;
                    buffer[6] = 1;
                    buffer[7] = (buffer[2] + buffer[3] + buffer[4] + buffer[5] + buffer[6]) & 0xFF;
                    buffer[8] = 0x0D;
                    buffer[9] = 0x0A;

                    serial.write((char*)buffer, 10);
                    std::cout << "sent: dx=" << dx << ", dy=" << dy << std::endl;
                }
                last_send = now;
            }
        }
        //如果没有检测到人脸，发送停止命令
        /*
        if (!found)
        {
            uint8_t buffer[10] = {0xAA, 0x55, 0, 0, 0, 0, 0, 0xAA, 0x0D, 0x0A};
            serial.write((char*)buffer, 10);
        }
        */

        cv::imshow("Face",frame);
        if(cv::waitKey(30) > 0)break;
    }
    serial.Close();
    return 0;
}

//sudo chmod 666 /dev/ttyUSB0