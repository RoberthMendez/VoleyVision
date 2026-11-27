// ============================================================
// segmentacion.cpp
// MODULO 6: SEGMENTACION
//
// Segmentar es dividir la imagen en regiones asignando una
// etiqueta a cada pixel. Se muestran los tres tipos vistos:
//   - Semantica: cada pixel recibe una clase ("balon" o "fondo"),
//     sin distinguir un balon de otro.
//   - Por instancias: cada balon recibe su propia etiqueta
//     (balon 1, balon 2, ...).
//   - Panoptica: las dos a la vez. El fondo ("stuff") lleva su
//     clase y cada balon ("thing") su identificador.
//
// Como se obtienen las etiquetas, sin redes neuronales:
//   1. Umbralizacion para separar los balones del fondo.
//   2. Apertura y cierre para limpiar la mascara.
//   3. Erosion para separar los balones que se tocan; cada
//      pedazo que queda es un balon. Luego se dilata cada pedazo
//      para devolverle su tamano.
// ============================================================

#include "modulos.h"
#include "utilidades.h"

#include <algorithm>
#include <iostream>

using namespace cv;
using namespace std;

namespace
{
    // Colores para las instancias (BGR)
    const Scalar COLORES[] = {
        Scalar(0, 140, 255), Scalar(255, 120, 0), Scalar(200, 0, 200),
        Scalar(0, 220, 220), Scalar(80, 200, 80), Scalar(60, 60, 230)
    };

    Mat elipse(int k)
    {
        return getStructuringElement(MORPH_ELLIPSE, Size(k, k));
    }

    // Pinta los pixeles de la mascara con un color, mezclado con la imagen
    void pintar(Mat& lienzo, const Mat& mascara, Scalar color)
    {
        Mat capa(lienzo.size(), lienzo.type(), color);
        Mat mezcla;
        addWeighted(lienzo, 0.4, capa, 0.6, 0, mezcla);
        mezcla.copyTo(lienzo, mascara);
    }

    Point2f centroDe(const vector<Point>& contorno)
    {
        Moments m = moments(contorno);
        return Point2f((float)(m.m10 / m.m00), (float)(m.m01 / m.m00));
    }
}

// ============================================================
// PROCESAMIENTO
// ============================================================

int detectarFondo(const Mat& imagen)
{
    // Pixeles donde el verde le gana por mas de 10 al rojo y al azul
    vector<Mat> bgr;
    split(imagen, bgr);
    Mat dominio, verde;
    subtract(bgr[1], max(bgr[0], bgr[2]), dominio);
    threshold(dominio, verde, 10, 255, THRESH_BINARY);

    double fraccionVerde = (double)countNonZero(verde) / verde.total();
    return (fraccionVerde > 0.2) ? 0 : 1;
}

