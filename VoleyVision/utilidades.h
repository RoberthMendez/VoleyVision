// ============================================================
// utilidades.h
// Funciones de apoyo que usan todos los modulos: buscar la
// carpeta de imagenes, cargar y guardar imagenes, armar paneles
// para mostrar varias imagenes en una sola ventana y leer
// opciones del menu.
// ============================================================

#pragma once

#include <opencv2/opencv.hpp>
#include <string>
#include <vector>

// Devuelve la ruta de la carpeta "imagenes" (con "/" al final).
// La busca en la carpeta actual y en las carpetas superiores,
// porque Visual Studio ejecuta el programa desde la carpeta del proyecto.
std::string carpetaImagenes();

// Devuelve la ruta de la carpeta "resultados" (la crea si no existe).
std::string carpetaResultados();

// Carga una imagen de la carpeta "imagenes". Si falla, muestra un error.
cv::Mat cargarImagen(const std::string& nombre);

// Muestra en consola las imagenes disponibles y deja escoger una.
// Si el usuario presiona Enter sin escribir nada, usa "porDefecto".
std::string elegirImagen(const std::string& porDefecto);

// Guarda una imagen en la carpeta "resultados".
void guardarResultado(const cv::Mat& imagen, const std::string& nombre);

// Reduce una imagen para que quepa en pantalla (no la agranda).
cv::Mat ajustarTamano(const cv::Mat& imagen, int anchoMax, int altoMax);

// Convierte a 3 canales (BGR) si la imagen esta en escala de grises.
cv::Mat aColor(const cv::Mat& imagen);

// Escribe texto con un fondo oscuro para que se lea sobre cualquier imagen.
void escribirTexto(cv::Mat& imagen, const std::string& texto, cv::Point posicion,
                   double escala = 0.6, cv::Scalar color = cv::Scalar(255, 255, 255));

// Une varias imagenes una al lado de la otra, todas con el mismo alto,
// y le pone un titulo a cada una.
cv::Mat unirConTitulos(const std::vector<cv::Mat>& imagenes,
                       const std::vector<std::string>& titulos, int alto);

// Une varias imagenes una debajo de la otra (rellena con blanco
// las que sean mas angostas).
cv::Mat apilarVertical(const std::vector<cv::Mat>& imagenes);

// Tamano maximo de las ventanas, para que quepan en una pantalla de portatil
const int ANCHO_PANTALLA = 1250;
const int ALTO_PANTALLA = 680;

// Muestra una imagen en una ventana, reduciendola si no cabe en la pantalla.
void mostrar(const std::string& ventana, const cv::Mat& imagen);

// Panel lateral oscuro con una lista de opciones numeradas (la actual
// resaltada en naranja) y, debajo, lineas de ayuda.
cv::Mat menuLateral(const std::string& titulo, const std::vector<std::string>& opciones, int actual,
                    const std::vector<std::string>& ayuda, int alto);

// Pone el menu lateral a la izquierda de las imagenes (iguala las alturas).
cv::Mat conMenu(const cv::Mat& menu, const cv::Mat& imagenes);

// Codigos de las flechas del teclado (los devuelve leerTecla)
const int FLECHA_IZQUIERDA = 1001;
const int FLECHA_DERECHA = 1002;
const int FLECHA_ARRIBA = 1003;
const int FLECHA_ABAJO = 1004;

// Espera una tecla durante "espera" milisegundos. Devuelve -1 si no se
// presiono nada, una de las FLECHA_... o el caracter de la tecla.
int leerTecla(int espera);

// Lee un numero entero desde la consola (repite si se escribe algo invalido).
int leerOpcion();

// Devuelve true si el usuario cerro la ventana con la X.
bool ventanaCerrada(const std::string& nombreVentana);
