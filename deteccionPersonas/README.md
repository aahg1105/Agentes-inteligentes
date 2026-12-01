# Detección y Seguimiento de personas

Para detectar personas se usa el descriptor **HOG** (*Histogram of Oriented Gradients*): describe la forma de un objeto con la distribución de las orientaciones de sus bordes, sin depender del color ni de la intensidad absoluta. Un clasificador **SVM** ya entrenado decide si cada ventana descrita con HOG contiene una persona.

En esta práctica, con la webcam:
1. Se capturan cuadros y se aplica el detector HOG + SVM de OpenCV (`getDefaultPeopleDetector`).
2. Se dibujan las cajas de todas las personas detectadas.
3. Se selecciona automáticamente a la persona con la **caja de mayor área** y se le asigna el identificador **ID1**.
4. En cada cuadro nuevo se compara la caja anterior con las nuevas detecciones mediante **IoU** (solapamiento) y se actualiza la caja de la persona seguida.
5. Se dibuja la trayectoria reciente del objetivo; si ninguna caja coincide se indica **"PERDIDO"**. La selección se puede reiniciar con una tecla.

## Estructura del proyecto

```
deteccionPersonas/
├── CMakeLists.txt   # Configuración de compilación (C++17 + OpenCV)
├── main.cpp         # Punto de entrada: llama a simple()
├── comp.hpp         # Declaraciones de funciones, detector global e includes
└── comp.cpp         # Implementación de la práctica
```

## Fundamento

### Gradiente con Sobel

Para cada pixel se usan las intensidades de su vecindario de $3 \times 3$ y se aplican los dos kernels de Sobel:

$$
G_x = \begin{bmatrix} -1 & 0 & 1 \\ -2 & 0 & 2 \\ -1 & 0 & 1 \end{bmatrix}
\qquad
G_y = \begin{bmatrix} -1 & -2 & -1 \\ 0 & 0 & 0 \\ 1 & 2 & 1 \end{bmatrix}
$$

(Convención: $x$ aumenta hacia la derecha y $y$ hacia abajo.) Con ellos se obtiene el gradiente $\nabla I = (G_x, G_y)$:

$$
m = \sqrt{G_x^2 + G_y^2}
\qquad
\theta = \operatorname{atan2}(G_y, G_x) \cdot \frac{180}{\pi}
$$

- **Magnitud** $m$: fuerza del cambio de intensidad.
- **Orientación** $\theta$: dirección de ese cambio. El gradiente apunta hacia intensidades mayores y es perpendicular al borde.

Para HOG **sin signo** se usa $\theta$ módulo $180°$.

### Histograma ponderado por magnitud

Cada pixel **vota** en el histograma de orientaciones de su celda con la **magnitud** de su gradiente, no con un simple conteo. Se usan 9 bins centrados en $0°, 20°, \dots, 160°$. Si $\theta$ cae entre dos centros, su voto se reparte entre ambos de forma proporcional a la cercanía (interpolación angular):

| Pixel | $\theta$ | $m$ | Voto |
|---|---|---|---|
| A | 20° | 10 | +10 al bin de 20° |
| B | 20° | 30 | +30 al bin de 20° |
| C | 30° | 20 | $20 \cdot \frac{40-30}{20} = 10$ al bin de 20°, $20 \cdot \frac{30-20}{20} = 10$ al bin de 40° |

Resultado: $h(20°) = 10 + 30 + 10 = 50$, $\ h(40°) = 10$. A y B tienen la misma orientación, pero B aporta tres veces más porque su gradiente es más fuerte; así, los bordes marcados pesan más que el ruido.

### De pixeles a celdas y bloques

- **Celda** ($8 \times 8$ pixeles): se calcula su histograma de 9 orientaciones.
- **Bloque** ($2 \times 2$ celdas $= 16 \times 16$ pixeles): se juntan los histogramas de sus 4 celdas, $\mathbf{v} = [h_A \mid h_B \mid h_C \mid h_D]$ (36 valores), y se **normalizan juntos**. Esta normalización por bloque da robustez ante cambios de iluminación y contraste.
- El bloque **se desplaza una celda** (8 pixeles), así que los bloques se solapan y cada celda participa en varios.

Todos los bloques se concatenan en un orden fijo para formar el vector HOG. Por ejemplo, en una imagen de $32 \times 32$ hay $4 \times 4$ celdas y $3 \times 3$ posiciones de bloque:

