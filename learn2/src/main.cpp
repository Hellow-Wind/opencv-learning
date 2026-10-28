#include <opencv2/opencv.hpp>
#include <opencv2/dnn.hpp>
#include <iostream>

using namespace cv;
using namespace cv::dnn;
using namespace std;

int main()
{
    Net net = readNetFromONNX("/home/ka2e/OpenCV/learn2/src/csgo_model_v8/best.onnx");
    VideoCapture cap("/home/ka2e/OpenCV/learn2/src/danking.mp4");

    if (!cap.isOpened())
    {
        cout << "视频打开失败喵" << endl;
        return -1;
    }

    Mat frame, blob;
    while (cap.read(frame))
    {
        blobFromImage(frame, blob, 1/255.0, Size(640, 640), Scalar(), true, false);
        net.setInput(blob);
        Mat output = net.forward();

        Mat detections = output.reshape(1, 8).t();

        for (int i = 0; i < detections.rows; i++)
        {
            Mat scores = detections.row(i).colRange(4, 8);
            Point classId;
            double maxScore;
            minMaxLoc(scores, 0, &maxScore, 0, &classId);
            if (maxScore < 0.5) continue;

            float cx = detections.at<float>(i, 0);
            float cy = detections.at<float>(i, 1);
            float w  = detections.at<float>(i, 2);
            float h  = detections.at<float>(i, 3);

            float scale_x = (float)frame.cols / 640.0f;
            float scale_y = (float)frame.rows / 640.0f;

            Rect box((cx - w/2) * scale_x, (cy - h/2) * scale_y, w * scale_x, h * scale_y);
            rectangle(frame, box, Scalar(0, 255, 0), 2);
        }

        imshow("Result", frame);
        if (waitKey(30) == 27) break;
    }
    return 0;
}