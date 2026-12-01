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

void execute();
bool check(uchar r,uchar g, uchar b, uchar a, float h, float s, uchar v, uchar y, uchar cr, uchar cb);

#endif // COMP