$$
\mathbf{x} = [\mathbf{b}_1 \mid \mathbf{b}_2 \mid \dots \mid \mathbf{b}_9] \quad\Rightarrow\quad 9 \text{ bloques} \times 36 = 324 \text{ características}
$$

### Clasificación con SVM

- **Entrenamiento**: muchos vectores HOG con sus etiquetas (persona / no persona) → se aprende el clasificador.
- **Uso**: vector HOG de una ventana nueva → clasificador entrenado → clase predicha.

OpenCV incluye un SVM ya entrenado para personas. Su ventana de detección es de $64 \times 128$ pixeles (proporción de una persona de pie), con celdas de $8 \times 8$, bloques de $16 \times 16$ y 9 orientaciones, lo que da un vector de 3780 características:

```cpp
cv::HOGDescriptor hog;
hog.setSVMDetector(cv::HOGDescriptor::getDefaultPeopleDetector());
```

Para encontrar personas de distintos tamaños, `detectMultiScale` recorre la imagen con la ventana de $64 \times 128$ y repite la búsqueda sobre versiones cada vez más reducidas de la imagen (pirámide de escalas).

### Seguimiento por IoU

Para decidir cuál de las nuevas detecciones es la persona seguida se usa la **intersección sobre unión** entre la caja anterior $A$ y cada caja nueva $B$:

$$
\text{IoU}(A, B) = \frac{|A \cap B|}{|A \cup B|} = \frac{|A \cap B|}{|A| + |B| - |A \cap B|}
$$

- $\text{IoU} = 1$: las cajas coinciden exactamente.
- $\text{IoU} = 0$: no se tocan.

Si la persona se mueve poco entre cuadros, su nueva caja se solapa mucho con la anterior; la caja con mayor IoU (si supera un umbral) se toma como la misma persona.

## Implementación

Todo el código está en [comp.cpp](comp.cpp):

| Función | Descripción |
|---|---|
| `double IoU(Rect& box1, Rect& box2)` | Calcula la intersección con el operador `&` de `cv::Rect`, la unión como $|A| + |B| - |A \cap B|$, y devuelve su cociente (0 si la unión es nula). |
| `void simple()` | Carga el SVM de personas en `hog`, abre la webcam (`VideoCapture(0)`) y en cada cuadro: detecta personas, selecciona o actualiza el objetivo, dibuja cajas y trayectoria, y atiende el teclado. |

### Parámetros de `detectMultiScale`

```cpp
hog.detectMultiScale(frame, detecciones, pesos,
                     0.2,             // hitThreshold
                     cv::Size(8, 8),  // winStride
                     cv::Size(16, 16),// padding
                     1.03,            // scale
                     0.8,             // finalThreshold (groupThreshold)
                     false);          // useMeanshiftGrouping
```

| Parámetro | Valor | Efecto |
|---|---|---|
| `hitThreshold` | 0.2 | Margen mínimo de la salida del SVM para aceptar una ventana. Mayor → menos falsos positivos, pero también menos detecciones. |
| `winStride` | 8 × 8 | Desplazamiento de la ventana de 64 × 128 entre evaluaciones (una celda). |
| `padding` | 16 × 16 | Borde añadido alrededor de la imagen para detectar personas cerca de las orillas. |
| `scale` | 1.03 | Factor entre niveles de la pirámide. Un valor cercano a 1 genera muchos niveles: detecta más tamaños, pero es más lento. |
| `finalThreshold` | 0.8 | Umbral de agrupación de cajas; se convierte a entero (0), así que **no se agrupan** las detecciones superpuestas. |

### Lógica de seguimiento

1. **Sin objetivo** (`follow == false`) y con detecciones: se elige la caja de **mayor área** (normalmente la persona más cercana a la cámara) y se activa el seguimiento.
2. **Con objetivo**: se calcula el IoU de `objF` con cada detección y se toma la mayor.
   - Si $\text{IoU} > 0.3$ → `objF` se actualiza con esa caja.
   - Si no → el objetivo se marca como perdido (`follow = false`).
3. **Dibujo**:
   - Todas las detecciones: rectángulo **azul** delgado.
   - Persona seguida: rectángulo **verde** grueso con la etiqueta **"ID1 (Seguido)"**.
   - Trayectoria: **línea amarilla** que une los centros de la caja en los últimos ~20 cuadros, con un punto **rojo** en cada centro.
   - Sin objetivo: texto **"PERDIDO"** en rojo y la trayectoria se borra.

### Flujo

