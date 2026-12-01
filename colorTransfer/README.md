# Transferencia de color entre imágenes

La **transferencia de color** toma las características de color de una imagen de referencia y se las impone a otra.

El método de Reinhard et al. (2001) lo hace con un análisis estadístico simple: se calcula la **media** y la **desviación estándar** de cada canal en ambas imágenes, y se ajustan los pixeles de la imagen a modificar para que su distribución de color tenga la media y la dispersión de la referencia.

En esta práctica:
1. Se cargan la imagen a modificar (`imagenS.png`) y la imagen de referencia (`imagenR.png`).
2. Se calculan la media y la desviación estándar de cada canal de color de ambas imágenes con `cv::meanStdDev`.
3. Cada pixel de `imagenS` se centra en cero, se escala por la razón de desviaciones y se desplaza a la media de la referencia.
4. Se muestra la imagen resultante.

## Estructura del proyecto

```
colorTransfer/
├── CMakeLists.txt   # Configuración de compilación (C++17 + OpenCV)
├── main.cpp         # Punto de entrada: llama a execute()
├── comp.hpp         # Declaraciones de funciones e includes
├── comp.cpp         # Implementación de la práctica
├── imagenS.png      # Imagen a modificar (source)
└── imagenR.png      # Imagen de referencia (de donde se toman los colores)
```

## Fundamento

### Estadísticas de color

Para cada canal $c$ de una imagen con $N$ pixeles:

$$
\mu^c = \frac{1}{N} \sum_{p} I^c(p)
\qquad
\sigma^c = \sqrt{\frac{1}{N} \sum_{p} \big(I^c(p) - \mu^c\big)^2}
$$

- La **media** $\mu$ indica el tono general: una media alta en el canal rojo da un aspecto cálido.
- La **desviación estándar** $\sigma$ indica la dispersión: un valor alto da más contraste o saturación en ese canal.

Según el artículo, para transferir el "aspecto" de una imagen a otra **la media y la desviación estándar de cada eje son suficientes**.

### Transferencia

Con $s$ la imagen a modificar y $r$ la referencia, para cada canal:

1. **Restar la media** de la imagen a modificar:
$$
I^{*} = I - \mu_s
$$
2. **Escalar** por la razón de desviaciones estándar, para que la dispersión coincida con la de la referencia:
$$
I' = \frac{\sigma_r}{\sigma_s} \, I^{*}
$$
3. **Sumar la media de la referencia** (en lugar de la media que se restó):
$$
I_\text{final} = I' + \mu_r
$$

En una sola expresión:

$$
I_\text{final}(p) = \frac{\sigma_r}{\sigma_s}\big(I(p) - \mu_s\big) + \mu_r
$$

Después de esta transformación, la imagen resultante tiene, en cada canal, exactamente la media y la desviación estándar de la referencia (antes de recortar los valores al rango 0–255).

### El espacio de color $l\alpha\beta$

En RGB los canales están muy **correlacionados**: si un pixel tiene el azul alto, normalmente también tiene altos el rojo y el verde. Por eso modificar cada canal por separado puede producir cambios de color poco coherentes. Reinhard et al. proponen trabajar en el espacio **$l\alpha\beta$** de Ruderman et al., que minimiza la correlación entre canales en imágenes naturales:

1. **RGB → XYZ → LMS** (respuesta de los conos del ojo). Combinando ambas matrices:
$$
\begin{bmatrix} L \\ M \\ S \end{bmatrix} =
\begin{bmatrix} 0.3811 & 0.5783 & 0.0402 \\ 0.1967 & 0.7244 & 0.0782 \\ 0.0241 & 0.1288 & 0.8444 \end{bmatrix}
\begin{bmatrix} R \\ G \\ B \end{bmatrix}
$$
2. **Logaritmo**, para reducir el sesgo de los datos: $\mathbf{L} = \log L$, $\mathbf{M} = \log M$, $\mathbf{S} = \log S$.
3. **LMS logarítmico → $l\alpha\beta$**:
$$
\begin{bmatrix} l \\ \alpha \\ \beta \end{bmatrix} =
\begin{bmatrix} \frac{1}{\sqrt{3}} & 0 & 0 \\ 0 & \frac{1}{\sqrt{6}} & 0 \\ 0 & 0 & \frac{1}{\sqrt{2}} \end{bmatrix}
\begin{bmatrix} 1 & 1 & 1 \\ 1 & 1 & -2 \\ 1 & -1 & 0 \end{bmatrix}
\begin{bmatrix} \mathbf{L} \\ \mathbf{M} \\ \mathbf{S} \end{bmatrix}
$$

| Canal | Significado |
|---|---|
| $l$ | Acromático (luminancia), $\propto r + g + b$ |
| $\alpha$ | Amarillo–azul, $\propto r + g - b$ |
| $\beta$ | Rojo–verde, $\propto r - g$ |

Como estos ejes casi no están correlacionados, se pueden modificar por separado sin que aparezcan artefactos de color entre canales. Al terminar se aplican las transformaciones inversas ($l\alpha\beta$ → LMS logarítmico → potencia de 10 → LMS → RGB).

### Calidad del resultado

El resultado depende de que ambas imágenes tengan una **composición parecida**. Si la imagen a modificar tiene mucho pasto y la referencia mucho cielo, las estadísticas globales no corresponden y la transferencia falla. El artículo propone seleccionar **muestras** (*swatches*) de regiones equivalentes (pasto con pasto, cielo con cielo) y transferir las estadísticas de cada par por separado.

## Implementación

Todo el código está en [comp.cpp](comp.cpp):

| Función | Descripción |
|---|---|
| `void execute()` | Carga `imagenS.png` e `imagenR.png` en color, obtiene media y desviación estándar por canal con `cv::meanStdDev`, aplica la transferencia a cada pixel y canal de una copia de `imagenS`, recorta los valores al rango 0–255 con `cv::saturate_cast<uchar>` y muestra el resultado. |

La transformación de cada canal `k` del pixel `(i, j)` es:

```cpp
double val = (desvR[k] / desvS[k]) * (vec[k] - mediaS[k]) + mediaR[k];
imgF.at<cv::Vec3b>(i, j)[k] = cv::saturate_cast<uchar>(val);
```

`cv::meanStdDev` devuelve un `cv::Scalar` con un valor por canal; como las imágenes se cargan en BGR, `k = 0, 1, 2` corresponde a azul, verde y rojo.

### Flujo

```
imagenS.png ──► meanStdDev ──► μ_s, σ_s (por canal)
imagenR.png ──► meanStdDev ──► μ_r, σ_r (por canal)
                                   │
                                   ▼  (por cada pixel y canal de imagenS)
                 (σ_r / σ_s) · (I − μ_s) + μ_r
                                   │
                                   ▼
                 saturate_cast<uchar> ──► imshow("imgF")
```

## Interpretación del resultado

- La imagen **"imgF"** conserva la **forma y el contenido** de `imagenS` (cada pixel se transforma con una función lineal de su propio valor, así que los bordes y detalles no cambian).
- Su **paleta** se acerca a la de `imagenR`: el tono general (media) y el contraste o saturación de cada canal (desviación estándar).
- Si la referencia es, por ejemplo, un atardecer, el resultado se verá más cálido y anaranjado; si es una escena nocturna, más oscuro y azulado.
- Cuando las composiciones de las imágenes son muy distintas, los colores pueden verse poco naturales o con tonos extraños.