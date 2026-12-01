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

extern vector<vector<double>> mx;
extern vector<vector<double>> my;

extern vector<int> thetaBins;
extern vector<int> MBins;
extern vector<double> thetaNorm;
extern vector<double> MNorm;

extern vector<vector<int>> espacio;

vector<Mat> obtImg();
double kernelMx(Mat image, int row, int col);
double kernelMy(Mat image, int row, int col);

void llenarBins(int n, int m, vector<vector<double>>& M, vector<vector<double>>& theta);
void caractBordes(Mat image);

void normalizar();

void fill();

void clean();
void mostrarScatter();

void start();

#endif // COMP

