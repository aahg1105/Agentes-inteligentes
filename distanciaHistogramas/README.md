# Indice de similaridad de imágenes

Las imágenes en escala de grises contienen un diferente nivel de intensidad en cada pixel (0-255), es posible mapear todas sus frecuencias a forma de histograma y asi obtener un descriptor de 256 valores, resumiendo qué intensidades aparecen y con qué frecuencia (sin especificar dónde están). De manera que dicho histograma puede utilizarse como un clasificador de la imagen.

En esta practica, en base a las imagenes en gray:
1. Se extraen 100 imágenes al azar en escala de grises .
2. Para cada imagen se calcula su histograma normalizado (se divide cada valor entre el total).
3. Se hace la comparativa del histograma de una imagen con el resto, calculando la distancia euclidiana.
4. Visualiza la matriz de distancia a modo de imagen.

## Estructura del proyecto

```
distanciaHistogramas/
├── CMakeLists.txt   # Configuración de compilación (C++17 + OpenCV)
├── main.cpp         # Punto de entrada: llama a ex1cl1808()
├── comp.hpp         # Declaraciones de funciones e includes
├── comp.cpp         # Implementación de la práctica
└── gray/            # Banco de imágenes en escala de grises (465 archivos .jpg)
```

## Fundamento

### Histograma normalizado

Para una imagen de $M \times N$ pixeles, el histograma $h$ cuenta cuántos pixeles tienen cada intensidad $k \in \{0, \dots, 255\}$. Al dividir entre el total de pixeles se obtiene una función de probabilidad (pdf):

$$
p(k) = \frac{h(k)}{M \cdot N}, \qquad \sum_{k=0}^{255} p(k) = 1
$$

Normalizar permite comparar imágenes de **distinto tamaño**, ya que el histograma deja de depender del número de pixeles.

### Distancia euclidiana

La diferencia entre dos imágenes $A$ y $B$ se mide como la distancia euclidiana entre sus histogramas normalizados:

$$
d(A, B) = \sqrt{\sum_{k=0}^{255} \left(p_A(k) - p_B(k)\right)^2}
$$

- $d = 0$ indica que ambas imágenes tienen exactamente la misma distribución de intensidades.
- Mientras mayor sea $d$, menos se parecen sus distribuciones.

> Como el histograma no guarda información espacial, dos imágenes con contenido distinto pero con la misma distribución de grises tendrán distancia 0.

### Matriz de distancias

Con 100 imágenes se construye una matriz $D$ de $100 \times 100$ donde $D_{ij} = d(I_i, I_j)$. Sus propiedades son:

- **Diagonal en cero**: $D_{ii} = 0$ (cada imagen es idéntica a sí misma).
- **Simétrica**: $D_{ij} = D_{ji}$.

## Implementación

Todo el código está en [comp.cpp](comp.cpp):

| Función | Descripción |
|---|---|
| `vector<Mat> obtImg()` | Verifica que exista la carpeta `gray`, recorre sus archivos con `std::filesystem` (acepta `.jpg`, `.jpeg`, `.png`, `.bmp`), mezcla las rutas con `std::shuffle` usando `mt19937` sembrado con `random_device`, y carga las primeras 100 con `imread(..., IMREAD_GRAYSCALE)`. |
| `vector<double> histGray(Mat image)` | Recorre cada pixel y acumula su intensidad en un vector de 256 posiciones; después divide cada posición entre `rows * cols` para obtener el histograma normalizado. |
| `void ex1cl1808()` | Función principal de la práctica: obtiene las imágenes, calcula sus 100 histogramas, llena la matriz de distancias euclidianas, la convierte a `Mat` (`CV_64F`), la escala a 0–255 con `normalize(..., NORM_MINMAX, CV_8UC1)` y la muestra con `imshow`. |

### Flujo

```
gray/*.jpg ──► obtImg() ──► 100 imágenes aleatorias
                                 │
                                 ▼
                           histGray() ×100 ──► 100 histogramas de 256 valores
                                 │
                                 ▼
                     distancia euclidiana (i, j) ──► matriz 100×100
                                 │
                                 ▼
                     normalize (0–255) ──► imshow("Imagen")
```

## Compilación y ejecución

Desde la raíz del proyecto:

```bash
cmake -S . -B build
cmake --build build --config Release
```

Si OpenCV está instalado en otra ruta, indicarla al configurar:

```bash
cmake -S . -B build -DOpenCV_DIR="ruta/a/opencv/build"
```

En Windows, el `CMakeLists.txt` copia automáticamente las DLL de OpenCV (`x64/vc16/bin`) junto al ejecutable después de compilar.

Para ejecutar, **el directorio de trabajo debe ser la raíz del proyecto**, ya que el programa busca la carpeta `gray` con una ruta relativa:

```bash
./build/Release/distanciaHistogramas.exe
```

Se abrirá una ventana titulada **"Imagen"** con la matriz de distancias; presionar cualquier tecla para cerrarla.

## Interpretación del resultado

La ventana muestra una imagen de 100×100 pixeles donde cada pixel $(i, j)$ representa la distancia entre la imagen $i$ y la imagen $j$:

- **Pixeles oscuros** → distancia pequeña → histogramas parecidos.
- **Pixeles claros** → distancia grande → histogramas muy diferentes.
- La **diagonal principal es negra**, pues cada imagen se compara consigo misma.
- La imagen es **simétrica** respecto a la diagonal.
- Filas/columnas casi completamente claras corresponden a imágenes cuya distribución de grises es atípica respecto al resto.

Como la selección es aleatoria, el resultado cambia en cada ejecución.

## Consideraciones

- La carpeta `gray` debe contener **al menos 100 imágenes** legibles; el programa toma exactamente 100 y asume que todas se cargaron correctamente.
- La normalización `NORM_MINMAX` es relativa a cada ejecución: el valor 255 corresponde a la distancia máxima encontrada en esa muestra, no a un valor absoluto.
