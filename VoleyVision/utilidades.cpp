// ============================================================
// utilidades.cpp
// Implementacion de las funciones de apoyo (ver utilidades.h).
// ============================================================

#include "utilidades.h"

#include <algorithm>
#include <filesystem>
#include <iostream>

using namespace cv;
using namespace std;
namespace fs = std::filesystem;

// ------------------------------------------------------------
// Carpetas de trabajo
// ------------------------------------------------------------

string carpetaImagenes()
{
    // Visual Studio ejecuta el programa desde la carpeta del proyecto,
    // y la carpeta "imagenes" esta un nivel mas arriba. Por eso se
    // prueban varias ubicaciones posibles.
    const vector<string> opciones = { "imagenes", "../imagenes", "../../imagenes" };

    for (const string& opcion : opciones)
    {
        if (fs::exists(opcion) && fs::is_directory(opcion))
        {
            return opcion + "/";
        }
    }

    cout << "[AVISO] No se encontro la carpeta 'imagenes'." << endl;
    return "imagenes/";
}

string carpetaResultados()
{
    // La carpeta "resultados" se crea al lado de la carpeta "imagenes".
    string imagenes = carpetaImagenes();
    fs::path resultados = fs::path(imagenes).parent_path().parent_path() / "resultados";

    if (!fs::exists(resultados))
    {
        fs::create_directories(resultados);
    }

    return resultados.string() + "/";
}

// ------------------------------------------------------------
// Cargar, escoger y guardar imagenes
// ------------------------------------------------------------

Mat cargarImagen(const string& nombre)
{
    string ruta = carpetaImagenes() + nombre;
    Mat imagen = imread(ruta);

    if (imagen.empty())
    {
        cout << "[ERROR] No se pudo abrir la imagen: " << ruta << endl;
    }

    return imagen;
}

string elegirImagen(const string& porDefecto)
{
    // Se buscan los archivos .jpg, .jpeg y .png de la carpeta "imagenes".
    vector<string> archivos;

    for (const auto& entrada : fs::directory_iterator(carpetaImagenes()))
    {
        if (!entrada.is_regular_file())
        {
            continue;
        }

        string extension = entrada.path().extension().string();
        transform(extension.begin(), extension.end(), extension.begin(), ::tolower);

        if (extension == ".jpg" || extension == ".jpeg" || extension == ".png")
        {
            archivos.push_back(entrada.path().filename().string());
        }
    }

    sort(archivos.begin(), archivos.end());

    cout << endl << "Imágenes disponibles:" << endl;

    for (size_t i = 0; i < archivos.size(); i++)
    {
        cout << "  " << (i + 1) << ". " << archivos[i] << endl;
    }

    cout << "Escribe el número de la imagen (Enter = " << porDefecto << "): ";

    string linea;
    getline(cin, linea);

    try
    {
        int numero = stoi(linea);

        if (numero >= 1 && numero <= (int)archivos.size())
        {
            return archivos[numero - 1];
        }
    }
    catch (...)
    {
        // Si no se escribio un numero valido se usa la imagen por defecto.
    }

    return porDefecto;
}

void guardarResultado(const Mat& imagen, const string& nombre)
{
    string ruta = carpetaResultados() + nombre;
    imwrite(ruta, imagen);
    cout << "Resultado guardado en: " << ruta << endl;
}

// ------------------------------------------------------------
// Ayudas para mostrar imagenes
// ------------------------------------------------------------

Mat ajustarTamano(const Mat& imagen, int anchoMax, int altoMax)
{
    double escala = min((double)anchoMax / imagen.cols, (double)altoMax / imagen.rows);

    if (escala >= 1.0)
    {
        return imagen.clone();
    }

    Mat salida;
    resize(imagen, salida, Size(), escala, escala, INTER_AREA);
    return salida;
}

Mat aColor(const Mat& imagen)
{
    if (imagen.channels() == 3)
    {
        return imagen.clone();
    }

    Mat salida;
    cvtColor(imagen, salida, COLOR_GRAY2BGR);
    return salida;
}

void escribirTexto(Mat& imagen, const string& texto, Point posicion, double escala, Scalar color)
{
    int base = 0;
    Size tam = getTextSize(texto, FONT_HERSHEY_SIMPLEX, escala, 1, &base);

    // Rectangulo oscuro detras del texto
    rectangle(imagen,
              Point(posicion.x - 3, posicion.y - tam.height - 4),
              Point(posicion.x + tam.width + 3, posicion.y + base),
              Scalar(30, 30, 30), FILLED);

    putText(imagen, texto, posicion, FONT_HERSHEY_SIMPLEX, escala, color, 1, LINE_AA);
}

