#include "comp.hpp"

cv::HOGDescriptor hog;

double IoU(Rect& box1, Rect& box2){
    Rect interseccion = box1 & box2;

    double area = interseccion.area();
    double u = box1.area() + box2.area() - area;

    if(u <= 0) return 0.0;
    return area / u;
}

void simple(){
    hog.setSVMDetector(
        cv::HOGDescriptor::getDefaultPeopleDetector()
    );

    cv::VideoCapture camera(0);

    if (!camera.isOpened())
    {
        std::cerr << "Error: no se pudo abrir la cámara."<< std::endl;
        return;
    }

    cv::Mat frame;
    Rect objF;
    bool follow = false;

    vector<Point>path;

    while (true)
    {
        bool ok = camera.read(frame);

        if (!ok)
            break;

        std::vector<cv::Rect> detecciones;
        std::vector<double> pesos;

        hog.detectMultiScale(
            frame,
            detecciones,
            pesos,
            0.2,
            cv::Size(8, 8),
            cv::Size(16, 16),
            1.03,
            0.8,
            false
        );

        if(!follow && !detecciones.empty()){
            double ind = 0, maxarea = 0; 
            
            for(int i=0;i<detecciones.size();i++){
                if(detecciones[i].area() > maxarea){
                    maxarea = detecciones[i].area();
                    ind = i;
                }
            }

            objF = detecciones[ind];
            follow = true;
        }
        else if(follow){
            double best = 0.0;
            Rect caja;

            for(int i=0;i<detecciones.size();i++){
                double t = IoU(objF, detecciones[i]);
                
                if(t > best){
                    best = t;
                    caja = detecciones[i];
                }
            }

            if(best > 0.3) objF = caja;
            else follow = false;
        }

        for (const auto& r : detecciones) {
            cv::rectangle(frame, r, cv::Scalar(255, 0, 0), 1); 
        }

        if (follow) {
            Point centro(objF.x + (objF.width / 2), objF.y + (objF.height / 2));
            path.push_back(centro);

            for(int i=1;i<path.size();i++){
                line(frame,path[i-1],path[i],Scalar(0,255,255),2);
                circle(frame,path[i],2,Scalar(0,0,255),-1);
            }

            if(path.size() > 20) path.erase(path.begin());

            cv::rectangle(frame, objF, cv::Scalar(0, 255, 0), 3);
            cv::putText(frame, "ID1 (Seguido)", cv::Point(objF.x, objF.y - 10), cv::FONT_HERSHEY_SIMPLEX, 0.6, cv::Scalar(0, 255, 0), 2);
        } else {
            path.clear();
            cv::putText(frame, "PERDIDO", cv::Point(20, 30), cv::FONT_HERSHEY_SIMPLEX, 0.7, cv::Scalar(0, 0, 255), 2);
        }

        cv::imshow("hog", frame);

        char k = cv::waitKey(1);

        if (k == 27) break;
        else if(k == 'a') follow = false;
    }
}