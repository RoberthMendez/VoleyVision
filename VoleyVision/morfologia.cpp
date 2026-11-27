// ============================================================
// morfologia.cpp
// MODULO 5: MORFOLOGIA MATEMATICA
//
// Se usa un elemento estructurante (cuadrado, elipse o cruz) que
// se desliza sobre la imagen como una sonda.
//   - Erosion: el pixel queda blanco solo si TODOS los pixeles bajo
//     el elemento son blancos (en gris: el minimo). El objeto se
//     encoge y desaparecen puntos sueltos.
//   - Dilatacion: el pixel queda blanco si AL MENOS UNO es blanco
//     (en gris: el maximo). El objeto crece y se rellenan huecos.
//   - Apertura = erosion + dilatacion: quita ruido pequeno.
//   - Cierre = dilatacion + erosion: tapa huecos pequenos.
//   - Gradiente = dilatacion - erosion: deja el borde.
// Funciona sobre imagenes binarias y en escala de grises.
// ============================================================

#include "modulos.h"
#include "utilidades.h"

#include <iostream>

using namespace cv;
using namespace std;

const vector<string> NOMBRES_MORFOLOGIA = {
    "Erosion",
    "Dilatacion",
    "Apertura",
    "Cierre",
    "Gradiente"
};

const vector<string> NOMBRES_FORMAS = {
    "Cuadrado",
    "Elipse",
    "Cruz"
};

// ============================================================
// PROCESAMIENTO
// ============================================================

Mat aplicarMorfologia(const Mat& imagen, int operacion, int tamano, int forma)
{
    const int formas[] = { MORPH_RECT, MORPH_ELLIPSE, MORPH_CROSS };
    Mat kernel = getStructuringElement(formas[forma], Size(tamano, tamano));

    Mat dst;

    switch (operacion)
    {
    case 0:
        erode(imagen, dst, kernel);
        break;

    case 1:
        dilate(imagen, dst, kernel);
        break;

    case 2:
        morphologyEx(imagen, dst, MORPH_OPEN, kernel);
        break;

    case 3:
        morphologyEx(imagen, dst, MORPH_CLOSE, kernel);
        break;

    case 4:
        morphologyEx(imagen, dst, MORPH_GRADIENT, kernel);
        break;

    default:
        dst = imagen.clone();
        break;
    }

    return dst;
}

// ============================================================
// INTERFAZ
// ============================================================

void moduloMorfologia()
{
    cout << endl << "------ MORFOLOGÍA MATEMÁTICA ------" << endl;
    string nombre = elegirImagen("balon.jpg");
    Mat original = cargarImagen(nombre);
    if (original.empty())
    {
        return;
    }

    Mat imagen = ajustarTamano(original, 450, 450);

    // Imagen en gris y su version binaria (Otsu, invertida para que
    // las partes oscuras del balon queden blancas)
    Mat gris, binaria;
    cvtColor(imagen, gris, COLOR_BGR2GRAY);
    threshold(gris, binaria, 0, 255, THRESH_BINARY_INV | THRESH_OTSU);

    cout << endl << "Controles (con la ventana de imágenes seleccionada):" << endl;
    cout << "  Flecha izquierda / derecha: operación anterior / siguiente." << endl;
    cout << "  Flecha arriba / abajo: elemento estructurante más grande / más pequeño." << endl;
    cout << "  [f] cambiar la forma (cuadrado, elipse, cruz)." << endl;
    cout << "  [t] cambiar el tipo (morfología binaria o en escala de grises)." << endl;
    cout << "  [g] guardar, [ESC] volver" << endl;

    const string ventana = "Morfologia matematica";
    namedWindow(ventana, WINDOW_AUTOSIZE);

    const int totalOperaciones = (int)NOMBRES_MORFOLOGIA.size();
    int operacion = 0;
    int forma = 1;      // elipse
    int k = 5;          // tamano del elemento: 1, 3, 5, ... 31
    int tipo = 0;       // 0 binaria, 1 escala de grises
    bool cambiar = true;
    Mat panel;

    while (true)
    {
        if (cambiar)
        {
            cambiar = false;

            Mat entrada = (tipo == 0) ? binaria : gris;
            Mat resultado = aplicarMorfologia(entrada, operacion, k, forma);

            string titulo = NOMBRES_MORFOLOGIA[operacion] + " " + to_string(k) + "x" + to_string(k);
            Mat imagenes = unirConTitulos({ imagen, entrada, resultado },
                                          { "Original", tipo == 0 ? "Binaria (Otsu)" : "Escala de grises", titulo },
                                          max(imagen.rows, 400));

            Mat menu = menuLateral("MORFOLOGIA", NOMBRES_MORFOLOGIA, operacion,
                                   { "Elemento: " + NOMBRES_FORMAS[forma] + " " + to_string(k) + "x" + to_string(k),
                                     string("Tipo: ") + (tipo == 0 ? "binaria" : "escala de grises"),
                                     "",
                                     "Izq / Der: cambiar operacion",
                                     "Arriba / Abajo: tamano",
                                     "f: forma   t: tipo",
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
            operacion = (operacion + 1) % totalOperaciones;
            cambiar = true;
        }
        else if (tecla == FLECHA_IZQUIERDA)
        {
            operacion = (operacion + totalOperaciones - 1) % totalOperaciones;
            cambiar = true;
        }
        else if (tecla == FLECHA_ARRIBA && k < 31)
        {
            k += 2;
            cambiar = true;
        }
        else if (tecla == FLECHA_ABAJO && k > 1)
        {
            k -= 2;
            cambiar = true;
        }
        else if (tecla == 'f' || tecla == 'F')
        {
            forma = (forma + 1) % (int)NOMBRES_FORMAS.size();
            cambiar = true;
        }
        else if (tecla == 't' || tecla == 'T')
        {
            tipo = 1 - tipo;
            cambiar = true;
        }
        else if (tecla == 'g' || tecla == 'G')
        {
            guardarResultado(panel, "morfologia_" + to_string(operacion) + ".jpg");
        }
    }

    destroyAllWindows();
}
