# Esqueleto de un objeto

El esqueleto de un objeto binario es una representación de su estructura central: reduce su grosor y conserva sus conexiones principales, de modo que describe la forma con pocas líneas. El esqueleto recorre el interior del objeto; no es su contorno.

Una forma de obtenerlo es a partir de la transformada de distancia: a cada pixel del objeto se le asigna su distancia al pixel de fondo más cercano. Los valores crecen hacia el interior, y las "crestas" de ese mapa (los pixeles que están más lejos del fondo que sus vecinos) marcan la estructura central.

En esta práctica, con la imagen binaria `images.png`:
1. Se calcula el mapa de distancias de cada pixel del objeto al fondo.
2. Se conservan los pixeles cuya distancia es mayor o igual que la de sus cuatro vecinos (arriba, abajo, izquierda y derecha).
3. Se muestra el resultado como una imagen binaria con el esqueleto en blanco.

El código incluye tres versiones del cálculo de distancias: una hecha a mano con recorridos por filas y columnas (`execute`, la que se ejecuta), una con `cv::distanceTransform` de OpenCV (`op1`) y otra con el algoritmo de dos pasadas (`op2`).

## Estructura del proyecto

```
esqueleto/
├── CMakeLists.txt   # Configuración de compilación (C++17 + OpenCV)
├── main.cpp         # Punto de entrada: llama a execute()
├── comp.hpp         # Declaraciones de funciones e includes
├── comp.cpp         # Implementación de la práctica (execute, op1, op2)
├── images.png       # Imagen binaria de prueba (execute y op1)
└── flux.png         # Imagen binaria de prueba (op2)
```

## Fundamento

### Imágenes binarias

Se trabaja con imágenes de dos valores: **objeto = 1 (blanco)** y **fondo = 0 (negro)**. El esqueleto es una de las operaciones sobre imágenes binarias junto con la dilatación, la erosión, la apertura y el cierre; a diferencia de ellas, no expande ni reduce el objeto de forma uniforme, sino que lo adelgaza hasta su eje central.

### Transformada de distancia

A cada pixel $p$ del objeto se le asigna la distancia al pixel de fondo más cercano:

$$
D(p) = \min_{q \,\in\, \text{fondo}} d(p, q)
$$

Los pixeles del fondo valen 0 y los valores aumentan hacia el interior del objeto. Ejemplo con un bloque de $5 \times 5$ dentro de una imagen de $7 \times 7$ (distancias en pixeles):

| Imagen binaria | | | | | | | → | Mapa de distancias | | | | | | |
|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|
| 0 | 0 | 0 | 0 | 0 | 0 | 0 | | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| 0 | 1 | 1 | 1 | 1 | 1 | 0 | | 0 | 1 | 1 | 1 | 1 | 1 | 0 |
| 0 | 1 | 1 | 1 | 1 | 1 | 0 | | 0 | 1 | 2 | 2 | 2 | 1 | 0 |
| 0 | 1 | 1 | 1 | 1 | 1 | 0 | | 0 | 1 | 2 | **3** | 2 | 1 | 0 |
| 0 | 1 | 1 | 1 | 1 | 1 | 0 | | 0 | 1 | 2 | 2 | 2 | 1 | 0 |
| 0 | 1 | 1 | 1 | 1 | 1 | 0 | | 0 | 1 | 1 | 1 | 1 | 1 | 0 |
| 0 | 0 | 0 | 0 | 0 | 0 | 0 | | 0 | 0 | 0 | 0 | 0 | 0 | 0 |

El centro (3) es el pixel más alejado del fondo. **El mapa de distancias es un paso intermedio: todavía no es el esqueleto.**

### Del mapa de distancias al esqueleto

Se evalúan solo los pixeles del objeto ($D > 0$). Para cada uno se leen sus **cuatro vecinos inmediatos** del mapa de distancias (las diagonales no participan):

$$
\text{esqueleto}(p) =
\begin{cases}
1 & \text{si } D(p) \geq \max\big(D_\text{arriba}, D_\text{abajo}, D_\text{izq}, D_\text{der}\big) \\
0 & \text{en otro caso}
\end{cases}
$$

- **Se conserva**: $2 \geq \max(1, 2, 1, 2) = 2$. Empatar también cumple la condición.
- **Se elimina**: $2 < \max(2, 2, 2, 3) = 3$. Un vecino está más lejos del fondo.

Aplicado al mapa anterior, quedan las dos diagonales del cuadrado (una "X"), que es la estructura central del bloque:

|   |   |   |   |   |   |   |
|:-:|:-:|:-:|:-:|:-:|:-:|:-:|
| 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| 0 | 1 | 0 | 0 | 0 | 1 | 0 |
| 0 | 0 | 1 | 0 | 1 | 0 | 0 |
| 0 | 0 | 0 | 1 | 0 | 0 | 0 |
| 0 | 0 | 1 | 0 | 1 | 0 | 0 |
| 0 | 1 | 0 | 0 | 0 | 1 | 0 |
| 0 | 0 | 0 | 0 | 0 | 0 | 0 |


### Flujo

```
images.png ──► imagen binaria (objeto ≠ 0)
                    │
                    ▼
     4 recorridos (izq→der, der→izq, arr→abj, abj→arr)
                    │
                    ▼
     mapa de distancias D (mínimo de los 4 recorridos)
                    │
                    ▼  (por cada pixel del objeto)
     D(p) ≥ max(arriba, abajo, izquierda, derecha) ? 255 : 0
                    │
                    ▼
               imshow("Final")
```

## Interpretación del resultado

- Los **pixeles blancos** son los que están tan lejos del fondo como sus vecinos o más: forman el eje central del objeto.
- En partes **alargadas** (trazos, brazos de una figura) el esqueleto aparece como una línea a lo largo del centro.
- En partes **anchas o con esquinas** aparecen ramas que van hacia las esquinas, como la "X" del cuadrado del ejemplo.
- Pueden verse **huecos o tramos sueltos** y zonas de dos pixeles de grosor: con distancias enteras, dos pixeles vecinos pueden empatar o la cresta puede caer "entre" dos pixeles.