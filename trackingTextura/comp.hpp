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

extern vector<double>histTextura;

void camara();
vector<double> descriptor(Mat image);
int lbp(Mat image, int a, int b);
void buscar(Mat frame, int &x, int &y, int n, int m, int inc, int r, double fps);
double diff(vector<double>& histTemp);

#endif // COMP

