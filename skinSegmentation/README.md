# Skin Segmentation

La **detección de piel** consiste en encontrar los pixeles de una imagen que tienen color de piel humana. Es un paso previo común para localizar caras, manos o gestos, porque el color de la piel no depende de la orientación ni del tamaño y es rápido de evaluar. Es una técnica **basada en pixeles**: cada pixel se clasifica como piel o no piel de forma independiente, solo con sus valores de color.

La segmentación produce una **máscara binaria** (piel = 1 / blanco, fondo = 0 / negro), pero esa máscara suele tener imperfecciones: puntos aislados, pequeños huecos y discontinuidades. Para limpiarla se usan **operaciones morfológicas** (erosión y dilatación), que sí toman en cuenta la vecindad de cada pixel.

En esta práctica, con la imagen `michael.jpg`:
1. Se convierte la imagen a los espacios de color **ARGB**, **HSV** y **YCrCb**.
2. Cada pixel se clasifica como piel o no piel con los umbrales propuestos por Kolkur et al. en [Skin_Detector.pdf](Skin_Detector.pdf) (función `check`).
3. Se construye la máscara binaria inicial (ventana *"antes"*).
4. Se aplica una **erosión** con un elemento estructurante de $3 \times 3$ (ventana *"medio"*).
5. Se aplica una **dilatación** con el mismo elemento (ventana *"Final"*). Erosión seguida de dilatación es una **apertura**.
6. Como en el artículo, se muestra la imagen original con los pixeles que no son piel en negro (ventana *"Piel"*).

## Estructura del proyecto

```
skinSegmentation/
├── CMakeLists.txt      # Configuración de compilación (C++17 + OpenCV)
├── main.cpp            # Punto de entrada: llama a execute()
├── comp.hpp            # Declaraciones de funciones e includes
├── comp.cpp            # Implementación de la práctica
├── michael.jpg         # Imagen de prueba
└── Skin_Detector.pdf   # Artículo con los umbrales de piel
```

## Fundamento

### Espacios de color

El artículo *Human Skin Detection Using RGB, HSV and YCbCr Color Models* (Kolkur, Kalbande, Shimpi, Bapat y Jatakia, 2017) propone combinar tres espacios de color, ya que cada uno aporta información distinta y su combinación da mayor precisión que cualquiera por separado:

| Espacio | Componentes | Qué aporta |
|---|---|---|
| **RGB** (ARGB) | Rojo, verde, azul (+ alfa, la opacidad) | Es el formato de almacenamiento por defecto. En la piel el rojo domina sobre el verde y el azul. |
| **HSV** | Tono (*Hue*), saturación, valor (brillo) | Separa el tono del brillo; la piel ocupa un rango estrecho de tonos rojizos-anaranjados. |
| **YCbCr** | Luminancia $Y$ y crominancias $C_b$, $C_r$ | Separa explícitamente la luz del color, por lo que es menos sensible a la iluminación. $C_r$ mide la diferencia del rojo respecto a una referencia y $C_b$ la del azul. |

### Reglas de piel (función `check`)

Un pixel es piel si cumple **cualquiera** de las dos condiciones siguientes. Ambas comparten las reglas de RGB y solo cambia el tercer espacio de color.

**Reglas comunes de RGB:**

$$
R > 95, \quad G > 40, \quad B > 20, \quad R > G, \quad R > B, \quad |R - G| > 15, \quad A > 15
$$

El rojo debe ser intenso y dominante, con suficiente diferencia respecto al verde para descartar grises y amarillos.

**Condición 1: RGB + HSV**

$$
0 \leq H \leq 50 \quad \text{y} \quad 0.23 \leq S \leq 0.68
$$

**Condición 2: RGB + YCbCr**

$$
C_r > 135, \quad C_b > 85, \quad Y > 80
$$

y además $C_r$ debe quedar dentro de una región delimitada por cinco rectas en el plano $C_b$–$C_r$:

$$
\begin{aligned}
C_r &\leq 1.5862\,C_b + 20 \\
C_r &\geq 0.3448\,C_b + 76.2069 \\
C_r &\geq -4.5652\,C_b + 234.5652 \\
C_r &\leq -1.15\,C_b + 301.75 \\
C_r &\leq -2.2857\,C_b + 432.85
\end{aligned}
$$

