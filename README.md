# VoleyVision

Procesamiento de imágenes de voleibol con C++ y OpenCV.

**Integrante:** Roberth Santiago Méndez Rivera

**Curso:** Visión artificial

## Descripción

VoleyVision es una aplicación de consola que aplica los temas del curso a imágenes de voleibol: un partido, un balón, y un grupo de balones. Desde un menú se escoge el tema y el programa abre ventanas de OpenCV con los resultados. Los parámetros se cambian con las flechas del teclado y el efecto se ve en vivo.

| # | Tema | Imagen por defecto | Qué hace |
|---|------|--------------------|----------|
| 1 | Modelos de cámara y calibración | `calibracion/left*.jpg` | Calibra la cámara con un tablero de ajedrez de 9 x 6 esquinas (matriz K, coeficientes D, error de reproyección) y guarda los parámetros en YAML. Muestra la corrección de la distorsión (las filas del tablero vuelven a ser rectas) y usa la posición de la cámara para dibujar una cancha de vóley en 3D, con red y balón, sobre el tablero (realidad aumentada). |
| 2 | Filtros | `partido.jpg` | Caja, gaussiano, mediana, máximo, mínimo, Sobel, Laplaciano, máscara de desenfoque y Canny. Transformaciones afines (reflexión, escala, rotación y cizallamiento) y espectro de Fourier. |
| 3 | Histogramas | `partido.jpg` | Histograma en gris y por canal (B, G, R), ecualización, brillo medio y contraste. |
| 4 | Umbralización y binarización | `balon.jpg` | Binaria, binaria inversa, truncamiento, a cero, Otsu, adaptativa media y adaptativa gaussiana. |
| 5 | Morfología matemática | `balon.jpg` | Erosión, dilatación, apertura, cierre y gradiente, con elemento estructurante cuadrado, elíptico o en cruz, sobre la imagen binaria o en escala de grises. |
| 6 | Segmentación | `balones.jpg` | Separa los balones del fondo y muestra la segmentación semántica, por instancias y panóptica. |
| 7 | Caracterización | `balones.jpg` | Caracterización cuantitativa (área, perímetro, circularidad, relación de aspecto, brillo, contraste), cualitativa (forma, brillo, posición y relaciones entre balones) y puntos clave ORB. |

## Requisitos

- Windows con Visual Studio (herramientas de C++, conjunto v145).
- OpenCV 4.14 instalado en `C:\opencv` y la carpeta `C:\opencv\build\x64\vc16\bin` en el PATH.

Si OpenCV está en otra ruta, se cambia en *Propiedades del proyecto → C/C++ → Directorios de inclusión adicionales* y en *Vinculador → Directorios de bibliotecas adicionales*.

## Cómo ejecutarlo

1. Abrir `VoleyVision.slnx` en Visual Studio.
2. Escoger la configuración **Debug | x64**.
3. Presionar **F5**.
4. En la consola, escribir el número del tema. Para escoger la imagen se escribe su número o se presiona Enter para usar la de por defecto.

Controles en las ventanas (con la ventana de imágenes seleccionada). Cada ventana tiene a la izquierda un menú con las opciones y la opción actual resaltada:

| Módulo | Flechas izquierda / derecha | Flechas arriba / abajo | Otras teclas |
|--------|------------------------------|------------------------|--------------|
| Calibración | | | `n` siguiente foto |
| Filtros | cambiar filtro | tamaño del kernel | |
| Umbralización | cambiar método | umbral T de 5 en 5 | `m` mejor combinación |
| Morfología | cambiar operación | tamaño del elemento | `f` forma, `t` binaria o gris |
| Segmentación | máscara, semántica, instancias o panóptica | tamaño de la erosión | `f` tipo de fondo |

En todas: `g` guarda el resultado en la carpeta `resultados` y `ESC` vuelve al menú.

Mejores combinaciones de umbralización (tecla `m`):

- `balon.jpg`: binaria inversa con T = 140. El balón es más oscuro que la pared y se ve casi toda su silueta.
- `balones.jpg`: binaria con T = 130. Los balones son más claros que el pasto y casi no queda ruido.

## Estructura de carpetas