Segmentacion segmentarBalones(const Mat& imagen, int fondo, int umbral, int separacion)
{
    Segmentacion seg;
    Mat mascara;

    // 1. Umbralizacion
    vector<Mat> bgr;
    split(imagen, bgr);

    if (fondo == 0)
    {
        // Pasto: es el unico lugar donde el canal verde le gana al rojo
        // y al azul. "dominio" = verde - max(azul, rojo).
        // Donde el dominio es bajo (<= umbral) hay balon.
        Mat dominio;
        subtract(bgr[1], max(bgr[0], bgr[2]), dominio);
        threshold(dominio, mascara, umbral, 255, THRESH_BINARY_INV);
    }
    else
    {
        // Fondo claro y gris: el balon es lo que tiene color (canal
        // mayor - canal menor alto) o lo que es oscuro. Otsu en ambos.
        Mat color, gris, conColor, oscuro;
        subtract(max(max(bgr[0], bgr[1]), bgr[2]), min(min(bgr[0], bgr[1]), bgr[2]), color);
        cvtColor(imagen, gris, COLOR_BGR2GRAY);
        threshold(color, conColor, 0, 255, THRESH_BINARY | THRESH_OTSU);
        threshold(gris, oscuro, 0, 255, THRESH_BINARY_INV | THRESH_OTSU);
        mascara = conColor | oscuro;
    }

    // 2. Limpieza: apertura (quita puntos del fondo) y cierre (tapa grietas)
    morphologyEx(mascara, mascara, MORPH_OPEN, elipse(15));
    morphologyEx(mascara, mascara, MORPH_CLOSE, elipse(7));

    // Rellenar los huecos (letras del balon) dibujando rellenos los
    // contornos externos. Se ignoran las manchas de menos del 1 %.
    vector<vector<Point>> contornos;
    findContours(mascara, contornos, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);

    seg.mascara = Mat::zeros(mascara.size(), CV_8U);
    for (size_t i = 0; i < contornos.size(); i++)
    {
        if (contourArea(contornos[i]) > 0.01 * mascara.total())
        {
            drawContours(seg.mascara, contornos, (int)i, Scalar(255), FILLED);
        }
    }

    // 3. Erosion para separar balones pegados. Erosionar "separacion"
    //    veces con una elipse pequena de 7 x 7 equivale a usar una
    //    elipse grande, y es mucho mas rapido.
    Mat kernel = elipse(7);
    Mat erosionada;
    erode(seg.mascara, erosionada, kernel, Point(-1, -1), separacion);

    vector<vector<Point>> pedazos;
    findContours(erosionada, pedazos, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);

    for (const auto& pedazo : pedazos)
    {
        // Dilatar el pedazo para recuperar el tamano del balon,
        // sin salirse de la mascara original
        Mat unBalon = Mat::zeros(seg.mascara.size(), CV_8U);
        drawContours(unBalon, vector<vector<Point>>{ pedazo }, 0, Scalar(255), FILLED);
        dilate(unBalon, unBalon, kernel, Point(-1, -1), separacion);
        unBalon = unBalon & seg.mascara;

        vector<vector<Point>> c;
        findContours(unBalon, c, RETR_EXTERNAL, CHAIN_APPROX_NONE);
        if (c.empty())
        {
            continue;
        }

        auto mayor = max_element(c.begin(), c.end(), [](const vector<Point>& a, const vector<Point>& b) {
            return contourArea(a) < contourArea(b);
        });

        if (contourArea(*mayor) > 0.01 * seg.mascara.total())
        {
            seg.balones.push_back(*mayor);
        }
    }

    // Numerar de arriba hacia abajo y de izquierda a derecha
    sort(seg.balones.begin(), seg.balones.end(), [](const vector<Point>& a, const vector<Point>& b) {
        Point2f ca = centroDe(a), cb = centroDe(b);
        if (abs(ca.y - cb.y) > 40)
        {
            return ca.y < cb.y;
        }
        return ca.x < cb.x;
    });

    return seg;
}

Mat mapaSemantico(const Mat& imagen, const Segmentacion& seg)
{
    // Dos clases: "balon" (naranja) y "fondo" (gris)
    Mat mapa = imagen.clone();
    pintar(mapa, seg.mascara == 0, Scalar(120, 120, 120));
    pintar(mapa, seg.mascara, Scalar(0, 140, 255));

    escribirTexto(mapa, "balon", Point(10, 25), 0.6, Scalar(0, 140, 255));
    escribirTexto(mapa, "fondo", Point(10, 50), 0.6, Scalar(200, 200, 200));
    return mapa;
}

Mat mapaInstancias(const Mat& imagen, const Segmentacion& seg)
{
    // Cada balon con su propio color; el fondo no se etiqueta
    Mat mapa = imagen.clone();

    for (size_t i = 0; i < seg.balones.size(); i++)
    {
        Mat m = Mat::zeros(imagen.size(), CV_8U);
        drawContours(m, seg.balones, (int)i, Scalar(255), FILLED);
        pintar(mapa, m, COLORES[i % 6]);

        Point2f c = centroDe(seg.balones[i]);
        escribirTexto(mapa, "Balon " + to_string(i + 1), Point((int)c.x - 30, (int)c.y), 0.5);
    }

    return mapa;
}

Mat mapaPanoptico(const Mat& imagen, const Segmentacion& seg)
{
    // Fondo con su clase ("stuff") + cada balon con su identificador ("thing")
    Mat mapa = imagen.clone();
    pintar(mapa, seg.mascara == 0, Scalar(120, 120, 120));
    escribirTexto(mapa, "fondo (stuff)", Point(10, 25), 0.5);

    for (size_t i = 0; i < seg.balones.size(); i++)
    {
        Mat m = Mat::zeros(imagen.size(), CV_8U);
        drawContours(m, seg.balones, (int)i, Scalar(255), FILLED);
        pintar(mapa, m, COLORES[i % 6]);

        Point2f c = centroDe(seg.balones[i]);
        escribirTexto(mapa, "balon #" + to_string(i + 1), Point((int)c.x - 30, (int)c.y), 0.5);
    }

    return mapa;
}