```
webcam ──► frame ──► hog.detectMultiScale() ──► detecciones (cajas)
                                                    │
                  ┌─────────────────────────────────┴───────────────┐
                  ▼ (sin objetivo)                                   ▼ (siguiendo)
       caja de mayor área ──► objF, ID1               IoU(objF, cada caja) ──► mejor IoU
                                                                     │
                                              > 0.3 ──► objF = mejor caja
                                              ≤ 0.3 ──► PERDIDO
                  │                                                  │
                  └──────────────────────┬───────────────────────────┘
                                         ▼
              cajas azules + caja verde ID1 + trayectoria amarilla ──► imshow("hog")
```

### Controles

| Tecla | Acción |
|---|---|
| `a` | Reinicia la selección: suelta al objetivo y en el siguiente cuadro se elige de nuevo la caja de mayor área. |
| `ESC` | Termina el programa. |

## Interpretación del resultado

La ventana **"hog"** muestra el video con:

- **Cajas azules**: todas las personas detectadas en el cuadro actual. Como las detecciones no se agrupan, una misma persona puede aparecer con varias cajas superpuestas.
- **Caja verde "ID1 (Seguido)"**: la persona que se está siguiendo.
- **Línea amarilla**: el **seguimiento de la persona**, es decir, la trayectoria del centro de su caja en los cuadros recientes. Los puntos rojos marcan cada posición registrada.
- **"PERDIDO"**: en ese cuadro no hay objetivo, porque ninguna detección se solapó lo suficiente con la caja anterior o porque no se detectó a nadie.

## Situaciones de fallo

| Situación | Qué ocurre | Motivo |
|---|---|---|
| **Cambios de distancia** | Muy cerca de la cámara deja de detectar; muy lejos también. | Cerca, el cuerpo no cabe completo en el cuadro y el detector solo reconoce cuerpos completos. Lejos, la persona ocupa menos que la ventana mínima de 64 × 128 pixeles. |
| **Iluminación** | Con poca luz o contraluz fuerte disminuyen las detecciones. | La normalización por bloque compensa cambios de contraste moderados, pero si hay poca luz los gradientes son débiles y ruidosos, y la silueta pierde definición. |
| **Oclusiones** | Al taparse parte del cuerpo (detrás de una silla, un escritorio u otra persona) la caja desaparece y aparece "PERDIDO". | Sin la silueta completa, el vector HOG ya no se parece al de una persona de pie. |
| **Aparición de otra persona** | Si las cajas se cruzan, el ID puede pasar a la otra persona. Tras un "PERDIDO" se elige la caja de mayor área, que puede ser otra persona. | El seguimiento solo usa solapamiento geométrico (IoU), no la apariencia de la persona. |
| **Movimiento rápido** | El objetivo se pierde. | `detectMultiScale` con `scale = 1.03` es lento y baja los cuadros por segundo; entre dos cuadros la persona se desplaza tanto que el IoU con la caja anterior cae por debajo de 0.3. |

Se recomienda probar primero con una persona de cuerpo completo, cámara fija y movimiento moderado.

## Consideraciones

- **El detector de personas de OpenCV solo detecta a las personas cuando se ve el cuerpo completo.** El SVM de `getDefaultPeopleDetector()` fue entrenado con peatones de pie y de cuerpo entero en una ventana de 64 × 128; si solo se ve la cara, el torso o medio cuerpo (por ejemplo, sentado frente a la webcam), no hay detección.
- **La línea amarilla es el seguimiento de la persona**: une los centros de la caja verde en los cuadros recientes (máximo ~20 puntos) y se borra cuando el objetivo se pierde o se reinicia.
- El ID siempre es **ID1**: solo se sigue a una persona, y al perderla y volver a seleccionar se reutiliza el mismo ID aunque sea otra persona.
- "PERDIDO" dura un solo cuadro si hay otras detecciones: en el cuadro siguiente se vuelve a elegir automáticamente la caja de mayor área. No hay un periodo de espera para recuperar al objetivo original.
- Las cajas no se agrupan (`finalThreshold` se trunca a 0), así que el IoU se compara contra detecciones duplicadas de la misma persona. Usar un valor como `2` o activar `useMeanshiftGrouping` daría una sola caja por persona.
- El índice de la caja de mayor área se guarda en un `double` (`ind`); funciona, pero conviene que sea `int` o `size_t`.
- Solo se usa la webcam; para probar con un video basta con cambiar `VideoCapture(0)` por `VideoCapture("ruta/al/video.mp4")`.
