#include "comp.hpp"

void execute(){
    cv::Mat img = cv::imread("michael.jpg",cv::IMREAD_COLOR);   

    cv::Mat imgBRGA;
    cv::cvtColor(img,imgBRGA,cv::COLOR_BGR2BGRA);

    cv::Mat imgHSV;
    cv::cvtColor(img,imgHSV,cv::COLOR_BGR2HSV);

    cv::Mat imgYCbCr;
    cv::cvtColor(img,imgYCbCr,cv::COLOR_BGR2YCrCb);

    vector<vector<int>>skin(img.rows,vector<int>(img.cols,0));

    for(int i=0;i<img.rows;i++){
        for(int j=0;j<img.cols;j++){
            cv::Vec4b argb = imgBRGA.at<cv::Vec4b>(i,j);
            cv::Vec3b hsv = imgHSV.at<cv::Vec3b>(i,j);
            cv::Vec3b ycbcr = imgYCbCr.at<cv::Vec3b>(i,j);

            uchar b = argb[0], g = argb[1], r = argb[2], a = argb[3];
            // OpenCV guarda H en [0,180] (grados/2); el paper usa grados [0,360]
            float h = (float)(hsv[0]) * 2.0f, s = hsv[1]/255.0f;
            uchar v = hsv[2];
            uchar y = ycbcr[0], cr = ycbcr[1], cb = ycbcr[2];

            if(check(r,g,b,a,h,s,v,y,cr,cb)) skin[i][j] = 255;
        }   
    }

    Mat antes(skin.size(),skin[0].size(), CV_8UC1);

    for(int i=0;i<skin.size();i++){
        for(int j=0;j<skin[0].size();j++){
            antes.at<uint8_t>(i,j) = skin[i][j];
        }
    }

    cv::imshow("antes",antes);
    cv::waitKey(0);

    vector<vector<int>> erosion(skin.size(),vector<int>(skin[0].size(), 0));

    // erosion
    for(int i=1;i<skin.size()-1;i++){
        for(int j=1;j<skin[0].size()-1;j++){
            if(skin[i][j]==255 && skin[i-1][j-1]==255 && skin[i-1][j]==255 && skin[i-1][j+1]==255 && skin[i][j-1]==255 && skin[i][j+1]==255 && skin[i+1][j-1]==255 && skin[i+1][j]==255 && skin[i+1][j+1]==255){
                erosion[i][j] = 255;
            }
        }   
    }

    skin = erosion;

    Mat medio(skin.size(),skin[0].size(), CV_8UC1);

    for(int i=0;i<skin.size();i++){
        for(int j=0;j<skin[0].size();j++){
            medio.at<uint8_t>(i,j) = skin[i][j];
        }
    }

    cv::imshow("medio",medio);
    cv::waitKey(0);

    // dilatar
    vector<vector<int>>dilatar(skin.size(),vector<int>(skin[0].size(), 0));

    for(int i=1;i<skin.size()-1;i++){
        for(int j=1;j<skin[0].size()-1;j++){
            if(skin[i][j]==255 || skin[i-1][j-1]==255 || skin[i-1][j]==255 || skin[i-1][j+1]==255 || skin[i][j-1]==255 || skin[i][j+1]==255 || skin[i+1][j-1]==255 || skin[i+1][j]==255 || skin[i+1][j+1]==255){
                dilatar[i][j] = 255;
            }
        }   
    }

    skin = dilatar;

    Mat final(skin.size(),skin[0].size(), CV_8UC1);

    for(int i=0;i<skin.size();i++){
        for(int j=0;j<skin[0].size();j++){
            final.at<uint8_t>(i,j) = skin[i][j];
        }
    }

    cv::imshow("Final",final);
    cv::waitKey(0);

    cv::Mat enmascarada = cv::Mat::zeros(img.size(), img.type());
    img.copyTo(enmascarada, final);

    cv::imshow("Piel",enmascarada);
    cv::waitKey(0);

    //cv::imwrite("resultA.jpg",antes);
    //cv::imwrite("resultM.jpg",medio);
    //cv::imwrite("resultF.jpg",final);

}

bool check(uchar r,uchar g, uchar b, uchar a, float h, float s, uchar v, uchar y, uchar cr, uchar cb){
    if(((h>=0.0 && h<=50.0) && (s>=0.23 && s<=0.68) && r>95 && g>40 && b>20 && r>g && r>b && abs(r-g) > 15 && a>15) ||
        (r>95 && g>40 && b>20 && r>g && r>b && abs(r-g)>15 && a>15 && cr>135 && cb>85 && y>80 && cr<=(1.5862*cb)+20 && cr>=(0.3448*cb)+76.2069 && cr>= (-4.5652*cb)+234.5652 && cr<= (-1.15*cb)+301.75 && cr<=(-2.2857*cb)+432.85)){
            return true;
        }

    return false;

}