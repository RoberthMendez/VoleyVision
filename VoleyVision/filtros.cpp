// ============================================================
// filtros.cpp
// MODULO 2: FILTROS
//
// Filtros espaciales: un kernel se desliza sobre la imagen; en
// cada posicion se multiplican sus valores por los pixeles vecinos,
// se suman y el resultado reemplaza al pixel central (convolucion).
//   - Suavizado: caja, gaussiano, mediana.
//   - Maximo y minimo (no lineales).
//   - Bordes y nitidez: Sobel, Laplaciano, mascara de desenfoque, Canny.
// Transformaciones afines (matriz 2x3 + warpAffine):
//   reflexion, escala, rotacion y cizallamiento.
// Filtro de frecuencia: espectro de la transformada de Fourier.
// ============================================================

#include "modulos.h"
#include "utilidades.h"

#include <cmath>
#include <iostream>

using namespace cv;
using namespace std;

const vector<string> NOMBRES_FILTROS = {
    "Original",
    "Filtro de caja",
    "Gaussiano",
    "Mediana",
    "Maximo",
    "Minimo",
    "Sobel",
    "Laplaciano",
    "Mascara de desenfoque",
    "Canny",
    "Reflexion horizontal",
    "Reflexion vertical",
    "Escala",
    "Rotacion",
    "Cizallamiento",
    "Espectro de Fourier"
};

// ============================================================
// PROCESAMIENTO
// ============================================================

Mat espectroFourier(const Mat& gris)
{
    // 1. Relleno hasta un tamano optimo para la DFT
    Mat padded;
    int m = getOptimalDFTSize(gris.rows);
    int n = getOptimalDFTSize(gris.cols);
    copyMakeBorder(gris, padded, 0, m - gris.rows, 0, n - gris.cols, BORDER_CONSTANT, Scalar::all(0));

    // 2. Imagen compleja: parte real = imagen, parte imaginaria = 0
    Mat real;
    padded.convertTo(real, CV_32F);
    Mat planes[] = { real, Mat::zeros(padded.size(), CV_32F) };
    Mat complexImg;
    merge(planes, 2, complexImg);

    // 3. Transformada discreta de Fourier
    dft(complexImg, complexImg);

    // 4. Magnitud = raiz(Re^2 + Im^2)
    split(complexImg, planes);
    magnitude(planes[0], planes[1], planes[0]);
    Mat mag = planes[0];

    // 5. Escala logaritmica para poder ver el espectro
    mag += Scalar::all(1);
    log(mag, mag);

    // 6. Reorganizar cuadrantes: la frecuencia cero queda en el centro
    mag = mag(Rect(0, 0, mag.cols & -2, mag.rows & -2));
    int cx = mag.cols / 2;
    int cy = mag.rows / 2;

    Mat q0(mag, Rect(0, 0, cx, cy));
    Mat q1(mag, Rect(cx, 0, cx, cy));
    Mat q2(mag, Rect(0, cy, cx, cy));
    Mat q3(mag, Rect(cx, cy, cx, cy));

    Mat tmp;
    q0.copyTo(tmp); q3.copyTo(q0); tmp.copyTo(q3);
    q1.copyTo(tmp); q2.copyTo(q1); tmp.copyTo(q2);

    // 7. Normalizar para mostrar
    normalize(mag, mag, 0, 255, NORM_MINMAX);
    Mat salida;
    mag.convertTo(salida, CV_8U);
    return salida;
}

