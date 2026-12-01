# Tracking de una textura con la webcam

Una **textura** es la organización de las variaciones de intensidad en el espacio: no basta con saber qué intensidades hay, importa **cómo están distribuidas**. Por eso, a diferencia del histograma de intensidades, los descriptores de textura (Haralick, Unser y LBP) comparan cada pixel con sus vecinos y resumen esas relaciones en un histograma.

Si una región de la imagen se describe con un histograma de textura, es posible buscarla en los cuadros siguientes de un video: la ventana cuyo histograma se parezca más al de la región original es, con mayor probabilidad, la misma superficie en su nueva posición.

En esta práctica, con la webcam:
1. Se captura un cuadro y el usuario selecciona una región rectangular que contenga una textura visible.
2. La región se convierte a escala de grises, se calcula su mapa **LBP** y se construye el histograma normalizado de referencia (256 valores).
3. En cada cuadro nuevo se evalúan ventanas del mismo tamaño alrededor de la última posición conocida, desplazándolas con un paso configurable (5 pixeles).
4. Para cada ventana se calcula su histograma LBP y su **distancia $L_1$** al histograma de referencia.
5. Se dibuja el rectángulo con menor distancia sobre el video, junto con la distancia obtenida y los cuadros procesados por segundo (FPS).

Siendo así que el rectángulo se mantendrá alrededor de la selección original del usuario, y si el usuario mueve la computadora (cámara) lentamente el cuadro va a permanecer cerca una región similar a la original (si no es que la misma), aunque ante movimientos bruscos/rápidos se perderá la selección y se escogerá la que más se le parezca.

## Estructura del proyecto

```
trackingTextura/
├── CMakeLists.txt   # Configuración de compilación (C++17 + OpenCV)
├── main.cpp         # Punto de entrada: llama a camara()
├── comp.hpp         # Declaraciones de funciones, variable global e includes
└── comp.cpp         # Implementación de la práctica
```

## Fundamento

### Textura y escala

Una misma superficie revela patrones distintos según el nivel de detalle observado: de lejos predomina un aspecto uniforme, de cerca aparece el patrón y en detalle fino se distinguen irregularidades. **La textura observada depende de la escala de análisis**, y en visión por computadora el tamaño del vecindario determina qué patrones se describen. Esto es importante para el tracking: si el objeto se acerca o se aleja de la cámara, su textura cambia de escala aunque sea la misma superficie.

### LBP (Local Binary Pattern)

El LBP compara la intensidad de cada vecino con la del pixel central y convierte esas comparaciones en un código binario que describe cómo se distribuyen los tonos alrededor del centro.

En un vecindario de $3 \times 3$, con centro $g_c$ y vecinos $g_p$:

$$
b_p = \begin{cases} 1 & \text{si } g_p \geq g_c \\ 0 & \text{si } g_p < g_c \end{cases}
\qquad
\text{LBP} = \sum_{p=0}^{7} b_p \, 2^p
$$

El recorrido empieza en la esquina superior izquierda ($p = 0$) y avanza en **sentido horario**, por lo que los pesos quedan:

|     |     |     |
|:---:|:---:|:---:|
| 1   | 2   | 4   |
| 128 | $g_c$ | 8 |
| 64  | 32  | 16  |

El centro no genera un bit, así que hay 8 bits y **256 códigos posibles** (0–255).

#### Ejemplo de cálculo manual

| Intensidades | | | → | Bits ($g_c = 100$) | | |
|:---:|:---:|:---:|:---:|:---:|:---:|:---:|
| 120 | 110 | 100 | | 1 | 1 | 1 |
| 130 | **100** | 80 | | 1 | · | 0 |
| 90 | 70 | 60 | | 0 | 0 | 0 |

- $120 \geq 100 \to 1$, $110 \geq 100 \to 1$, $100 \geq 100 \to 1$ (la igualdad cuenta como 1).
- $80 < 100 \to 0$, $60 \to 0$, $70 \to 0$, $90 \to 0$, $130 \geq 100 \to 1$.

$$
\text{LBP} = 1 + 2 + 4 + 0 + 0 + 0 + 0 + 128 = 135_{10} = 10000111_2
$$

(Los bits se escriben de $b_7$ a $b_0$.)

#### Mapa LBP e histograma

