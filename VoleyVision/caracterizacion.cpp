// ============================================================
// caracterizacion.cpp
// MODULO 7: CARACTERIZACION
//
// Caracterizar es describir lo que hay en la imagen.
//   - Cuantitativa: con numeros medibles. Area, perimetro,
//     circularidad = 4*pi*area / perimetro^2, relacion de aspecto
//     (eje mayor / eje menor), brillo medio (media) y contraste
//     (desviacion estandar), numero de objetos.
//   - Cualitativa: con palabras. "El balon es circular", "es
//     claro", "esta a la izquierda del balon 2".
//   - Caracteristicas locales sin IA: ORB detecta puntos clave
//     (esquinas) y calcula un descriptor binario para cada uno.
// Los balones se toman de la segmentacion (modulo 6).
// ============================================================

#include "modulos.h"
#include "utilidades.h"

#include <algorithm>
#include <iomanip>
#include <iostream>

using namespace cv;
using namespace std;

// ============================================================
// PROCESAMIENTO
// ============================================================

Caracteristicas caracterizar(const Mat& imagen, const vector<Point>& contorno)
{
    Caracteristicas c;

    // --- Cuantitativas ---
    c.area = contourArea(contorno);
    c.perimetro = arcLength(contorno, true);
    c.circularidad = 4 * CV_PI * c.area / (c.perimetro * c.perimetro);

    // Relacion de aspecto con la elipse que mejor se ajusta al contorno
    if (contorno.size() >= 5)
    {
        RotatedRect elipse = fitEllipse(contorno);
        double mayor = max(elipse.size.width, elipse.size.height);
        double menor = min(elipse.size.width, elipse.size.height);
        c.relacionAspecto = mayor / max(menor, 1.0);
    }

    // Brillo medio y contraste solo dentro del objeto
    Mat gris;
    cvtColor(imagen, gris, COLOR_BGR2GRAY);
    Mat mascara = Mat::zeros(imagen.size(), CV_8U);
    drawContours(mascara, vector<vector<Point>>{ contorno }, 0, Scalar(255), FILLED);

    Scalar media, desviacion;
    meanStdDev(gris, media, desviacion, mascara);
    c.brilloMedio = media[0];
    c.contraste = desviacion[0];

    // Centroide con los momentos del contorno
    Moments m = moments(contorno);
    c.centro = Point2f((float)(m.m10 / m.m00), (float)(m.m01 / m.m00));

    // --- Cualitativas ---
    if (c.circularidad >= 0.8)
    {
        c.forma = "circular";
    }
    else if (c.relacionAspecto >= 1.5)
    {
        c.forma = "alargada";
    }
    else
    {
        c.forma = "irregular";
    }

    if (c.brilloMedio > 170)
    {
        c.brillo = "claro";
    }
    else if (c.brilloMedio < 85)
    {
        c.brillo = "oscuro";
    }
    else
    {
        c.brillo = "de brillo medio";
    }

    // Zona de la imagen (se divide en tercios)
    string vertical = (c.centro.y < imagen.rows / 3.0) ? "arriba"
                    : (c.centro.y < 2 * imagen.rows / 3.0) ? "al centro" : "abajo";
    string horizontal = (c.centro.x < imagen.cols / 3.0) ? "a la izquierda"
                      : (c.centro.x < 2 * imagen.cols / 3.0) ? "en el medio" : "a la derecha";
    c.posicion = vertical + " " + horizontal;

    return c;
}

// ============================================================
// INTERFAZ
// ============================================================

