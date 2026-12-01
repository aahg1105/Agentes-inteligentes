#ifndef COMP
#define COMP

#include <opencv2/opencv.hpp>
#include <iostream>
#include <map>
#include <cmath>
#include <vector>
#include <filesystem>
#include <random>
#include <algorithm>

using namespace std;
using namespace cv;

namespace fs = std::filesystem;

double IoU(Rect& box1, Rect& box2);
void simple();

extern cv::HOGDescriptor hog;

#endif // COMP    