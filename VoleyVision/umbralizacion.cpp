// ============================================================
// umbralizacion.cpp
// MODULO 4: UMBRALIZACION Y BINARIZACION
//
// Se compara cada pixel (en escala de grises) con un umbral T.
// Umbralizacion global (un solo T para toda la imagen):
//   - Binaria: blanco si el pixel > T, si no negro.
//   - Binaria inversa: al reves.
//   - Truncamiento: los pixeles > T quedan en T.
//   - A cero: los pixeles <= T quedan en negro, el resto igual.
//   - Otsu: calcula solo el mejor T a partir del histograma.
// Umbralizacion adaptativa (un T distinto para cada zona):
//   - Media: T = promedio de los vecinos - C.
//   - Gaussiana: T = suma ponderada gaussiana de los vecinos - C.
// ============================================================

#include "modulos.h"
#include "utilidades.h"

#include <iostream>

using namespace cv;
using namespace std;

const vector<string> NOMBRES_UMBRALES = {
    "Binaria",
    "Binaria inversa",
    "Truncamiento",
    "A cero",
    "Otsu",
    "Adaptativa media",
    "Adaptativa gaussiana"
};

// ============================================================
// PROCESAMIENTO
// ============================================================

Mat umbralizar(const Mat& gris, int metodo, int umbral, double& umbralUsado)
{
    Mat dst;
    double thresh = umbral;   // valor del umbral
    double maxval = 255;      // valor que toman los pixeles que cumplen
    umbralUsado = thresh;

    switch (metodo)
    {
    case 0:
        threshold(gris, dst, thresh, maxval, THRESH_BINARY);
        break;

    case 1:
        threshold(gris, dst, thresh, maxval, THRESH_BINARY_INV);
        break;

    case 2:
        threshold(gris, dst, thresh, maxval, THRESH_TRUNC);
        break;

    case 3:
        threshold(gris, dst, thresh, maxval, THRESH_TOZERO);
        break;

    case 4:
        // Otsu ignora el valor de la barra y devuelve el umbral que calculo
        umbralUsado = threshold(gris, dst, 0, maxval, THRESH_BINARY | THRESH_OTSU);
        break;

    case 5:
        // Vecindario de 11 x 11 pixeles y constante C = 2
        adaptiveThreshold(gris, dst, maxval, ADAPTIVE_THRESH_MEAN_C, THRESH_BINARY, 11, 2);
        break;

    case 6:
        adaptiveThreshold(gris, dst, maxval, ADAPTIVE_THRESH_GAUSSIAN_C, THRESH_BINARY, 11, 2);
        break;

    default:
        threshold(gris, dst, thresh, maxval, THRESH_BINARY);
        break;
    }

    return dst;
}

// ============================================================
// INTERFAZ
// ============================================================

namespace
{
    // Mejor combinacion para las imagenes del proyecto. Se encontro
    // probando todos los metodos y umbrales, y escogiendo el que deja
    // la silueta del balon mas completa con el fondo mas limpio.
    struct Recomendacion
    {
        int metodo;
        int umbral;
        string motivo;
    };

    Recomendacion mejorCombinacion(const string& nombreImagen)
    {
        if (nombreImagen == "balon.jpg")
        {
            return { 1, 140, "el balón, sobre todo la franja azul, es más oscuro que la pared; "
                             "con T = 140 se ve casi toda su silueta y el fondo queda negro" };
        }
        if (nombreImagen == "balones.jpg")
        {
            return { 0, 130, "los balones son más claros que el pasto; con T = 130 salen los tres "
                             "y casi no queda ruido del pasto" };
        }
        return { 4, 0, "Otsu escoge el umbral solo a partir del histograma" };
    }
}

