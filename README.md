# Agentes inteligentes

Implementación en c++ con OpenCV para visión computacional, mediante preprocesamiento de imágenes, extracción de características para formar un vector descriptor y su posterior comparación o clasificación

Para ejecutar cada proyecto ejecutar cada una de las siguientes lineas por separado

```
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
.\build\Release\nombreCarpetaPractica.exe
```

Solo es necesario ejecutar el primer comando una vez, y cada vez que se haga un cambio al código para correr la práctica actualizada se debe ejecutar:

```
cmake --build build --config Release
.\build\Release\nombreCarpetaPractica.exe
```
