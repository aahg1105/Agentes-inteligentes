#include "comp.hpp"

vector<vector<double>>mx = {{-1.0,0.0,1.0},{-1.0,0.0,1.0},{-1.0,0.0,1.0}};
vector<vector<double>>my = {{-1.0,-1.0,-1.0},{0.0,0.0,0.0},{1.0,1.0,1.0}};

vector<int>thetaBins(9,0);
vector<int>MBins(15,0);

vector<double>thetaNorm(9,0);
vector<double>MNorm(15,0);
vector<vector<int>>espacio(15,vector<int>(9,0));

vector<Mat> obtImg() {

    string carpeta = "textures";

    vector<string> rutas;
    vector<Mat> imagenes;

    try {

        if (!fs::exists(carpeta)) {
            cout << "ERROR: La carpeta no existe:\n";
            cout << carpeta << endl;
            return imagenes;
        }

        if (!fs::is_directory(carpeta)) {
            cout << "ERROR: La ruta no es una carpeta:\n";
            cout << carpeta << endl;
            return imagenes;
        }

        for (const auto& entry : fs::directory_iterator(carpeta)) {

            if (!entry.is_regular_file())
                continue;

            string extension = entry.path().extension().string();

            if (extension == ".tiff")
            {
                rutas.push_back(entry.path().string());
            }
        }

    }
    catch (const fs::filesystem_error& e) {

        cout << "ERROR DE FILESYSTEM:\n";
        cout << e.what() << endl;

        cout << "Ruta: "
            << e.path1().string() << endl;

        return imagenes;
    }

    for (int i = 0; i < rutas.size(); i++) {

        Mat image = imread(rutas[i], IMREAD_GRAYSCALE);

        if (image.empty()) {
            cout << "No se pudo abrir: "
                << rutas[i] << endl;
            continue;
        }

        imagenes.push_back(image);
    }

    return imagenes;
}

void caractBordes(Mat image){
    int n = image.rows-mx.size()+1, m = image.cols-mx[0].size()+1;

    vector<vector<double>>M(n,vector<double>(m,0.0));
    vector<vector<double>>theta(n,vector<double>(m,0.0));

    for(int row = 0; row + mx.size() - 1 < image.rows; ++row){
        for(int col = 0; col + mx[0].size() - 1 < image.cols; ++col){
            double valMx = kernelMx(image,row,col);
            double valMy = kernelMy(image,row,col);
            
            M[row][col] = sqrt(((valMx*valMx)+(valMy*valMy)));
            theta[row][col] = atan2(valMy,valMx);
        }   
    }

    llenarBins(n,m,M,theta);
    
}

void llenarBins(int n, int m, vector<vector<double>>& M ,vector<vector<double>>& theta){
    for(int i=0;i<n;i++){
        for(int j=0;j<m;j++){
            double val_Mag = M[i][j];
            double val_theta = (theta[i][j] * 180.0) / CV_PI ;

            if(val_theta < 0) val_theta+=180.0;

            int indMBins = val_Mag/17;
            int indTBins = val_theta/20;

            if(indMBins >= 15) indMBins=14;
            if(indTBins >= 9) indTBins=8;

            thetaBins[indTBins]++;
            MBins[indMBins]++;
        }   
    }
}

double kernelMx(Mat image, int row, int col){
    double valor = 0.0;

    for(int i=0;i<mx.size();i++){
        for(int j=0;j<mx[0].size();j++){
            valor += (image.at<uchar>(row+i, col+j)*mx[i][j]);
        }   
    }

    return valor;
}

double kernelMy(Mat image, int row, int col){
    double valor = 0.0;

    for(int i=0;i<my.size();i++){
        for(int j=0;j<my[0].size();j++){
            valor += (image.at<uchar>(row+i, col+j)*my[i][j]);
        }   
    }

    return valor;
}

void normalizar(){
    int totalMagnitud = 0;
    int totalTheta = 0;

    for(int v:MBins){
        totalMagnitud+=v;
    }

    for(int i=0;i<15;i++){
        MNorm[i] = (double)MBins[i] / (double)totalMagnitud;
    }

    for(int v:thetaBins){
        totalTheta+=v;
    }

    for(int i=0;i<9;i++){
        thetaNorm[i] = (double)thetaBins[i] / (double)totalTheta;
    }
}

void fill(){
    double valM = 0.0, valT = 0.0;

    for(double i=0;i<15;i++){
        valM += (i*MNorm[i]);
    }

    for(double i=0;i<9;i++){
        valT += (i*thetaNorm[i]);
    }

    int i = valM, j = valT;

    espacio[i][j]++;    
}

