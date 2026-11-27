// ============================================================
// histogramas.cpp
// MODULO 3: HISTOGRAMAS
//
// El histograma muestra cuantos pixeles hay de cada intensidad:
// en el eje X la intensidad (0 = negro, 255 = blanco) y en el eje Y
// el numero de pixeles.
//   - Imagen oscura: el pico queda a la izquierda.
//   - Imagen clara: el pico queda a la derecha.
//   - Buen contraste: los valores se reparten en todo el rango.
// En color se calcula un histograma por canal (azul, verde, rojo).
// La ecualizacion redistribuye las intensidades para mejorar el
// contraste.
// ============================================================

#include "modulos.h"
#include "utilidades.h"

#include <iomanip>
#include <iostream>

using namespace cv;
using namespace std;

namespace
{
    const int HIST_W = 512;   // ancho del dibujo
    const int HIST_H = 400;   // alto del dibujo

    // Calcula el histograma de un canal: 256 bins en el rango [0, 256)
    Mat calcularHistograma(const Mat& canal)
    {
        int histSize = 256;
        float range[] = { 0, 256 };
        const float* histRange = { range };
        Mat hist;
        calcHist(&canal, 1, 0, Mat(), hist, 1, &histSize, &histRange);
        return hist;
    }

    // Dibuja un histograma como una linea sobre "histImage"
    void dibujarLinea(Mat& histImage, const Mat& hist, Scalar color)
    {
        int histSize = hist.rows;
        int bin_w = cvRound((double)HIST_W / histSize);

        for (int i = 1; i < histSize; i++)
        {
            line(histImage,
                 Point(bin_w * (i - 1), HIST_H - cvRound(hist.at<float>(i - 1))),
                 Point(bin_w * i, HIST_H - cvRound(hist.at<float>(i))),
                 color, 2, 8, 0);
        }
    }
}

// ============================================================
// PROCESAMIENTO
// ============================================================

Mat dibujarHistogramaGris(const Mat& gris)
{
    Mat hist = calcularHistograma(gris);

    // Normalizar para que el pico mas alto ocupe todo el alto del dibujo
    normalize(hist, hist, 0, HIST_H, NORM_MINMAX);

    Mat histImage(HIST_H, HIST_W, CV_8UC3, Scalar(255, 255, 255));
    dibujarLinea(histImage, hist, Scalar(0, 0, 0));
    return histImage;
}

Mat dibujarHistogramaColor(const Mat& imagenBGR)
{
    // Separar los tres canales: azul, verde y rojo
    vector<Mat> canales;
    split(imagenBGR, canales);

    Mat histB = calcularHistograma(canales[0]);
    Mat histG = calcularHistograma(canales[1]);
    Mat histR = calcularHistograma(canales[2]);

    // Los tres se normalizan con el mismo maximo para poder compararlos
    double maxB, maxG, maxR;
    minMaxLoc(histB, nullptr, &maxB);
    minMaxLoc(histG, nullptr, &maxG);
    minMaxLoc(histR, nullptr, &maxR);
    double maximo = max(maxB, max(maxG, maxR));

    histB = histB * (HIST_H / maximo);
    histG = histG * (HIST_H / maximo);
    histR = histR * (HIST_H / maximo);

    Mat histImage(HIST_H, HIST_W, CV_8UC3, Scalar(255, 255, 255));
    dibujarLinea(histImage, histB, Scalar(255, 0, 0));
    dibujarLinea(histImage, histG, Scalar(0, 170, 0));
    dibujarLinea(histImage, histR, Scalar(0, 0, 255));
    return histImage;
}

// ============================================================
// INTERFAZ
// ============================================================

void moduloHistogramas()
{
    cout << endl << "------ HISTOGRAMAS ------" << endl;
    string nombre = elegirImagen("partido.jpg");
    Mat original = cargarImagen(nombre);
    if (original.empty())
    {
        return;
    }

    Mat imagen = ajustarTamano(original, 640, 480);

    Mat gris, ecualizada;
    cvtColor(imagen, gris, COLOR_BGR2GRAY);
    equalizeHist(gris, ecualizada);

    // Fila de arriba: las imagenes. Fila de abajo: sus histogramas.
    const int alto = 260;
    Mat filaImagenes = unirConTitulos({ imagen, gris, ecualizada },
                                      { "Original", "Escala de grises", "Ecualizada" }, alto);
    Mat filaHistogramas = unirConTitulos({ dibujarHistogramaColor(imagen), dibujarHistogramaGris(gris),
                                           dibujarHistogramaGris(ecualizada) },
                                         { "Histograma B, G, R", "Histograma gris", "Histograma ecualizado" },
                                         alto);

    // Igualar el ancho de las dos filas para poder unirlas
    int ancho = max(filaImagenes.cols, filaHistogramas.cols);
    copyMakeBorder(filaImagenes, filaImagenes, 0, 4, 0, ancho - filaImagenes.cols,
                   BORDER_CONSTANT, Scalar(255, 255, 255));
    copyMakeBorder(filaHistogramas, filaHistogramas, 0, 0, 0, ancho - filaHistogramas.cols,
                   BORDER_CONSTANT, Scalar(255, 255, 255));

    Mat panel;
    vconcat(filaImagenes, filaHistogramas, panel);

    // Brillo (media) y contraste (desviacion estandar)
    Scalar media, desviacion, mediaEc, desviacionEc;
    meanStdDev(gris, media, desviacion);
    meanStdDev(ecualizada, mediaEc, desviacionEc);

    cout << fixed << setprecision(1);
    cout << endl << "Brillo promedio (0 = negro, 255 = blanco): " << media[0]
         << "  -> ecualizada: " << mediaEc[0] << endl;
    cout << "Contraste (desviación estándar): " << desviacion[0]
         << "  -> ecualizada: " << desviacionEc[0] << endl;
    cout << "Al ecualizar, el histograma se reparte en todo el rango y el contraste sube." << endl;
    cout << defaultfloat << setprecision(6);
    cout << "[g] guardar, [ESC] volver" << endl;

    const string ventana = "Histogramas";
    mostrar(ventana, panel);

    while (true)
    {
        int tecla = waitKey(30);
        if (tecla == 27 || ventanaCerrada(ventana))
        {
            break;
        }
        if (tecla == 'g' || tecla == 'G')
        {
            guardarResultado(panel, "histogramas.jpg");
        }
    }

    destroyAllWindows();
}
