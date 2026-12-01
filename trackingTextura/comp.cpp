#include "comp.hpp"

vector<double>histTextura;

void camara()
{
    cv::VideoCapture camera(0);

    if (!camera.isOpened())
    {
        std::cerr << "Error: no se pudo abrir la cámara."<< std::endl;
        return;
    }

    cv::Mat frame;

    bool seg = false;
    int x = 0, y = 0, ancho = 0, alto = 0;

    double fps = 0.0; int cont = 0;
    double inicio = cv::getTickCount();

    while (true)
    {
        bool ok = camera.read(frame);

        if (!ok || frame.empty()){
            std::cerr << "Error: no se pudo capturar el frame." << std::endl;
            break;
        }

        if(!seg){
            cv::imshow("Camara", frame);

            int key = cv::waitKey(1);

            if (key == 'q') break;

            if (key == 'a'){
                cv::Mat frameSeleccionado = frame.clone();

                cv::Rect roi = cv::selectROI("Selecciona la textura",frameSeleccionado,false, false);

                if (roi.width > 0 && roi.height > 0){
                    cv::Mat textura = frameSeleccionado(roi).clone(); // falta convertir a escala de grises
                    cv::cvtColor(textura, textura, cv::COLOR_BGR2GRAY);

                    //cout<<"listo"<<endl;
                    x = roi.x; y = roi.y;
                    ancho = roi.width; alto = roi.height;

                    histTextura = descriptor(textura);
                    
                    //cout<<"descriptor listo"<<endl;

                    seg = true;

                    //buscar(frameSeleccionado,x,y,alto,ancho,10,200);
                    /*
                    cv::imshow("Textura seleccionada", textura);
                    cv::waitKey(0);
                    cv::destroyWindow("Textura seleccionada");
                    */
                   cv::destroyWindow("Selecciona la textura");
                }
            }
        }else{
            cont++;
            buscar(frame,x,y,alto,ancho,5,60,fps);

            double actual = cv::getTickCount();

            double passed = (actual - inicio) / cv::getTickFrequency();

            if(passed >= 1.0){
                fps = cont/passed;
                cont = 0; 
                inicio = actual;
            }

            int key = cv::waitKey(1);

            if(key == 'q') break;

            if(key == 'a') seg = false;
        }
    }

    camera.release();

    std::cout << "Camara liberada" << std::endl;

    cv::destroyAllWindows();

    std::cout << "Ventanas destruidas" << std::endl;
}

vector<double> descriptor(Mat image){ // LBP
    int n = image.rows - 2, m = image.cols - 2;

    vector<double>hist(256,0.0);
    vector<vector<int>>mt(n,vector<int>(m,0));

    for(int i=1;i<=n;i++){
        for(int j=1;j<=m;j++){
            //cout<<"i: "<<i<<" j: "<<j<<endl;
            int v = lbp(image,i,j);
            //cout<<"v: "<<v<<endl;
            mt[i-1][j-1] = v;
        }
    }

    //cout<<"pase 1"<<endl;

    double num = n*m;

    for(int i=0;i<n;i++){
        for(int j=0;j<m;j++){
            hist[mt[i][j]]++;
        }   
    }

    for(int i=0;i<256;i++){
        hist[i]/=num;
    }

    return hist;
}

int lbp(Mat image, int a, int b){
    // Vecinos en sentido horario desde la esquina superior izquierda (p = 0)
    static const int dy[8] = {-1,-1,-1, 0, 1, 1, 1, 0};
    static const int dx[8] = {-1, 0, 1, 1, 1, 0,-1,-1};

    uchar centro = image.at<uchar>(a, b);
    int val = 0;

    for(int p=0;p<8;p++){
        uchar vecino = image.at<uchar>(a + dy[p], b + dx[p]);

        if(vecino >= centro){
            val += (1 << p); // b_p * 2^p
        }
    }

    return val;
}

void buscar(Mat frame, int &x, int &y, int n, int m, int inc, int r, double fps){
    double mejor = DBL_MAX;
    cv::Rect mejorV;

    for(int i=-r;i<=r;i+=inc){
        for(int j=-r;j<=r;j+=inc){
            int t_x = x + i, t_y = y + j;

            if(t_x < 0 || t_y < 0 || t_x + m > frame.cols || t_y + n > frame.rows) continue;
            
            cv::Rect ventana(t_x,t_y,m,n);
            cv::Mat imagenVentana = frame(ventana);

            cv::Mat iVg;

            cv::cvtColor(imagenVentana, iVg, cv::COLOR_BGR2GRAY);

            vector<double> histTemp = descriptor(iVg);

            double t = diff(histTemp);

            if(t<mejor){
                mejor = t;
                mejorV = ventana;
            }

            /*
            cv::Mat mostrar = frame.clone();

            cv::rectangle(
                mostrar,
                ventana,
                cv::Scalar(0, 255, 255), // amarillo
                2
            );

            cv::putText(
                mostrar,
                "Distancia: " + to_string(t),
                cv::Point(20, 30),
                cv::FONT_HERSHEY_SIMPLEX,
                0.7,
                cv::Scalar(0, 255, 255),
                2
            );

            cv::imshow("Busqueda", mostrar);

            cv::waitKey(50);
            */
        }   
    }

    x = mejorV.x; y = mejorV.y;

    cv::rectangle(frame,mejorV,cv::Scalar(0,255,0),2);
    cv::putText(frame,"distancia: " + to_string(mejor), cv::Point(20,30),cv::FONT_HERSHEY_SIMPLEX, 0.7,cv::Scalar(0,255,0),2);
    cv::putText(frame,"fps: " + to_string(fps), cv::Point(20,60),cv::FONT_HERSHEY_SIMPLEX, 0.7,cv::Scalar(0,255,0),2);

    cv::imshow("final",frame);
}

double diff(vector<double>& histTemp){
    double d = 0;

    for(int i=0;i<256;i++){
        d+=abs((histTemp[i]-histTextura[i]));
    }

    return d;
}