En el artículo, este método obtuvo una **precisión de 89.33 %** y una **exactitud de 94.43 %** sobre imágenes del conjunto Pratheepan:

$$
\text{Precisión} = \frac{TP}{TP + FP}
\qquad
\text{Exactitud} = \frac{TP + TN}{TP + TN + FP + FN}
$$

### ¿Por qué morfología binaria?

La máscara inicial depende solo del color, así que aparecen:
- **Puntos aislados**: pixeles del fondo con color parecido a la piel (madera, ropa, paredes cálidas).
- **Pequeños huecos**: pixeles de piel con sombras o brillos que quedan fuera de los umbrales.
- **Discontinuidades**: regiones de piel partidas.

Las operaciones morfológicas corrigen la forma de la máscara usando un **elemento estructurante**: una plantilla cuya forma indica qué posiciones de la vecindad participan. Su centro es el punto de referencia. En esta práctica se usa un cuadrado de $3 \times 3$ con todas las posiciones activas:

$$
B = \begin{bmatrix} 1 & 1 & 1 \\ 1 & \boxed{1} & 1 \\ 1 & 1 & 1 \end{bmatrix}
$$

### Erosión

$$
A \ominus B = \{ z \in \mathbb{Z}^2 \mid B_z \subseteq A \}, \qquad B_z = \{ z + b \mid b \in B \}
$$

Es el conjunto de posiciones $z$ en las que el elemento estructurante, trasladado a $z$, queda **completamente contenido** en el objeto $A$. Con el cuadrado de $3 \times 3$: **un pixel se conserva solo si él y sus ocho vecinos pertenecen al objeto**.

- **Reduce** los objetos, eliminando una capa de pixeles en sus bordes. Por ejemplo, un bloque de $5 \times 5$ queda en $3 \times 3$, y uno de $3 \times 3$ queda en un solo pixel.
- **Elimina** los puntos aislados y las regiones más delgadas que el elemento estructurante.

### Dilatación

$$
A \oplus B = \{ a + b \mid a \in A,\ b \in B \}
$$

Es la unión de las posiciones que cubre $B$ al colocar su punto de referencia en cada pixel de $A$: **cada pixel del objeto extiende su presencia a la vecindad** definida por el elemento estructurante. Con el cuadrado de $3 \times 3$, un pixel se marca si él **o cualquiera** de sus ocho vecinos pertenece al objeto.

- **Expande** los objetos, agregando una capa de pixeles en sus bordes. Por ejemplo, un bloque de $3 \times 3$ queda en $5 \times 5$.
- Como $B$ incluye su origen, el resultado contiene al objeto original.
- **Rellena** huecos y une regiones cercanas.

### Apertura y cierre: el orden importa

| Operación | Definición | Efecto |
|---|---|---|
| **Apertura** | $A \circ B = (A \ominus B) \oplus B$ | Erosiona y luego dilata. Elimina puntos aislados: lo que desaparece en la erosión no se recupera. Los objetos grandes vuelven aproximadamente a su tamaño. |
| **Cierre** | $A \bullet B = (A \oplus B) \ominus B$ | Dilata y luego erosiona. Rellena huecos pequeños; el contorno exterior vuelve a reducirse. |

**Este programa aplica una apertura** (una iteración de erosión y una de dilatación).

## Implementación

Todo el código está en [comp.cpp](comp.cpp):

| Función | Descripción |
|---|---|
| `void execute()` | Carga `michael.jpg` y la convierte a BGRA, HSV y YCrCb con `cvtColor`. Recorre cada pixel, extrae sus componentes y llama a `check`; si es piel, marca 255 en la matriz `skin`. Después aplica la erosión y la dilatación manualmente, muestra la máscara en cada etapa y, al final, copia la imagen original usando la máscara (`copyTo`) para dejar en negro lo que no es piel. |
| `bool check(r, g, b, a, h, s, v, y, cr, cb)` | Implementa las dos condiciones del artículo (RGB + HSV **o** RGB + YCbCr) y devuelve `true` si el pixel es piel. |

### Detalles de la conversión de color