Mat aplicarFiltro(const Mat& imagen, int tipo, int k)
{
    Mat gris;
    cvtColor(imagen, gris, COLOR_BGR2GRAY);
    Mat dst;

    switch (tipo)
    {
    case 1:
        // Promedio de los vecinos en una ventana k x k
        boxFilter(imagen, dst, -1, Size(k, k));
        break;

    case 2:
        // Promedio ponderado: los vecinos cercanos pesan mas
        GaussianBlur(imagen, dst, Size(k, k), 0);
        break;

    case 3:
        // Mediana de los vecinos: quita el ruido sal y pimienta
        medianBlur(imagen, dst, k);
        break;

    case 4:
    {
        // Maximo de los vecinos (equivale a una dilatacion)
        Mat kernel = getStructuringElement(MORPH_RECT, Size(k, k));
        dilate(imagen, dst, kernel);
        break;
    }

    case 5:
    {
        // Minimo de los vecinos (equivale a una erosion)
        Mat kernel = getStructuringElement(MORPH_RECT, Size(k, k));
        erode(imagen, dst, kernel);
        break;
    }

    case 6:
    {
        // Sobel en X y en Y, y se combinan los dos gradientes
        Mat gradX, gradY, absGradX, absGradY;
        Sobel(gris, gradX, CV_16S, 1, 0, 3);
        Sobel(gris, gradY, CV_16S, 0, 1, 3);
        convertScaleAbs(gradX, absGradX);
        convertScaleAbs(gradY, absGradY);
        addWeighted(absGradX, 0.5, absGradY, 0.5, 0, dst);
        break;
    }

    case 7:
    {
        // Paso alto espacial con el kernel del Laplaciano
        float datos[9] = {  0, -1,  0,
                           -1,  4, -1,
                            0, -1,  0 };
        Mat kernel(3, 3, CV_32F, datos);
        Mat lap;
        filter2D(gris, lap, CV_16S, kernel);
        convertScaleAbs(lap, dst);
        break;
    }

    case 8:
    {
        // Mascara de desenfoque: imagen + (imagen - imagen suavizada)
        Mat suavizada;
        GaussianBlur(imagen, suavizada, Size(k, k), 0);
        addWeighted(imagen, 2.0, suavizada, -1.0, 0, dst);
        break;
    }

    case 9:
        // Canny: bordes finos y continuos
        Canny(gris, dst, 100, 200);
        break;

    case 10:
    {
        // Reflexion respecto al eje vertical (espejo izquierda-derecha)
        double datos[6] = { -1, 0, (double)imagen.cols - 1,
                             0, 1, 0 };
        Mat Mx(2, 3, CV_64F, datos);
        warpAffine(imagen, dst, Mx, imagen.size());
        break;
    }

    case 11:
    {
        // Reflexion respecto al eje horizontal (espejo arriba-abajo)
        double datos[6] = { 1,  0, 0,
                            0, -1, (double)imagen.rows - 1 };
        Mat My(2, 3, CV_64F, datos);
        warpAffine(imagen, dst, My, imagen.size());
        break;
    }

    case 12:
    {
        // Escala: sx en el ancho y sy en el alto
        double sx = 1.5, sy = 0.75;
        double datos[6] = { sx, 0,  0,
                            0,  sy, 0 };
        Mat M(2, 3, CV_64F, datos);
        warpAffine(imagen, dst, M, Size((int)(imagen.cols * sx), (int)(imagen.rows * sy)));
        break;
    }

    case 13:
    {
        // Rotacion de 45 grados alrededor del centro
        Point2f centro(imagen.cols / 2.0f, imagen.rows / 2.0f);
        Mat rotMat = getRotationMatrix2D(centro, 45.0, 1.0);
        warpAffine(imagen, dst, rotMat, imagen.size());
        break;
    }

    case 14:
    {
        // Cizallamiento: shx en X y shy en Y
        double shx = 0.5, shy = 0.2;
        double datos[6] = { 1,   shx, 0,
                            shy, 1,   0 };
        Mat shearMat(2, 3, CV_64F, datos);
        int nuevoAncho = (int)(imagen.cols + abs(shx) * imagen.rows);
        int nuevoAlto = (int)(imagen.rows + abs(shy) * imagen.cols);
        warpAffine(imagen, dst, shearMat, Size(nuevoAncho, nuevoAlto));
        break;
    }

    case 15:
        dst = espectroFourier(gris);
        break;

    default:
        dst = imagen.clone();
        break;
    }

    return aColor(dst);
}

// ============================================================
// INTERFAZ
// ============================================================

void moduloFiltros()
{
    cout << endl << "------ FILTROS ------" << endl;
    string nombre = elegirImagen("partido.jpg");
    Mat original = cargarImagen(nombre);
    if (original.empty())
    {
        return;
    }

    Mat imagen = ajustarTamano(original, 640, 480);

    cout << endl << "Controles (con la ventana de imágenes seleccionada):" << endl;
    cout << "  Flecha izquierda / derecha: filtro anterior / siguiente." << endl;
    cout << "  Flecha arriba / abajo: kernel más grande / más pequeño (filtros 1 a 5 y 8)." << endl;
    cout << "  [g] guardar, [ESC] volver" << endl;

    const string ventana = "Filtros";
    namedWindow(ventana, WINDOW_AUTOSIZE);

    const int totalFiltros = (int)NOMBRES_FILTROS.size();
    int filtro = 1;
    int k = 5;   // tamano del kernel: 1, 3, 5, ... 15
    bool cambiar = true;
    Mat panel;

    while (true)
    {
        if (cambiar)
        {
            cambiar = false;
            Mat resultado = aplicarFiltro(imagen, filtro, k);

            string titulo = NOMBRES_FILTROS[filtro];
            if ((filtro >= 1 && filtro <= 5) || filtro == 8)
            {
                titulo += "  " + to_string(k) + "x" + to_string(k);
            }

            Mat imagenes = unirConTitulos({ imagen, resultado }, { "Original", titulo }, max(imagen.rows, 460));
            Mat menu = menuLateral("FILTROS", NOMBRES_FILTROS, filtro,
                                   { "Izq / Der: cambiar filtro",
                                     "Arriba / Abajo: kernel " + to_string(k) + "x" + to_string(k),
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
            filtro = (filtro + 1) % totalFiltros;
            cambiar = true;
        }
        else if (tecla == FLECHA_IZQUIERDA)
        {
            filtro = (filtro + totalFiltros - 1) % totalFiltros;
            cambiar = true;
        }
        else if (tecla == FLECHA_ARRIBA && k < 15)
        {
            k += 2;
            cambiar = true;
        }
        else if (tecla == FLECHA_ABAJO && k > 1)
        {
            k -= 2;
            cambiar = true;
        }
        else if (tecla == 'g' || tecla == 'G')
        {
            guardarResultado(panel, "filtro_" + to_string(filtro) + ".jpg");
        }
    }

    destroyAllWindows();
}