void moduloCaracterizacion()
{
    cout << endl << "------ CARACTERIZACIÓN ------" << endl;
    string nombre = elegirImagen("balones.jpg");
    Mat original = cargarImagen(nombre);
    if (original.empty())
    {
        return;
    }

    Mat imagen = ajustarTamano(original, 640, 480);

    // El tipo de fondo (pasto o claro) se detecta solo
    int fondo = detectarFondo(imagen);
    Mat gris;
    cvtColor(imagen, gris, COLOR_BGR2GRAY);

    // Balones encontrados con la segmentacion del modulo 6
    Segmentacion seg = segmentarBalones(imagen, fondo, 2, 10);

    // ---------- Caracterizacion de toda la imagen ----------
    Scalar media, desviacion;
    meanStdDev(gris, media, desviacion);

    cout << fixed << setprecision(1);
    cout << endl << "=== IMAGEN COMPLETA ===" << endl;
    cout << "Brillo medio: " << media[0] << " (0 = negro, 255 = blanco)" << endl;
    cout << "Contraste (desviación estándar): " << desviacion[0] << endl;
    cout << "Fondo: " << (fondo == 0 ? "pasto verde" : "claro") << endl;
    cout << "Número de objetos: " << seg.balones.size() << endl;

    // ---------- Cuantitativa de cada balon ----------
    vector<Caracteristicas> datos;
    for (const auto& contorno : seg.balones)
    {
        datos.push_back(caracterizar(imagen, contorno));
    }

    cout << endl << "=== CARACTERIZACIÓN CUANTITATIVA ===" << endl;
    cout << left << setw(8) << "Balón" << setw(10) << "Área" << setw(12) << "Perímetro"
         << setw(14) << "Circularidad" << setw(10) << "Aspecto" << setw(8) << "Brillo"
         << "Contraste" << endl;

    for (size_t i = 0; i < datos.size(); i++)
    {
        const Caracteristicas& c = datos[i];
        cout << left << setw(8) << (i + 1)
             << setw(10) << setprecision(0) << c.area
             << setw(12) << setprecision(0) << c.perimetro
             << setw(14) << setprecision(2) << c.circularidad
             << setw(10) << setprecision(2) << c.relacionAspecto
             << setw(8) << setprecision(0) << c.brilloMedio
             << setprecision(0) << c.contraste << endl;
    }
    cout << right;

    cout << endl << "Área y perímetro en píxeles. Circularidad: 1 es un círculo perfecto." << endl;
    cout << "Aspecto: eje mayor / eje menor; cerca de 1 es redondo." << endl;

    // ---------- Cualitativa de cada balon ----------
    cout << endl << "=== CARACTERIZACIÓN CUALITATIVA ===" << endl;
    for (size_t i = 0; i < datos.size(); i++)
    {
        const Caracteristicas& c = datos[i];
        cout << "Balón " << (i + 1) << ": forma " << c.forma << ", " << c.brillo
             << ", está " << c.posicion << " de la imagen." << endl;
    }

    // Relaciones espaciales entre balones
    for (size_t i = 0; i + 1 < datos.size(); i++)
    {
        for (size_t j = i + 1; j < datos.size(); j++)
        {
            float dx = datos[j].centro.x - datos[i].centro.x;
            float dy = datos[j].centro.y - datos[i].centro.y;
            string relacion;
            if (abs(dx) >= abs(dy))
            {
                relacion = (dx > 0) ? "a la izquierda de" : "a la derecha de";
            }
            else
            {
                relacion = (dy > 0) ? "encima de" : "debajo de";
            }
            cout << "Balón " << (i + 1) << " está " << relacion << " balón " << (j + 1) << "." << endl;
        }
    }

    // ---------- ORB: puntos clave y descriptores ----------
    Ptr<ORB> orb = ORB::create(500);
    vector<KeyPoint> keypoints;
    Mat descriptors;
    orb->detectAndCompute(gris, noArray(), keypoints, descriptors);

    cout << endl << "=== CARACTERIZACIÓN ORB ===" << endl;
    cout << "Puntos clave detectados: " << keypoints.size() << endl;
    cout << "Tamaño del descriptor: " << descriptors.rows << " x " << descriptors.cols
         << " (cada punto tiene " << descriptors.cols * 8 << " bits)" << endl;

    if (!keypoints.empty())
    {
        float sumResponse = 0, sumSize = 0;
        float minResponse = keypoints[0].response, maxResponse = keypoints[0].response;
        for (const auto& kp : keypoints)
        {
            sumResponse += kp.response;
            sumSize += kp.size;
            minResponse = min(minResponse, kp.response);
            maxResponse = max(maxResponse, kp.response);
        }
        cout << setprecision(5) << "Respuesta: mínima " << minResponse << ", máxima " << maxResponse
             << ", promedio " << sumResponse / keypoints.size() << endl;
        cout << setprecision(1) << "Tamaño promedio de los puntos: " << sumSize / keypoints.size() << " px" << endl;
    }
    cout << defaultfloat << setprecision(6);
    cout << "[g] guardar, [ESC] volver" << endl;

    // ---------- Imagenes ----------
    Mat medidas = imagen.clone();
    for (size_t i = 0; i < datos.size(); i++)
    {
        drawContours(medidas, seg.balones, (int)i, Scalar(0, 255, 0), 2);
        circle(medidas, datos[i].centro, 4, Scalar(0, 0, 255), FILLED);

        char texto[40];
        snprintf(texto, sizeof(texto), "#%d C=%.2f", (int)(i + 1), datos[i].circularidad);
        escribirTexto(medidas, texto, Point((int)datos[i].centro.x - 35, (int)datos[i].centro.y - 10), 0.5);
    }

    Mat conPuntos;
    drawKeypoints(imagen, keypoints, conPuntos, Scalar(0, 255, 0), DrawMatchesFlags::DRAW_RICH_KEYPOINTS);

    Mat panel = unirConTitulos({ medidas, conPuntos },
                               { "Medidas de cada balon", "ORB: " + to_string(keypoints.size()) + " puntos" },
                               imagen.rows);

    const string ventana = "Caracterizacion";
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
            guardarResultado(panel, "caracterizacion.jpg");
        }
    }

    destroyAllWindows();
}