```
VoleyVision/
├── VoleyVision.slnx            Solución de Visual Studio
├── README.md
├── imagenes/
│   ├── partido.jpg             Partido visto desde la tribuna
│   ├── cancha.jpg              Cancha en perspectiva
│   ├── balon.jpg               Un balón sobre fondo claro
│   ├── balones.jpg             Tres balones sobre pasto
│   └── calibracion/            Fotos del tablero de ajedrez (9 x 6 esquinas)
├── resultados/                 Se crea al guardar (no se sube al repositorio)
└── VoleyVision/
    ├── VoleyVision.vcxproj
    ├── main.cpp                Menú principal
    ├── modulos.h               Declaración de los 7 módulos
    ├── utilidades.h / .cpp     Funciones compartidas
    ├── calibracion.cpp         Módulo 1
    ├── filtros.cpp             Módulo 2
    ├── histogramas.cpp         Módulo 3
    ├── umbralizacion.cpp       Módulo 4
    ├── morfologia.cpp          Módulo 5
    ├── segmentacion.cpp        Módulo 6
    └── caracterizacion.cpp     Módulo 7
```

## Arquitectura

El programa está organizado en tres capas:

```mermaid
flowchart TD
    A[main.cpp<br/>Menú principal] --> B1[calibracion.cpp]
    A --> B2[filtros.cpp]
    A --> B3[histogramas.cpp]
    A --> B4[umbralizacion.cpp]
    A --> B5[morfologia.cpp]
    A --> B6[segmentacion.cpp]
    A --> B7[caracterizacion.cpp]
    B7 -->|usa los balones segmentados| B6
    B1 & B2 & B3 & B4 & B5 & B6 & B7 --> C[utilidades.cpp<br/>carga de imágenes, paneles, consola]
    B1 & B2 & B3 & B4 & B5 & B6 & B7 --> D[(OpenCV)]
```

1. **Menú (`main.cpp`)**: muestra las opciones y llama al módulo escogido. No procesa imágenes.
2. **Módulos (un archivo por tema)**: cada uno tiene dos partes.
   - *Procesamiento*: funciones que reciben una imagen y devuelven el resultado, por ejemplo `aplicarFiltro`, `umbralizar`, `aplicarMorfologia`, `segmentarBalones` o `caracterizar`. No abren ventanas.
   - *Interfaz*: la función `moduloXxx()` que abre las ventanas, dibuja el menú lateral, lee el teclado y llama al procesamiento cada vez que cambia un parámetro.
3. **Utilidades (`utilidades.cpp`)**: lo que comparten todos los módulos. Busca la carpeta `imagenes`, deja escoger la imagen, guarda resultados, lee las flechas del teclado y arma paneles con varias imágenes que se ajustan al tamaño de la pantalla.

`modulos.h` conecta el menú con los módulos. El módulo de caracterización reutiliza la segmentación: primero se encuentran los balones y luego se mide cada uno.

### Cómo se segmentan los balones

1. **Umbralización**: el programa detecta solo si el fondo es pasto o claro. Sobre pasto, un píxel es pasto si su canal verde es mayor que el rojo y el azul; lo demás es balón. Sobre fondo claro se usa Otsu.
2. **Apertura y cierre** para limpiar la máscara, y relleno de los huecos (las letras del balón).
3. **Erosión** para separar los balones que se tocan. Cada pedazo que queda es una instancia; después se dilata para recuperar su tamaño.
4. Con eso se pintan los tres mapas: semántico (balón o fondo), por instancias (balón 1, 2, 3) y panóptico (las dos cosas).

## Ramificación

El repositorio usa dos ramas:

- **`main`**: versión estable, la que se entrega. Solo recibe cambios ya probados.
- **`desarrollo`**: donde se hacen los cambios. Cuando una mejora funciona, se fusiona (merge) a `main`.

## Referencias

- Zhang, Z. (2000). A flexible new technique for camera calibration. *IEEE Transactions on Pattern Analysis and Machine Intelligence, 22*(11), 1330–1334.
- Otsu, N. (1979). A threshold selection method from gray-level histograms. *IEEE Transactions on Systems, Man, and Cybernetics, 9*(1), 62–66.
- Canny, J. (1986). A computational approach to edge detection. *IEEE Transactions on Pattern Analysis and Machine Intelligence, 8*(6), 679–698.
- Suzuki, S. y Abe, K. (1985). Topological structural analysis of digitized binary images by border following. *Computer Vision, Graphics, and Image Processing, 30*(1), 32–46.
- Rublee, E., Rabaud, V., Konolige, K. y Bradski, G. (2011). ORB: An efficient alternative to SIFT or SURF. *IEEE International Conference on Computer Vision (ICCV)*, 2564–2571.
- Las fotos del tablero de ajedrez (`left01.jpg` a `left14.jpg`) son las imágenes de ejemplo de OpenCV.
