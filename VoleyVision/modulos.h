// ============================================================
// modulos.h
// Declaracion de los siete modulos del programa.
//
// Cada modulo tiene dos partes:
//   1. Funciones de PROCESAMIENTO: reciben una imagen y devuelven
//      el resultado. No abren ventanas ni leen el teclado.
//   2. Una funcion de INTERFAZ (moduloXxx): abre las ventanas,
//      crea las barras deslizantes y llama al procesamiento.
// ============================================================

#pragma once

#include <opencv2/opencv.hpp>
#include <string>
#include <vector>

// ------------------------------------------------------------
// 1. MODELOS DE CAMARA Y CALIBRACION  (calibracion.cpp)
// ------------------------------------------------------------

struct ResultadoCalibracion
{
    cv::Mat matrizCamara;          // Matriz K: fx, fy, cx, cy
    cv::Mat coefDistorsion;        // D: k1, k2, p1, p2, k3
    double errorRMS = 0.0;         // Error de reproyeccion en pixeles
    int imagenesUsadas = 0;        // Fotos donde se encontro el tablero
    cv::Size tamanoImagen;

    // Datos de cada foto donde se encontro el tablero
    std::vector<int> foto;                            // indice de la foto en la lista de rutas
    std::vector<std::vector<cv::Point2f>> esquinas;   // esquinas detectadas (pixeles)
    std::vector<cv::Mat> rvecs, tvecs;                // posicion de la camara (extrinsecos)
};

// Calibra la camara con fotos de un tablero de ajedrez.
// "tamanoPatron": esquinas interiores (ej. 9 x 6).
// "tamanoCuadroMM": lado de cada casilla en milimetros.
ResultadoCalibracion calibrarCamara(const std::vector<std::string>& rutas, cv::Size tamanoPatron,
                                    float tamanoCuadroMM, std::vector<cv::Mat>& imagenesConEsquinas);

// Dibuja las esquinas de cada fila del tablero (rojo) y la recta que
// une la primera con la ultima (verde). Con distorsion, los puntos se
// curvan y se salen de la recta.
cv::Mat dibujarFilasTablero(const cv::Mat& imagen, const std::vector<cv::Point2f>& esquinas,
                            cv::Size tamanoPatron);

// Quita la distorsion de la foto (y de sus esquinas) con K y D.
cv::Mat quitarDistorsion(const cv::Mat& imagen, const std::vector<cv::Point2f>& esquinas,
                         cv::Size tamanoPatron, const ResultadoCalibracion& r);

// Realidad aumentada: dibuja una cancha de voleibol en 3D (con red y
// balon) encima del tablero, usando K, D y la posicion de la camara.
cv::Mat dibujarCanchaVoley(const cv::Mat& imagen, const cv::Mat& rvec, const cv::Mat& tvec,
                           const ResultadoCalibracion& r);

void moduloModelosCamara();

// ------------------------------------------------------------
// 2. FILTROS  (filtros.cpp)
// ------------------------------------------------------------

extern const std::vector<std::string> NOMBRES_FILTROS;

// Aplica el filtro "tipo". "k" es el tamano del kernel (impar).
cv::Mat aplicarFiltro(const cv::Mat& imagen, int tipo, int k);

// Espectro de magnitud de la transformada de Fourier (escala logaritmica).
cv::Mat espectroFourier(const cv::Mat& gris);

void moduloFiltros();

// ------------------------------------------------------------
// 3. HISTOGRAMAS  (histogramas.cpp)
// ------------------------------------------------------------

// Histograma de una imagen en escala de grises (256 bins).
cv::Mat dibujarHistogramaGris(const cv::Mat& gris);

// Histogramas de los canales azul, verde y rojo en el mismo grafico.
cv::Mat dibujarHistogramaColor(const cv::Mat& imagenBGR);

void moduloHistogramas();

// ------------------------------------------------------------
// 4. UMBRALIZACION Y BINARIZACION  (umbralizacion.cpp)
// ------------------------------------------------------------

extern const std::vector<std::string> NOMBRES_UMBRALES;

// Aplica el metodo de umbralizacion escogido a la imagen en gris.
// En "umbralUsado" devuelve el umbral aplicado (util para Otsu).
cv::Mat umbralizar(const cv::Mat& gris, int metodo, int umbral, double& umbralUsado);

void moduloUmbralizacion();

// ------------------------------------------------------------
// 5. MORFOLOGIA MATEMATICA  (morfologia.cpp)
// ------------------------------------------------------------

extern const std::vector<std::string> NOMBRES_MORFOLOGIA;
extern const std::vector<std::string> NOMBRES_FORMAS;

// Erosion, dilatacion, apertura, cierre o gradiente morfologico.
cv::Mat aplicarMorfologia(const cv::Mat& imagen, int operacion, int tamano, int forma);

void moduloMorfologia();

// ------------------------------------------------------------
// 6. SEGMENTACION  (segmentacion.cpp)
// ------------------------------------------------------------

// Resultado de segmentar los balones de una imagen
struct Segmentacion
{
    cv::Mat mascara;                               // blanco = balon, negro = fondo
    std::vector<std::vector<cv::Point>> balones;   // contorno de cada balon (instancias)
};

// Detecta el tipo de fondo: 0 = pasto verde (si mas del 20 % de la
// imagen es verde), 1 = fondo claro.
int detectarFondo(const cv::Mat& imagen);

// Separa los balones del fondo y separa cada balon de los demas.
// "fondo": 0 = pasto verde, 1 = fondo claro.
// "umbral": umbral para el pasto. "separacion": veces que se repite la erosion.
Segmentacion segmentarBalones(const cv::Mat& imagen, int fondo, int umbral, int separacion);

// Mapas de colores: semantico, por instancias y panoptico.
cv::Mat mapaSemantico(const cv::Mat& imagen, const Segmentacion& seg);
cv::Mat mapaInstancias(const cv::Mat& imagen, const Segmentacion& seg);
cv::Mat mapaPanoptico(const cv::Mat& imagen, const Segmentacion& seg);

void moduloSegmentacion();

// ------------------------------------------------------------
// 7. CARACTERIZACION  (caracterizacion.cpp)
// ------------------------------------------------------------

struct Caracteristicas
{
    // Cuantitativas
    double area = 0;            // pixeles
    double perimetro = 0;       // pixeles
    double circularidad = 0;    // 4*pi*area / perimetro^2 (1 = circulo)
    double relacionAspecto = 1; // eje mayor / eje menor
    double brilloMedio = 0;     // media de intensidad (0 a 255)
    double contraste = 0;       // desviacion estandar de la intensidad
    cv::Point2f centro;         // centroide

    // Cualitativas
    std::string forma;          // circular, alargada o irregular
    std::string brillo;         // claro, medio u oscuro
    std::string posicion;       // zona de la imagen donde esta
};

// Mide un objeto (contorno) sobre la imagen.
Caracteristicas caracterizar(const cv::Mat& imagen, const std::vector<cv::Point>& contorno);

void moduloCaracterizacion();