Mat unirConTitulos(const vector<Mat>& imagenes, const vector<string>& titulos, int alto)
{
    const int altoTitulo = 30;
    vector<Mat> partes;

    for (size_t i = 0; i < imagenes.size(); i++)
    {
        // Todas las imagenes quedan con el mismo alto
        Mat img = aColor(imagenes[i]);
        double escala = (double)alto / img.rows;
        resize(img, img, Size(), escala, escala, INTER_AREA);

        // Barra de titulo encima de cada imagen
        Mat barra(altoTitulo, img.cols, CV_8UC3, Scalar(45, 45, 45));
        if (i < titulos.size())
        {
            putText(barra, titulos[i], Point(8, 21), FONT_HERSHEY_SIMPLEX, 0.6,
                    Scalar(255, 255, 255), 1, LINE_AA);
        }

        Mat conTitulo;
        vconcat(barra, img, conTitulo);
        partes.push_back(conTitulo);

        // Separador blanco entre imagenes
        if (i + 1 < imagenes.size())
        {
            partes.push_back(Mat(conTitulo.rows, 4, CV_8UC3, Scalar(255, 255, 255)));
        }
    }

    Mat panel;
    hconcat(partes, panel);
    return panel;
}

Mat apilarVertical(const vector<Mat>& imagenes)
{
    int ancho = 0;
    for (const Mat& img : imagenes)
    {
        ancho = max(ancho, img.cols);
    }

    vector<Mat> partes;
    for (size_t i = 0; i < imagenes.size(); i++)
    {
        Mat img = aColor(imagenes[i]);
        copyMakeBorder(img, img, 0, 0, 0, ancho - img.cols, BORDER_CONSTANT, Scalar(255, 255, 255));
        partes.push_back(img);

        // Separador blanco entre imagenes
        if (i + 1 < imagenes.size())
        {
            partes.push_back(Mat(4, ancho, CV_8UC3, Scalar(255, 255, 255)));
        }
    }

    Mat resultado;
    vconcat(partes, resultado);
    return resultado;
}

Mat menuLateral(const string& titulo, const vector<string>& opciones, int actual,
                const vector<string>& ayuda, int alto)
{
    int altoNecesario = 60 + 22 * (int)opciones.size() + 20 * (int)ayuda.size();
    Mat menu(max(alto, altoNecesario), 290, CV_8UC3, Scalar(45, 45, 45));
    putText(menu, titulo, Point(12, 26), FONT_HERSHEY_SIMPLEX, 0.65, Scalar(255, 255, 255), 1, LINE_AA);

    int y = 52;
    for (int i = 0; i < (int)opciones.size(); i++)
    {
        if (i == actual)
        {
            rectangle(menu, Point(4, y - 16), Point(285, y + 6), Scalar(0, 140, 255), FILLED);
        }
        putText(menu, to_string(i) + ". " + opciones[i], Point(12, y),
                FONT_HERSHEY_SIMPLEX, 0.5, Scalar(255, 255, 255), 1, LINE_AA);
        y += 22;
    }

    y += 10;
    for (const string& linea : ayuda)
    {
        putText(menu, linea, Point(12, y), FONT_HERSHEY_SIMPLEX, 0.45, Scalar(200, 200, 200), 1, LINE_AA);
        y += 20;
    }

    return menu;
}

Mat conMenu(const Mat& menu, const Mat& imagenes)
{
    int alto = max(menu.rows, imagenes.rows);
    Mat m, i;
    copyMakeBorder(menu, m, 0, alto - menu.rows, 0, 0, BORDER_CONSTANT, Scalar(45, 45, 45));
    copyMakeBorder(aColor(imagenes), i, 0, alto - imagenes.rows, 0, 0, BORDER_CONSTANT, Scalar(255, 255, 255));

    Mat panel;
    hconcat(m, i, panel);
    return panel;
}

void mostrar(const string& ventana, const Mat& imagen)
{
    imshow(ventana, ajustarTamano(imagen, ANCHO_PANTALLA, ALTO_PANTALLA));
}

// ------------------------------------------------------------
// Consola y ventanas
// ------------------------------------------------------------

int leerTecla(int espera)
{
    int tecla = waitKeyEx(espera);

    switch (tecla)
    {
    case -1:
        return -1;

    // Flechas: el primer numero es el codigo en Windows, el segundo en Linux
    case 2424832: case 65361: return FLECHA_IZQUIERDA;
    case 2555904: case 65363: return FLECHA_DERECHA;
    case 2490368: case 65362: return FLECHA_ARRIBA;
    case 2621440: case 65364: return FLECHA_ABAJO;

    default:
        return tecla & 0xFF;
    }
}

int leerOpcion()
{
    while (true)
    {
        string linea;
        getline(cin, linea);

        try
        {
            return stoi(linea);
        }
        catch (...)
        {
            cout << "Escribe un número válido: ";
        }
    }
}

bool ventanaCerrada(const string& nombreVentana)
{
    try
    {
        return getWindowProperty(nombreVentana, WND_PROP_VISIBLE) < 1;
    }
    catch (...)
    {
        return true;
    }
}
