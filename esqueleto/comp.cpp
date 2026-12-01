#include "comp.hpp"

void op1() {
    cv::Mat img = cv::imread("images.png", cv::IMREAD_GRAYSCALE);
    if (img.empty()) return;

    cv::Mat bin;
    cv::threshold(img, bin, 127, 255, cv::THRESH_BINARY);

    cv::Mat dist;
    cv::distanceTransform(bin, dist, cv::DIST_L1, 3);

    cv::Mat dist_int;
    dist.convertTo(dist_int, CV_32S);

    int n = img.rows;
    int m = img.cols;
    cv::Mat final = cv::Mat::zeros(n, m, CV_8UC1);

    for (int i = 1; i < n - 1; i++) {
        for (int j = 1; j < m - 1; j++) {
            int val_centro = dist_int.at<int>(i, j);

            if (val_centro > 0) {
                int arriba    = dist_int.at<int>(i - 1, j);
                int abajo     = dist_int.at<int>(i + 1, j);
                int izquierda = dist_int.at<int>(i, j - 1);
                int derecha   = dist_int.at<int>(i, j + 1);

                int max_vecinos = std::max({arriba, abajo, izquierda, derecha});

                if (val_centro >= max_vecinos) {
                    final.at<uchar>(i, j) = 255; 
                }
            }
        }
    }

    cv::imshow("Esqueleto", final);
    cv::waitKey(0);
}

void execute(){
    cv::Mat img = cv::imread("images.png",cv::IMREAD_GRAYSCALE);   

    int n = img.rows, m = img.cols;
    vector<vector<int>>help(n,vector<int>(m,0));

    for(int i=0;i<n;i++){
        int c = 0;
        for(int j=0;j<m;j++){
            if(img.at<uchar>(i,j)==0){
                c = 0;
            }else{
                help[i][j] = c+1;
                c++;
            }
        }   
    }

    for(int i=0;i<n;i++){
        int c = 0;
        for(int j=m-1;j>=0;j--){
            if(img.at<uchar>(i,j)==0){
                c = 0;
            }else{
                help[i][j] = min(help[i][j],c+1);
                c++;
            }
        }   
    }

    for(int i=0;i<m;i++){
        int c = 0;
        for(int j=0;j<n;j++){
            if(img.at<uchar>(j,i)==0){
                c = 0;
            }else{
                help[j][i] = min(help[j][i],c+1);
                c++;
            }
        }   
    }

    for(int i=0;i<m;i++){
        int c = 0;
        for(int j=n-1;j>=0;j--){
            if(img.at<uchar>(j,i)==0){
                c = 0;
            }else{
                help[j][i] = min(help[j][i],c+1);
                c++;
            }
        }   
    }

    vector<vector<int>>rep(n,vector<int>(m,0));

    for(int i=1;i<n-1;i++){
        for(int j=1;j<m-1;j++){
            int vr = help[i][j-1], vu = help[i-1][j], vd = help[i+1][j], vl = help[i][j+1];
            int v = max({vr,vu,vd,vl});
            if(help[i][j]==0) continue;

            if(help[i][j]>=v){
                rep[i][j] = 255;
            }
        }   
    }

    Mat final(rep.size(),rep[0].size(), CV_8UC1);

    for(int i=0;i<n;i++){
        for(int j=0;j<m;j++){
            final.at<uint8_t>(i,j) = rep[i][j];
        }
    }

    cv::imshow("Final",final);
    cv::waitKey(0);
    
}

void op2(){
    cv::Mat img = cv::imread("flux.png",cv::IMREAD_GRAYSCALE);   

    int n = img.rows, m = img.cols;
    vector<vector<int>> help(n, vector<int>(m, INT_MAX));

    for (int i=0;i<n;i++) {
        for (int j=0;j<m;j++) {
            if (img.at<uchar>(i, j)==0) {
                help[i][j] = 0;
            }
        }
    }

    for (int i=1;i<n;i++) {
        for (int j=1;j<m;j++) {
            if (help[i][j]==0) continue;
            
            int v1 = help[i][j], v2 = help[i-1][j]+1, v3 = help[i][j-1]+1;
            int v = min({v1,v2,v3});

            help[i][j] = v;
        }
    }

    for (int i=n-2;i>=0;i--) {
        for (int j=m-2;j>=0;j--) {
            if (help[i][j] == 0) continue;

            int v1 = help[i][j], v2 = help[i+1][j]+1, v3 = help[i][j+1]+1;
            int v = min({v1,v2,v3});

            help[i][j] = v;
        }
    }

    vector<vector<int>>rep(n,vector<int>(m,0));

    for(int i=1;i<n-1;i++){
        for(int j=1;j<m-1;j++){
            int vr = help[i][j-1], vu = help[i-1][j], vd = help[i+1][j], vl = help[i][j+1];
            int v = max({vr,vu,vd,vl});
            if(help[i][j]==0) continue;

            if(help[i][j]>=v){
                rep[i][j] = 255;
            }
        }   
    }

    Mat final(rep.size(),rep[0].size(), CV_8UC1);

    for(int i=0;i<n;i++){
        for(int j=0;j<m;j++){
            final.at<uint8_t>(i,j) = rep[i][j];
        }
    }

    cv::imshow("Final",final);
    cv::waitKey(0);
    
}