void moduloUmbralizacion()
{
    cout << endl << "------ UMBRALIZACIÓN Y BINARIZACIÓN ------" << endl;
    string nombre = elegirImagen("balon.jpg");
    Mat original = cargarImagen(nombre);
    if (original.empty())
    {
        return;
    }

    Mat imagen = ajustarTamano(original, 640, 480);

    // La umbralizacion necesita una imagen de un solo canal
    Mat gris;
    cvtColor(imagen, gris, COLOR_BGR2GRAY);

    Recomendacion mejor = mejorCombinacion(nombre);
    string textoMejor = NOMBRES_UMBRALES[mejor.metodo] + (mejor.metodo <= 3 ? ", T = " + to_string(mejor.umbral) : "");

    cout << endl << "Controles (con la ventana de imágenes seleccionada):" << endl;
    cout << "  Flecha izquierda / derecha: método anterior / siguiente." << endl;
    cout << "  Flecha arriba / abajo: subir / bajar el umbral T de 5 en 5 (métodos 0 a 3)." << endl;
    cout << "  [m] ir a la mejor combinación, [g] guardar, [ESC] volver" << endl;
    cout << endl << "Mejor combinación para " << nombre << ": " << textoMejor << endl;
    cout << "  Por qué: " << mejor.motivo << "." << endl;
    cout << "  Ojo: con un solo umbral en gris el balón no sale completo; la morfología" << endl;
    cout << "  (siguiente módulo) se encarga de rellenar y limpiar lo que falta." << endl;

    const string ventana = "Umbralizacion";
    namedWindow(ventana, WINDOW_AUTOSIZE);

    const int totalMetodos = (int)NOMBRES_UMBRALES.size();
    int metodo = 0;
    int umbral = 125;
    bool cambiar = true;
    Mat panel;

    while (true)
    {
        if (cambiar)
        {
            cambiar = false;

            double umbralUsado = 0;
            Mat resultado = umbralizar(gris, metodo, umbral, umbralUsado);

            string titulo = NOMBRES_UMBRALES[metodo];
            if (metodo <= 4)
            {
                titulo += "  T = " + to_string((int)umbralUsado);
            }

            Mat imagenes = unirConTitulos({ imagen, gris, resultado }, { "Original", "Escala de grises", titulo },
                                          max(imagen.rows, 400));

            bool esLaMejor = (metodo == mejor.metodo) && (metodo > 3 || umbral == mejor.umbral);
            Mat menu = menuLateral("UMBRALIZACION", NOMBRES_UMBRALES, metodo,
                                   { "Umbral T: " + to_string(umbral) + " (metodos 0 a 3)",
                                     "",
                                     "Mejor combinacion:",
                                     "  " + textoMejor + (esLaMejor ? "  <- actual" : ""),
                                     "",
                                     "Izq / Der: cambiar metodo",
                                     "Arriba / Abajo: umbral +/- 5",
                                     "m: ir a la mejor combinacion",
                                     "g: guardar   ESC: volver" },
                                   imagenes.rows);
            panel = conMenu(menu, imagenes);
            mostrar(ventana, panel);

            if (metodo == 4)
            {
                cout << "Otsu calculó el umbral T = " << (int)umbralUsado << endl;
            }
        }

        int tecla = leerTecla(30);

        if (tecla == 27 || ventanaCerrada(ventana))
        {
            break;
        }
        else if (tecla == FLECHA_DERECHA)
        {
            metodo = (metodo + 1) % totalMetodos;
            cambiar = true;
        }
        else if (tecla == FLECHA_IZQUIERDA)
        {
            metodo = (metodo + totalMetodos - 1) % totalMetodos;
            cambiar = true;
        }
        else if (tecla == FLECHA_ARRIBA && umbral < 255)
        {
            umbral = min(255, umbral + 5);
            cambiar = true;
        }
        else if (tecla == FLECHA_ABAJO && umbral > 0)
        {
            umbral = max(0, umbral - 5);
            cambiar = true;
        }
        else if (tecla == 'm' || tecla == 'M')
        {
            metodo = mejor.metodo;
            if (mejor.metodo <= 3)
            {
                umbral = mejor.umbral;
            }
            cambiar = true;
        }
        else if (tecla == 'g' || tecla == 'G')
        {
            guardarResultado(panel, "umbral_" + to_string(metodo) + ".jpg");
        }
    }

    destroyAllWindows();
}