- **BGRA**: OpenCV guarda los canales en orden `B, G, R, A`; el código los reasigna a `b, g, r, a`.
- **HSV**: en imágenes de 8 bits, OpenCV guarda el tono como $H/2$ (de 0 a 180 en lugar de 0 a 360°), así que se **multiplica por 2** para tenerlo en grados, como en el artículo ($0° \leq H \leq 50°$). La saturación va de 0 a 255, por lo que se divide entre 255 para llevarla al rango $[0, 1]$.
- **YCrCb**: OpenCV devuelve los canales en orden `Y, Cr, Cb` (no `Y, Cb, Cr`), y así se leen en el código.

### Erosión y dilatación

Ambas se implementan a mano sobre `vector<vector<int>>`, recorriendo los pixeles interiores (de `1` a `size - 2`) y revisando los 9 pixeles del vecindario de $3 \times 3$:

| Operación | Condición para marcar 255 |
|---|---|
| Erosión | El centro **y** sus 8 vecinos valen 255 (AND). |
| Dilatación | El centro **o** alguno de sus 8 vecinos vale 255 (OR). |

Cada operación escribe en una matriz nueva y después reemplaza a `skin`, de modo que los cambios no afectan a los pixeles que aún se están evaluando.

### Flujo

```
michael.jpg ──► cvtColor ──► BGRA, HSV, YCrCb
                                  │
                                  ▼  (por cada pixel)
                     check(): RGB+HSV  o  RGB+YCbCr
                                  │
                                  ▼
                     máscara binaria ──► imshow("antes")
                                  │
                                  ▼
                     erosión 3×3 (AND) ──► imshow("medio")
                                  │
                                  ▼
                     dilatación 3×3 (OR) ──► imshow("Final")
                                  │
                                  ▼
                     original.copyTo(máscara) ──► imshow("Piel")
```

## Interpretación del resultado

| Ventana | Contenido | Qué observar |
|---|---|---|
| **"Antes"** | Máscara de piel directa de `check`. | La piel aparece en blanco, pero con puntos blancos sueltos en el fondo y huecos negros dentro de la piel (ojos, cejas, sombras, brillos). |
| **"Medio"** | Máscara después de la erosión. | Los puntos aislados desaparecen, pero las regiones de piel se adelgazan y los huecos crecen. |
| **"Final"** | Máscara después de la dilatación (apertura completa). | Las regiones de piel recuperan aproximadamente su tamaño, sin el ruido que eliminó la erosión. Los huecos internos se mantienen o se reducen ligeramente. |
| **"Piel"** | Imagen original con los pixeles que no son piel en negro. | Solo quedan visibles las zonas detectadas como piel, con su color original. |

## Consideraciones

- **Canal alfa**: al convertir de BGR a BGRA, OpenCV asigna $A = 255$ a todos los pixeles (la imagen JPG es completamente opaca), por lo que la condición $A > 15$ siempre se cumple. Se mantiene para respetar las reglas del artículo, que trabaja con imágenes ARGB; solo tendría efecto con imágenes con transparencia.
- **Fórmula de YCbCr**: el artículo presenta una conversión simplificada ($C_r = R - Y$, $C_b = B - Y$), mientras que OpenCV usa el estándar BT.601 con un desplazamiento de 128 en $C_r$ y $C_b$. Los umbrales del artículo ($C_r > 135$, $C_b > 85$) corresponden a esta segunda convención, la que usa OpenCV.
- **Bordes de la imagen**: la erosión y la dilatación solo recorren los pixeles interiores, por lo que la primera y la última fila y columna siempre quedan en negro en las ventanas *"medio"* y *"Final"*.
- **Apertura vs. cierre**: la apertura elimina el ruido del fondo, pero no rellena los huecos dentro de la piel. Si se quisieran cerrar esos huecos, se podría aplicar después un cierre (dilatación → erosión), o usar más iteraciones o un elemento estructurante más grande, a costa de perder detalle en los bordes.
- **Limitaciones del color**: al ser un método basado solo en color, fondos con tonos cálidos (madera, arena, ropa beige) pueden clasificarse como piel, y la piel en sombra o con iluminación muy fría puede no detectarse. El artículo menciona que la iluminación, el tono de piel y los colores del fondo afectan los umbrales.
