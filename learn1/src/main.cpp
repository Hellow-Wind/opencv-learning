#include <opencv2/opencv.hpp>
#include <iostream>

int main() {
    cv::Mat src = cv::imread("/home/ka2e/OpenCV/learn1/src/rm.jpg");
    if (src.empty()) { std::cout << "read fail\n"; return -1; }

    cv::Mat gauss, median, bilateral, box;
    cv::TickMeter tm;
    const int N = 30;

    tm.start();
    for (int i = 0; i < N; ++i)
        cv::GaussianBlur(src, gauss, cv::Size(5,5), 1.2);
    tm.stop();
    std::cout << "GaussianBlur: " << tm.getTimeMilli()/N << " ms\n";

    tm.reset(); tm.start();
    for (int i = 0; i < N; ++i)
        cv::medianBlur(src, median, 5);
    tm.stop();
    std::cout << "medianBlur:   " << tm.getTimeMilli()/N << " ms\n";

    tm.reset(); tm.start();
    for (int i = 0; i < 10; ++i)
        cv::bilateralFilter(src, bilateral, 9, 75, 75);
    tm.stop();
    std::cout << "bilateral:    " << tm.getTimeMilli()/10 << " ms\n";

    tm.reset(); tm.start();
    for (int i = 0; i < N; ++i)
        cv::boxFilter(src, box, -1, cv::Size(5,5));
    tm.stop();
    std::cout << "boxFilter:    " << tm.getTimeMilli()/N << " ms\n";

    // 按高度统一缩放，再拼图
    int H = 300;
    auto fit = [H](const cv::Mat& m) {
        double s = (double)H / m.rows;
        cv::Mat out;
        cv::resize(m, out, cv::Size(), s, s);
        return out;
    };

    cv::Mat r1, r2, show;
    cv::hconcat(std::vector<cv::Mat>{fit(src), fit(gauss), fit(median)}, r1);
    cv::hconcat(std::vector<cv::Mat>{fit(bilateral), fit(box), fit(src)}, r2);
    cv::vconcat(r1, r2, show);

    cv::imshow("src|gauss|median  /  bilateral|box|src", show);
    cv::waitKey(0);
    return 0;
}