void clean(){
    thetaBins.clear();
    MBins.clear();
    thetaNorm.clear();
    MNorm.clear();

    thetaBins.assign(9,0);
    MBins.assign(15,0);
    thetaNorm.assign(9,0);
    MNorm.assign(15,0);
}

void mostrarScatter()
{
    // Dimensiones de cada celda
    const int cellW = 50;
    const int cellH = 50;

    // Márgenes para dejar espacio a los ejes y etiquetas
    const int marginLeft = 80;
    const int marginBottom = 70;
    const int marginTop = 30;
    const int marginRight = 30;

    // Tamaño total de la gráfica
    const int width =
        marginLeft + 15 * cellW + marginRight;

    const int height =
        marginTop + 9 * cellH + marginBottom;

    // Fondo blanco
    Mat grafica(
        height,
        width,
        CV_8UC3,
        Scalar(255, 255, 255)
    );

    // Coordenadas de los ejes
    int x0 = marginLeft;
    int y0 = marginTop + 9 * cellH;

    // Eje Y
    line(
        grafica,
        Point(x0, marginTop),
        Point(x0, y0),
        Scalar(0, 0, 0),
        2
    );

    // Eje X
    line(
        grafica,
        Point(x0, y0),
        Point(x0 + 15 * cellW, y0),
        Scalar(0, 0, 0),
        2
    );

    for (int i = 0; i < 15; i++)
    {
        int x = x0 + i * cellW + cellW / 2;

        // Pequeña marca
        line(
            grafica,
            Point(x, y0),
            Point(x, y0 + 5),
            Scalar(0, 0, 0),
            1
        );

        // Número
        putText(
            grafica,
            to_string(i),
            Point(x - 5, y0 + 25),
            FONT_HERSHEY_SIMPLEX,
            0.5,
            Scalar(0, 0, 0),
            1
        );
    }

    for (int j = 0; j < 9; j++)
    {
        // IMPORTANTE:
        // OpenCV tiene Y=0 arriba.
        // Nosotros queremos orientación 0 abajo.
        int y = y0 - j * cellH - cellH / 2;

        // Pequeña marca
        line(
            grafica,
            Point(x0 - 5, y),
            Point(x0, y),
            Scalar(0, 0, 0),
            1
        );

        // Número
        putText(
            grafica,
            to_string(j),
            Point(x0 - 25, y + 5),
            FONT_HERSHEY_SIMPLEX,
            0.5,
            Scalar(0, 0, 0),
            1
        );
    }

    for (int i = 0; i < 15; i++)
    {
        for (int j = 0; j < 9; j++)
        {
            int cantidad = espacio[i][j];

            if (cantidad == 0)
                continue;

            // Coordenada X
            int x = x0 + i * cellW + cellW / 2;

            // Coordenada Y
            // Invertimos porque OpenCV crece hacia abajo.
            int y = y0 - j * cellH - cellH / 2;

            // El radio depende de cuántas imágenes
            // caigan en esta coordenada.
            int radio = 5 + cantidad * 3;

            // Evitar círculos exageradamente grandes
            if (radio > 20)
                radio = 20;

            // Dibujar punto
            circle(
                grafica,
                Point(x, y),
                radio,
                Scalar(0, 0, 255),
                FILLED
            );

            // Mostrar cantidad
            putText(
                grafica,
                to_string(cantidad),
                Point(x - 5, y + 5),
                FONT_HERSHEY_SIMPLEX,
                0.4,
                Scalar(255, 255, 255),
                1
            );
        }
    }

    putText(
        grafica,
        "Magnitud",
        Point(
            x0 + 15 * cellW / 2 - 50,
            height - 20
        ),
        FONT_HERSHEY_PLAIN ,
        1.0,
        Scalar(0, 0, 0),
        2
    );

    putText(
        grafica,
        "Orientacion",
        Point(10, marginTop + 9 * cellH / 2),
        FONT_HERSHEY_PLAIN ,
        1.0,
        Scalar(0, 0, 0),
        2
    );

    // Mostrar
    imshow(
        "Espacio de caracteristicas",
        grafica
    );

    waitKey(0);
}


void start(){
    vector<Mat> vec = obtImg();

    for(Mat image : vec){
        clean();

        caractBordes(image);
        normalizar();
        fill();
    }

    Mat imagen(espacio.size(), espacio[0].size(), CV_64F);

    for (int i = 0; i < espacio.size(); i++) {
        for (int j = 0; j < espacio[0].size(); j++) {
            imagen.at<uchar>(i, j) = static_cast<uchar>(espacio[i][j]);
        }
    }

    Mat final;
    normalize(imagen, final, 0, 255, NORM_MINMAX, CV_8UC1);

    Mat resized;
    resize(imagen, resized, Size(300, 150));

    mostrarScatter();

}
