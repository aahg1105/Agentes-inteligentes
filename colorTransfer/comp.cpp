#include "comp.hpp"

void execute(){
    cv::Mat imgS = cv::imread("imagenS.png",cv::IMREAD_COLOR);
    cv::Mat imgR = cv::imread("imagenR.png",cv::IMREAD_COLOR);

    cv::Scalar mediaS;
    cv::Scalar desvS;

    cv::meanStdDev(imgS, mediaS, desvS);

    cv::Scalar mediaR;
    cv::Scalar desvR;

    cv::meanStdDev(imgR, mediaR, desvR);

    cv::Mat imgF = imgS.clone();

    for(int i=0;i<imgF.rows;i++){
        for(int j=0;j<imgF.cols;j++){
            cv::Vec3b vec = imgS.at<cv::Vec3b>(i,j);

            for(int k=0;k<3;k++){
                double val = (desvR[k]/desvS[k]) * (vec[k] - mediaS[k]) + mediaR[k];
                imgF.at<cv::Vec3b>(i,j)[k] = cv::saturate_cast<uchar>(val);
            }
        }   
    }

    cv::imshow("imgF",imgF);
    cv::waitKey(0);
}