// ============================================================
// INTERFAZ
// ============================================================

void moduloSegmentacion()
{
    cout << endl << "------ SEGMENTACIÓN ------" << endl;
    string nombre = elegirImagen("balones.jpg");
    Mat original = cargarImagen(nombre);
    if (original.empty())
    {
        return;
    }

    Mat imagen = ajustarTamano(original, 640, 480);

    const vector<string> VISTAS = { "Mascara", "Semantica", "Por instancias", "Panoptica" };
    const vector<string> FONDOS = { "pasto verde", "fondo claro" };

    int fondo = detectarFondo(imagen);   // se escoge solo
    int separacion = 10;                 // veces que se repite la erosion
    int vista = 1;
    bool cambiar = true;      // hay que redibujar la ventana
    bool recalcular = true;   // hay que volver a segmentar (cambio fondo o erosion)
    Mat panel;

    // Resultados guardados: al cambiar de vista no se vuelve a segmentar
    Segmentacion seg;
    vector<Mat> mapas(4);

    cout << endl << "Fondo detectado: " << FONDOS[fondo] << endl;
    cout << "Controles (con la ventana de imágenes seleccionada):" << endl;
    cout << "  Flecha izquierda / derecha: ver la máscara, la semántica, por instancias o la panóptica." << endl;
    cout << "  Flecha arriba / abajo: más o menos erosión (súbela si dos balones salen como uno solo)." << endl;
    cout << "  [f] cambiar el tipo de fondo, [g] guardar, [ESC] volver" << endl;

    const string ventana = "Segmentacion";
    namedWindow(ventana, WINDOW_AUTOSIZE);

    while (true)
    {
        if (recalcular)
        {
            recalcular = false;
            seg = segmentarBalones(imagen, fondo, 2, separacion);
            mapas[0] = seg.mascara;
            mapas[1] = mapaSemantico(imagen, seg);
            mapas[2] = mapaInstancias(imagen, seg);
            mapas[3] = mapaPanoptico(imagen, seg);
        }

        if (cambiar)
        {
            cambiar = false;

            string titulo = VISTAS[vista] + "  (" + to_string(seg.balones.size()) + " balones)";
            Mat imagenes = unirConTitulos({ imagen, mapas[vista] }, { "Original", titulo }, max(imagen.rows, 460));

            Mat menu = menuLateral("SEGMENTACION", VISTAS, vista,
                                   { "Fondo: " + FONDOS[fondo],
                                     "Erosion: elipse 7x7, " + to_string(separacion) + " veces",
                                     "Balones encontrados: " + to_string(seg.balones.size()),
                                     "",
                                     "Izq / Der: cambiar vista",
                                     "Arriba / Abajo: erosion",
                                     "f: cambiar fondo",
                                     "g: guardar   ESC: volver" },
                                   imagenes.rows);
            panel = conMenu(menu, imagenes);
            mostrar(ventana, panel);
        }

        int tecla = leerTecla(30);

        if (tecla == 27 || ventanaCerrada(ventana))
        {
            break;
        }
        else if (tecla == FLECHA_DERECHA)
        {
            vista = (vista + 1) % (int)VISTAS.size();
            cambiar = true;
        }
        else if (tecla == FLECHA_IZQUIERDA)
        {
            vista = (vista + (int)VISTAS.size() - 1) % (int)VISTAS.size();
            cambiar = true;
        }
        else if (tecla == FLECHA_ARRIBA && separacion < 20)
        {
            separacion += 1;
            cambiar = recalcular = true;
        }
        else if (tecla == FLECHA_ABAJO && separacion > 0)
        {
            separacion -= 1;
            cambiar = recalcular = true;
        }
        else if (tecla == 'f' || tecla == 'F')
        {
            fondo = 1 - fondo;
            cambiar = recalcular = true;
        }
        else if (tecla == 'g' || tecla == 'G')
        {
            guardarResultado(panel, "segmentacion_" + to_string(vista) + ".jpg");
        }
    }

    destroyAllWindows();
}