Se desplaza el vecindario por toda la región y se calcula un código para cada pixel que tenga sus ocho vecinos. Sin relleno de bordes, una imagen de $H \times W$ produce un mapa de $(H-2) \times (W-2)$ y $N = (H-2)(W-2)$ códigos.

Después se cuenta cuántas veces aparece cada código y se normaliza:

$$
H(k) = \left|\{(x, y) : \text{LBP}(x, y) = k\}\right|
\qquad
h(k) = \frac{H(k)}{N}
\qquad
\sum_{k=0}^{255} h(k) = 1
$$

El descriptor es $\mathbf{h} = [h(0), h(1), \dots, h(255)]$: **256 componentes**. Al normalizar, el histograma no depende del tamaño de la región.

### Distancia $L_1$

Dos texturas se comparan con la distancia $L_1$ (suma de diferencias absolutas) entre sus histogramas normalizados:

$$
d_{L_1}(A, B) = \sum_{k=0}^{255} |h_A(k) - h_B(k)|
$$

- $d = 0$: ambos histogramas son idénticos.
- Como cada histograma suma 1, el valor máximo es $d = 2$ (histogramas sin ningún código en común).
- **Menor distancia → mayor similitud.**

### Posibilidad de usar otros descriptores de textura: Haralick y Unser

La actividad permite usar también estos descriptores; esta implementación usa LBP, pero el resto del programa (búsqueda por ventanas y comparación de descriptores) es el mismo con cualquiera de ellos.

**Haralick (GLCM).** Se cuantiza la imagen en $G$ niveles y se construye la matriz de coocurrencia $C_\theta(i, j)$, que cuenta cuántas veces aparece el nivel $i$ junto al nivel $j$ a una distancia $d$ y dirección $\theta \in \{0°, 45°, 90°, 135°\}$. Cada matriz se normaliza, $P_\theta(i, j) = C_\theta(i, j) / \sum C_\theta$, y de ella se extraen características como el contraste $f_2 = \sum (i-j)^2 p(i,j)$ o la entropía $f_9 = -\sum p(i,j) \ln p(i,j)$. Para cada característica se toma la media y el rango de las cuatro direcciones: con $K$ características se obtienen $2K$ valores (28 con las 14 originales).

**Unser (suma y diferencia).** Para cada par de vecinos $(i, j)$ se calcula $s = i + j$ y $d = i - j$ (la diferencia conserva su signo) y se construyen los histogramas $H_s$ y $H_d$ por dirección, normalizados por el número de pares válidos. De ellos se obtienen media, varianza, contraste $\sum d^2 p_d(d)$, homogeneidad, entropía, etc. Es más ligero que la GLCM: dos histogramas de $2G-1$ valores en lugar de una matriz $G \times G$.

## Implementación

Todo el código está en [comp.cpp](comp.cpp):

| Función | Descripción |
|---|---|
| `void camara()` | Abre la webcam (`VideoCapture(0)`) y controla el ciclo principal con dos modos. **Selección**: muestra el video en la ventana *"Camara"*; al presionar `a` congela el cuadro y abre `selectROI` para elegir la región, la convierte a gris y calcula `histTextura`. **Seguimiento**: en cada cuadro llama a `buscar` y actualiza los FPS una vez por segundo con `getTickCount`. En cualquier modo, `q` termina; en seguimiento, `a` vuelve a selección. |
| `vector<double> descriptor(Mat image)` | Calcula el mapa LBP de la imagen en gris (sin relleno, $(H-2) \times (W-2)$), cuenta cada código en un histograma de 256 posiciones y lo divide entre el número de códigos. |
| `int lbp(Mat image, int a, int b)` | Calcula el código LBP del pixel `(a, b)`. Los desplazamientos de los 8 vecinos están en los arreglos `dy` y `dx`, ordenados en sentido horario desde la esquina superior izquierda ($p = 0$). Para cada vecino asigna $b_p = 1$ si es $\geq$ al centro y suma $2^p$ (`1 << p`). |
| `void buscar(Mat frame, int &x, int &y, int n, int m, int inc, int r, double fps)` | Evalúa todas las ventanas de $m \times n$ (ancho × alto) cuya esquina está en $(x + i, y + j)$, con $i, j \in [-r, r]$ en pasos de `inc`; omite las que salen del cuadro. Calcula el descriptor de cada una y se queda con la de menor distancia. Actualiza `x`, `y`, y dibuja el rectángulo verde, la distancia y los FPS en la ventana *"final"*. |
| `double diff(vector<double>& histTemp)` | Distancia $L_1$ entre el histograma de una ventana y `histTextura`. |

