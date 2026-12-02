# Caracterización de texturas mediante bordes

Un **borde** es una zona de la imagen donde la intensidad cambia significativamente; suele indicar el límite entre dos regiones o estructuras, la detección de bordes compara cada pixel con su **vecindad**, por lo que ya incorpora información local de la estructura de la imagen.

Cada borde puede describirse como un vector con dos propiedades: su **magnitud** (qué tan fuerte es el cambio de intensidad) y su **orientación** (en qué dirección ocurre el cambio). 

En esta práctica, con las texturas de la base de datos de Brodatz:
1. Se cargan todas las imágenes .tiff de la carpeta textures en escala de grises.
2. A cada imagen se le aplica el operador de Prewitt para obtener, en cada pixel, la magnitud y la orientación del borde.
3. Se construyen dos histogramas normalizados: uno de magnitudes (15 contenedores) y otro de orientaciones (9 contenedores).
4. Cada histograma se reduce a un solo escalar (su valor esperado) para ubicar la imagen en un espacio de características de dos ejes: *magnitud* × *orientación*.
5. Se visualiza el espacio como una gráfica de dispersión, donde el tamaño de cada punto indica cuántas imágenes caen en esa celda.

## Estructura del proyecto

```
caracterizacionBordes/
├── CMakeLists.txt   # Configuración de compilación (C++17 + OpenCV)
├── main.cpp         # Punto de entrada: llama a start()
├── comp.hpp         # Declaraciones de funciones, variables globales e includes
├── comp.cpp         # Implementación de la práctica
└── textures/        # Banco de texturas de Brodatz (.tiff) — no incluido en el repositorio
```

## Fundamento

### Detección de bordes por diferencias

El cambio de intensidad se revela comparando pixeles adyacentes, la diferencia horizontal detecta bordes **verticales** y la diferencia vertical detecta bordes **horizontales**:

$$
E_x(x, y) = |P(x, y) - P(x+1, y)| \qquad E_y(x, y) = |P(x, y) - P(x, y+1)|
$$

### Operador de Prewitt

Prewitt usa una vecindad de $3 \times 3$ que integra información de tres filas (o tres columnas) para estimar cada componente, lo que lo hace menos sensible al ruido que una diferencia simple. Las plantillas usadas en [comp.cpp](comp.cpp) son:

$$
M_x = \begin{bmatrix} -1 & 0 & 1 \\ -1 & 0 & 1 \\ -1 & 0 & 1 \end{bmatrix}
\qquad
M_y = \begin{bmatrix} -1 & -1 & -1 \\ 0 & 0 & 0 \\ 1 & 1 & 1 \end{bmatrix}
$$

- $M_x$ mide el cambio de intensidad en $x$ → responde a bordes verticales.
- $M_y$ mide el cambio de intensidad en $y$ → responde a bordes horizontales.

Otros operadores que se pudieron utilizar son el de **Roberts** (diferencias diagonales en $2 \times 2$), **Sobel** (Prewitt con peso $2$ en el centro, lo que añade un ligero suavizado) y el **Laplaciano** (segunda derivada: busca cruces por cero en lugar de máximos).

Las respuestas de las dos plantillas se interpretan como las componentes de un vector:

$$
M(x, y) = \sqrt{M_x(x, y)^2 + M_y(x, y)^2}
\qquad
\theta(x, y) = \operatorname{atan2}\big(M_y(x, y),\, M_x(x, y)\big)
$$

- **Magnitud** $M$: intensidad o fuerza del borde.
- **Dirección** $\theta$: orientación del cambio; los signos de $M_x$ y $M_y$ determinan el cuadrante.

### Histogramas de magnitud y orientación

**Orientación.** `atan2` devuelve ángulos en $(-180°, 180°]$. Como un borde a $\theta$ y a $\theta + 180°$ tiene la misma orientación, los ángulos negativos se llevan a $[0°, 180°)$ sumando $180°$. Después se cuantizan en $B = 9$ contenedores de $\Delta\theta = 180° / 9 = 20°$:

| $b_0$ | $b_1$ | $b_2$ | $b_3$ | $b_4$ | $b_5$ | $b_6$ | $b_7$ | $b_8$ |
|---|---|---|---|---|---|---|---|---|
| 0°–20° | 20°–40° | 40°–60° | 60°–80° | 80°–100° | 100°–120° | 120°–140° | 140°–160° | 160°–180° |

**Magnitud.** Se cuantiza en 15 contenedores de ancho 17 ($15 \times 17 = 255$). Las magnitudes de $255$ o más se acumulan en el último contenedor.

Cada pixel incrementa en 1 un solo contenedor de cada histograma:

$$
H(b) = \sum_{x, y} \mathbf{1}\big[\theta(x, y) \in b\big]
$$

Después se normaliza por frecuencia relativa para que el resultado no dependa del tamaño de la imagen:

$$
\hat{H}(b) = \frac{H(b)}{\sum_i H(i)}, \qquad \sum_b \hat{H}(b) = 1
$$

### Del histograma a un escalar

Para representar cada imagen como **un punto** en un plano de dos ejes, cada histograma normalizado se reduce a un escalar con su **valor esperado** (el índice de contenedor promedio, ponderado por su frecuencia):

$$
\bar{m} = \sum_{i=0}^{14} i \cdot \hat{H}_M(i)
\qquad
\bar{\theta} = \sum_{j=0}^{8} j \cdot \hat{H}_\theta(j)
$$

- $\bar{m}$ cerca de 0 → la textura tiene bordes débiles (es suave u homogénea); valores altos → bordes fuertes y contrastados.
- $\bar{\theta}$ indica hacia qué contenedor de orientación se concentra el "centro de masa" de las direcciones de borde.

Los dos valores se truncan a entero y la imagen se suma a la celda $(\lfloor\bar{m}\rfloor, \lfloor\bar{\theta}\rfloor)$ de una matriz `espacio` de $15 \times 9$.

### Flujo

```
textures/*.tiff ──► obtImg() ──► N texturas en escala de grises
                                     │
                                     ▼  (por cada imagen)
                    Prewitt: kernelMx / kernelMy ──► M(x,y), θ(x,y)
                                     │
                                     ▼
                     llenarBins() ──► MBins[15], thetaBins[9]
                                     │
                                     ▼
                     normalizar() ──► MNorm, thetaNorm
                                     │
                                     ▼
              fill(): valor esperado ──► espacio[m̄][θ̄]++
                                     │
                                     ▼
          mostrarScatter() ──► imshow("Espacio de caracteristicas")
```

## Interpretación del resultado

La ventana muestra una cuadrícula de $15 \times 9$ celdas:

- **Eje X (Magnitud)**: contenedor promedio de magnitud. Hacia la izquierda están las texturas suaves o de bajo contraste; hacia la derecha, las de bordes marcados.
- **Eje Y (Orientación)**: contenedor promedio de orientación, con 0 abajo (≈0°) y 8 arriba (≈160°–180°).
- **Cada círculo** es una celda ocupada; el número dentro indica cuántas texturas cayeron ahí.
- Texturas que caen en la **misma celda o en celdas cercanas** tienen bordes de fuerza y orientación parecidas; texturas alejadas son distintas en ese sentido.

A diferencia de la práctica de histogramas de intensidad, el resultado es **determinista**: siempre se procesan todas las imágenes de la carpeta.