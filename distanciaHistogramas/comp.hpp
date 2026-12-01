#ifndef COMP
#define COMP

#include <opencv2/opencv.hpp>
#include <iostream>
#include <map>
#include <vector>
#include <filesystem>
#include <random>
#include <algorithm>

using namespace std;
using namespace cv;

namespace fs = std::filesystem;

vector<Mat> obtImg();
vector<double> histGray(Mat image);
void ex1cl1808();

#endif // COMP

