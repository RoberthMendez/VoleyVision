// ============================================================
// VoleyVision
// Procesamiento de imagenes de voleibol con C++ y OpenCV.
//
// main.cpp: menu principal. Cada opcion llama a un modulo que
// esta en su propio archivo .cpp.
// ============================================================

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

#include "modulos.h"
#include "utilidades.h"

#include <opencv2/core/utils/logger.hpp>
#include <iostream>

using namespace std;

void mostrarMenu()
{
    cout << endl;
    cout << "==================================================" << endl;
    cout << "   VOLEYVISION · Procesamiento de imágenes de vóley" << endl;
    cout << "==================================================" << endl;
    cout << "  ¿Qué quieres hacer?" << endl;
    cout << "  1. Modelos de cámara y calibración" << endl;
    cout << "  2. Filtros" << endl;
    cout << "  3. Histogramas" << endl;
    cout << "  4. Umbralización y binarización" << endl;
    cout << "  5. Morfología matemática" << endl;
    cout << "  6. Segmentación" << endl;
    cout << "  7. Caracterización" << endl;
    cout << "  0. Salir" << endl;
    cout << "Opción: ";
}

int main()
{
#ifdef _WIN32
    // Para que la consola de Windows muestre bien las tildes y la ñ
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    // Solo mostrar errores de OpenCV, no mensajes informativos
    cv::utils::logging::setLogLevel(cv::utils::logging::LOG_LEVEL_ERROR);

    cout << "Carpeta de imágenes: " << carpetaImagenes() << endl;

    while (true)
    {
        mostrarMenu();
        int opcion = leerOpcion();

        switch (opcion)
        {
        case 1: moduloModelosCamara(); break;
        case 2: moduloFiltros(); break;
        case 3: moduloHistogramas(); break;
        case 4: moduloUmbralizacion(); break;
        case 5: moduloMorfologia(); break;
        case 6: moduloSegmentacion(); break;
        case 7: moduloCaracterizacion(); break;
        case 0:
            cout << "Hasta luego." << endl;
            return 0;
        default:
            cout << "Opción no válida." << endl;
            break;
        }
    }
}