En la llamada actual, `buscar(frame, x, y, alto, ancho, 5, 60, fps)` usa **paso de 5 pixeles** y **radio de búsqueda de 60 pixeles**, es decir, $25 \times 25 = 625$ ventanas candidatas por cuadro. Ambos valores se pueden cambiar en esa línea de `camara()`.

### Flujo

```
webcam ──► "Camara" ──(tecla a)──► selectROI ──► región en gris
                                                     │
                                                     ▼
                                    descriptor() ──► histTextura (256)
                                                     │
              ┌──────────────────────────────────────┘
              ▼   (por cada cuadro nuevo)
   ventanas en (x±60, y±60), paso 5 ──► descriptor() de cada ventana
              │
              ▼
   diff(): distancia L1 con histTextura ──► ventana con menor distancia
              │
              ▼
   actualizar (x, y) ──► rectángulo + distancia + FPS ──► imshow("final")
```

### Controles

| Tecla | Acción |
|---|---|
| `a` (en *"Camara"*) | Congela el cuadro y abre la selección de la región. |
| Arrastrar + `ENTER` / `ESPACIO` | Confirma la región seleccionada e inicia el seguimiento. |
| `c` (durante la selección) | Cancela la selección. |
| `a` (en seguimiento) | Vuelve al modo de selección para elegir otra textura. |
| `q` | Termina el programa y libera la cámara. |

## Interpretación del resultado

La ventana **"final"** muestra el video con:

- Un **rectángulo verde** en la posición donde la textura se parece más a la referencia.
- **distancia**: la distancia $L_1$ de esa ventana. Valores cercanos a 0 indican que la ventana encontrada es muy parecida a la textura original; valores que se acercan a 2 indican que ninguna ventana se parece y probablemente se perdió la región.
- **fps**: cuadros procesados por segundo. Durante el primer segundo aparece en 0 porque todavía no se ha medido.

## Pruebas en clase: cuándo funciona y cuándo pierde la región

| Prueba | Predicción | Motivo |
|---|---|---|
| Desplazar lentamente la textura horizontal y verticalmente | **Funciona** | El desplazamiento entre cuadros queda dentro del radio de búsqueda (±60 px) y la textura no cambia de apariencia. Puede verse un pequeño "temblor" porque la posición solo se evalúa cada 5 px. |
| Aumentar la velocidad del movimiento | **Pierde la región** | Si entre dos cuadros la textura se mueve más de 60 px, queda fuera de la zona de búsqueda. Como evaluar 625 ventanas con LBP es costoso, los FPS son bajos y eso hace que el desplazamiento por cuadro sea todavía mayor. El desenfoque por movimiento también altera los códigos LBP. |
| Acercar y alejar el objeto | **Funciona solo con cambios pequeños** | El tamaño de la ventana es fijo y el LBP de $3 \times 3$ no es invariante a la escala: al acercarse, la ventana cubre solo una parte del patrón; al alejarse, incluye fondo. El histograma cambia y la distancia sube. |
| Introducir otra región con textura semejante | **Puede saltar a la otra región** | El programa solo elige la ventana con menor distancia; si la otra textura está dentro del radio de búsqueda y su histograma es parecido (o más parecido en ese cuadro), el rectángulo salta a ella. |

Otros casos:

- **Cambios de iluminación uniformes** (aclarar u oscurecer toda la escena): el seguimiento se mantiene, porque el LBP solo depende de si cada vecino es mayor o menor que el centro.
- **Rotar el objeto**: la distancia aumenta, porque los códigos LBP cambian con la rotación (un borde vertical y uno horizontal dan códigos diferentes).
- **Texturas lisas o con poco detalle**: casi todos los pixeles dan códigos parecidos (255 en zonas planas, con algo de variación por ruido de la cámara), así que el fondo puede tener una distancia similar y el rectángulo se desvía.
- **Oclusión**: el programa no detecta que perdió la región; siempre dibuja la mejor ventana aunque su distancia sea alta.
