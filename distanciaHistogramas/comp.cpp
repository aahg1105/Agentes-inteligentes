#include "comp.hpp"

vector<Mat> obtImg() {

    string carpeta = "gray";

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

            if (extension == ".jpg" ||
                extension == ".jpeg" ||
                extension == ".png" ||
                extension == ".bmp")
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

    random_device rd;
    mt19937 gen(rd());

    shuffle(rutas.begin(), rutas.end(), gen);

    for (int i = 0; i < 100; i++) {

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

vector<double> histGray(Mat image) {

    vector<double>vec(256, 0);

    for (int row = 0; row < image.rows; ++row) {
        for (int col = 0; col < image.cols; ++col) {
            vec[image.at<uchar>(row, col)]++;
        }
    }

    // pdf = histograma / #datos
    for (int i = 0; i < 256; i++) {
        vec[i] = vec[i] / (image.rows * image.cols);
    }

    return vec;
}

void ex1cl1808() {
    vector<Mat> vec = obtImg();

    vector<vector<double>> histograma(100);

    for (int i = 0; i < 100; i++) {
        histograma[i] = histGray(vec[i]);
    }

    vector<vector<double>> mt(100, vector<double>(100, 0));

    for (int i = 0; i < 100; i++) {
        vector<double> t_hist1 = histograma[i];

        for (int j = 0; j < 100; j++) {
            double dist = 0;
            vector<double> t_hist2 = histograma[j];

            for (int k = 0; k < 256; k++) {
                dist += (t_hist1[k] - t_hist2[k]) *
                        (t_hist1[k] - t_hist2[k]);
            }

            mt[i][j] = sqrt(dist);
        }
    }

    Mat imagen(mt.size(), mt[0].size(), CV_64F);

    for (int i = 0; i < mt.size(); i++) {
        for (int j = 0; j < mt[i].size(); j++) {
            imagen.at<double>(i, j) = mt[i][j];
        }
    }

    Mat imagenFinal;

    normalize(
        imagen,
        imagenFinal,
        0,
        255,
        NORM_MINMAX,
        CV_8UC1
    );

    imshow("Imagen", imagenFinal);
    waitKey(0);
}
