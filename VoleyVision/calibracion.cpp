// ============================================================
// calibracion.cpp
// MODULO 1: MODELOS DE CAMARA Y CALIBRACION
//
// Calibracion con tablero de ajedrez. Se estiman los parametros
// intrinsecos (matriz K) y los coeficientes de distorsion D. Con
// ellos se corrige la distorsion de las fotos y, con los parametros
// extrinsecos (posicion de la camara en cada foto), se dibuja una
// cancha de voleibol en 3D sobre el tablero.
//
//        K = [ fx  0  cx ]      D = [k1 k2 p1 p2 k3]
//            [ 0  fy  cy ]
//            [ 0   0   1 ]
// ============================================================

#include "modulos.h"
#include "utilidades.h"

#include <iomanip>
#include <iostream>

using namespace cv;
using namespace std;

// ============================================================
// PROCESAMIENTO
// ============================================================

ResultadoCalibracion calibrarCamara(const vector<string>& rutas, Size tamanoPatron, float tamanoCuadroMM,
                                    vector<Mat>& imagenesConEsquinas)
{
    ResultadoCalibracion resultado;

    // Coordenadas 3D reales de las esquinas del tablero (en mm).
    // El tablero es plano, por eso Z = 0.
    vector<Point3f> obj_p;
    for (int i = 0; i < tamanoPatron.height; i++)
    {
        for (int j = 0; j < tamanoPatron.width; j++)
        {
            obj_p.push_back(Point3f(j * tamanoCuadroMM, i * tamanoCuadroMM, 0.0f));
        }
    }

    vector<vector<Point3f>> object_points;   // puntos 3D del mundo real
    vector<vector<Point2f>> image_points;    // los mismos puntos en la imagen (2D)

    for (const string& ruta : rutas)
    {
        Mat imagen = imread(ruta);
        if (imagen.empty())
        {
            continue;
        }

        resultado.tamanoImagen = imagen.size();

        Mat gris;
        cvtColor(imagen, gris, COLOR_BGR2GRAY);

        // Buscar las esquinas interiores del tablero
        vector<Point2f> esquinas;
        bool encontrado = findChessboardCorners(gris, tamanoPatron, esquinas);

        if (encontrado)
        {
            // Refinar las esquinas con precision subpixel
            cornerSubPix(gris, esquinas, Size(11, 11), Size(-1, -1),
                         TermCriteria(TermCriteria::EPS + TermCriteria::COUNT, 30, 0.001));

            image_points.push_back(esquinas);
            object_points.push_back(obj_p);
            resultado.foto.push_back((int)imagenesConEsquinas.size());
        }

        // Dibujar las esquinas detectadas
        Mat dibujo = imagen.clone();
        drawChessboardCorners(dibujo, tamanoPatron, esquinas, encontrado);
        imagenesConEsquinas.push_back(dibujo);
    }

    resultado.imagenesUsadas = (int)image_points.size();

    if (resultado.imagenesUsadas < 3)
    {
        return resultado;
    }

    // Calibrar: calcula K y D a partir de los puntos 3D y 2D.
    // Devuelve el error de reproyeccion.
    // Tambien devuelve rvecs y tvecs: la rotacion y traslacion de la
    // camara en cada foto (parametros extrinsecos).
    resultado.errorRMS = calibrateCamera(object_points, image_points, resultado.tamanoImagen,
                                         resultado.matrizCamara, resultado.coefDistorsion,
                                         resultado.rvecs, resultado.tvecs);
    resultado.esquinas = image_points;

    return resultado;
}

Mat dibujarFilasTablero(const Mat& imagen, const vector<Point2f>& esquinas, Size tamanoPatron)
{
    Mat dibujo = imagen.clone();

    for (int fila = 0; fila < tamanoPatron.height; fila++)
    {
        int primero = fila * tamanoPatron.width;
        int ultimo = primero + tamanoPatron.width - 1;

        // Recta ideal entre la primera y la ultima esquina de la fila
        line(dibujo, esquinas[primero], esquinas[ultimo], Scalar(0, 255, 0), 1, LINE_AA);

        // Esquinas reales de la fila, unidas en rojo
        for (int i = primero; i <= ultimo; i++)
        {
            if (i > primero)
            {
                line(dibujo, esquinas[i - 1], esquinas[i], Scalar(0, 0, 255), 1, LINE_AA);
            }
            circle(dibujo, esquinas[i], 3, Scalar(0, 0, 255), FILLED, LINE_AA);
        }
    }

    return dibujo;
}

Mat quitarDistorsion(const Mat& imagen, const vector<Point2f>& esquinas, Size tamanoPatron,
                     const ResultadoCalibracion& r)
{
    // Nueva matriz de camara con alpha = 1: se conserva toda la foto,
    // asi se ven los bordes curvos que deja la correccion
    Mat nuevaK = getOptimalNewCameraMatrix(r.matrizCamara, r.coefDistorsion, imagen.size(), 1);

    Mat corregida;
    undistort(imagen, corregida, r.matrizCamara, r.coefDistorsion, nuevaK);

    // Las esquinas tambien se corrigen para dibujarlas sobre la foto nueva
    vector<Point2f> esquinasCorregidas;
    undistortPoints(esquinas, esquinasCorregidas, r.matrizCamara, r.coefDistorsion, noArray(), nuevaK);

    return dibujarFilasTablero(corregida, esquinasCorregidas, tamanoPatron);
}

Mat dibujarCanchaVoley(const Mat& imagen, const Mat& rvec, const Mat& tvec, const ResultadoCalibracion& r)
{
    // Todo se define en milimetros sobre el tablero (Z = 0 es el tablero,
    // Z negativo sale del tablero hacia la camara). Escala: 100 mm = 9 m,
    // asi la cancha de 18 x 9 m mide 200 x 100 mm (8 x 4 casillas).
    const float L = 200.0f, A = 100.0f, y0 = 12.5f;
    const float m = 100.0f / 9.0f;   // milimetros por metro

    // Convierte puntos 3D en pixeles con K, D, rvec y tvec
    auto proyectar = [&](const vector<Point3f>& puntos3D) {
        vector<Point2f> puntos2D;
        projectPoints(puntos3D, rvec, tvec, r.matrizCamara, r.coefDistorsion, puntos2D);
        vector<Point> enteros;
        for (const auto& p : puntos2D)
        {
            enteros.push_back(Point(cvRound(p.x), cvRound(p.y)));
        }
        return enteros;
    };

    auto linea3D = [&](Mat& img, Point3f a, Point3f b, Scalar color, int grosor) {
        vector<Point> p = proyectar({ a, b });
        line(img, p[0], p[1], color, grosor, LINE_AA);
    };

    Mat dibujo = imagen.clone();

    // 1. Piso de la cancha (naranja, semitransparente)
    vector<Point> piso = proyectar({ Point3f(0, y0, 0), Point3f(L, y0, 0),
                                     Point3f(L, y0 + A, 0), Point3f(0, y0 + A, 0) });
    Mat capa = dibujo.clone();
    fillConvexPoly(capa, piso, Scalar(60, 130, 255), LINE_AA);
    addWeighted(capa, 0.6, dibujo, 0.4, 0, dibujo);

    // 2. Lineas: borde, linea central y lineas de ataque (a 3 m de la red)
    Scalar blanco(255, 255, 255);
    polylines(dibujo, piso, true, blanco, 2, LINE_AA);
    linea3D(dibujo, Point3f(L / 2, y0, 0), Point3f(L / 2, y0 + A, 0), blanco, 2);
    linea3D(dibujo, Point3f(L / 2 - 3 * m, y0, 0), Point3f(L / 2 - 3 * m, y0 + A, 0), blanco, 1);
    linea3D(dibujo, Point3f(L / 2 + 3 * m, y0, 0), Point3f(L / 2 + 3 * m, y0 + A, 0), blanco, 1);

    // 3. Balon apoyado en un lado de la cancha (mas grande que en la
    //    realidad para que se vea). Se proyecta su centro y su radio.
    const float radio = 12.0f;
    Point3f c(L * 0.75f, y0 + A / 2, -radio);
    vector<Point> centro = proyectar({ c });
    vector<Point> bordes = proyectar({ Point3f(c.x + radio, c.y, c.z), Point3f(c.x, c.y + radio, c.z),
                                       Point3f(c.x, c.y, c.z - radio) });
    double radioPx = 0;
    for (const auto& p : bordes)
    {
        radioPx = max(radioPx, norm(p - centro[0]));
    }
    circle(dibujo, centro[0], cvRound(radioPx), Scalar(0, 215, 255), FILLED, LINE_AA);

    // Franjas azules del balon: dos circulos de la esfera proyectados
    vector<Point3f> franja1, franja2;
    for (int g = 0; g <= 360; g += 10)
    {
        double t = g * CV_PI / 180;
        franja1.push_back(Point3f(c.x + radio * (float)cos(t), c.y + radio * (float)sin(t), c.z));
        franja2.push_back(Point3f(c.x + radio * (float)cos(t), c.y, c.z + radio * (float)sin(t)));
    }
    polylines(dibujo, proyectar(franja1), false, Scalar(170, 60, 0), 3, LINE_AA);
    polylines(dibujo, proyectar(franja2), false, Scalar(170, 60, 0), 3, LINE_AA);
    circle(dibujo, centro[0], cvRound(radioPx), Scalar(30, 30, 30), 1, LINE_AA);

    // 4. Red sobre la linea central: dos postes y la malla.
    //    Altura de la red 2.43 m, malla de 1 m de alto.
    float yPoste1 = y0 - 1 * m, yPoste2 = y0 + A + 1 * m;
    float zArriba = -2.43f * m, zAbajo = -1.43f * m;

    vector<Point> malla = proyectar({ Point3f(L / 2, yPoste1, zAbajo), Point3f(L / 2, yPoste2, zAbajo),
                                      Point3f(L / 2, yPoste2, zArriba), Point3f(L / 2, yPoste1, zArriba) });
    Mat capaRed = dibujo.clone();
    fillConvexPoly(capaRed, malla, Scalar(50, 50, 50), LINE_AA);
    addWeighted(capaRed, 0.5, dibujo, 0.5, 0, dibujo);

    for (float y = yPoste1; y <= yPoste2; y += 0.5f * m)
    {
        linea3D(dibujo, Point3f(L / 2, y, zAbajo), Point3f(L / 2, y, zArriba), Scalar(150, 150, 150), 1);
    }
    linea3D(dibujo, Point3f(L / 2, yPoste1, zArriba), Point3f(L / 2, yPoste2, zArriba), blanco, 3);
    linea3D(dibujo, Point3f(L / 2, yPoste1, zAbajo), Point3f(L / 2, yPoste2, zAbajo), blanco, 1);
    linea3D(dibujo, Point3f(L / 2, yPoste1, 0), Point3f(L / 2, yPoste1, zArriba), Scalar(20, 20, 20), 4);
    linea3D(dibujo, Point3f(L / 2, yPoste2, 0), Point3f(L / 2, yPoste2, zArriba), Scalar(20, 20, 20), 4);

    return dibujo;
}

// ============================================================
// INTERFAZ
// ============================================================

namespace
{
    // Imprime una matriz de numeros (double) fila por fila
    void imprimirMatriz(const Mat& m)
    {
        for (int i = 0; i < m.rows; i++)
        {
            cout << "  [ ";
            for (int j = 0; j < m.cols; j++)
            {
                cout << fixed << setprecision(4) << setw(10) << m.at<double>(i, j) << " ";
            }
            cout << "]" << endl;
        }
    }


    void interfazCalibracion()
    {
        // Ajustes de la calibracion
        Size tamanoPatron(9, 6);        // esquinas interiores (columnas, filas)
        float tamanoCuadroMM = 25.0f;   // lado de cada casilla

        vector<String> archivos;
        glob(carpetaImagenes() + "calibracion/*.jpg", archivos, false);

        if (archivos.empty())
        {
            cout << "No hay fotos en la carpeta imagenes/calibracion." << endl;
            return;
        }

        cout << endl << "Tablero de " << tamanoPatron.width << " x " << tamanoPatron.height
             << " esquinas interiores, casillas de " << tamanoCuadroMM << " mm." << endl;
        cout << "Buscando las esquinas en " << archivos.size() << " fotos..." << endl;

        vector<string> rutas(archivos.begin(), archivos.end());
        vector<Mat> conEsquinas;
        ResultadoCalibracion r = calibrarCamara(rutas, tamanoPatron, tamanoCuadroMM, conEsquinas);

        // Mostrar cada foto con las esquinas detectadas
        const string ventana = "Esquinas detectadas";
        namedWindow(ventana, WINDOW_AUTOSIZE);
        for (size_t i = 0; i < conEsquinas.size(); i++)
        {
            Mat vista = conEsquinas[i].clone();
            escribirTexto(vista, "Foto " + to_string(i + 1) + " de " + to_string(conEsquinas.size()),
                          Point(10, 25));
            mostrar(ventana, vista);
            waitKey(400);
        }
        destroyWindow(ventana);

        if (r.imagenesUsadas < 3)
        {
            cout << "Solo se encontró el tablero en " << r.imagenesUsadas << " fotos. Se necesitan más." << endl;
            return;
        }

        double fx = r.matrizCamara.at<double>(0, 0);
        double fy = r.matrizCamara.at<double>(1, 1);
        double cx = r.matrizCamara.at<double>(0, 2);
        double cy = r.matrizCamara.at<double>(1, 2);
        double k1 = r.coefDistorsion.at<double>(0);

        cout << fixed << setprecision(2);
        cout << endl << "========== RESULTADOS DE LA CALIBRACIÓN ==========" << endl;
        cout << "Fotos usadas: " << r.imagenesUsadas << " de " << archivos.size() << endl << endl;
        cout << "Matriz K:" << endl;
        imprimirMatriz(r.matrizCamara);
        cout << endl << "Coeficientes de distorsión D (k1, k2, p1, p2, k3):" << endl;
        imprimirMatriz(r.coefDistorsion);
        cout << endl << setprecision(2);
        cout << "fx = " << fx << ", fy = " << fy << " px: distancia focal en píxeles (el \"zoom\")." << endl;
        cout << "cx = " << cx << ", cy = " << cy << " px: punto principal; casi nunca es el centro exacto ("
             << r.tamanoImagen.width / 2 << ", " << r.tamanoImagen.height / 2 << ")." << endl;
        cout << "k1 = " << setprecision(3) << k1
             << (k1 < 0 ? ": negativo, distorsión de barril." : ": positivo, distorsión de cojín.") << endl;
        cout << "Error de reproyección: " << r.errorRMS << " px";
        if (r.errorRMS < 0.5)
        {
            cout << " (excelente, menos de 0.5)." << endl;
        }
        else if (r.errorRMS < 1.5)
        {
            cout << " (aceptable)." << endl;
        }
        else
        {
            cout << " (alto, conviene repetir las fotos)." << endl;
        }
        cout << defaultfloat << setprecision(6);

        // Guardar los parametros en un archivo YAML
        string archivo = carpetaResultados() + "camera_calibration.yaml";
        FileStorage fs(archivo, FileStorage::WRITE);
        fs.write("camera_matrix", r.matrizCamara);
        fs.write("dist_coeffs", r.coefDistorsion);
        fs.write("reprojection_error", r.errorRMS);
        fs.release();
        cout << endl << "Parámetros guardados en: " << archivo << endl;

        // Ver el efecto de la calibracion en cada foto
        cout << endl << "Ventana de resultados:" << endl;
        cout << "  Original: los puntos rojos de cada fila se curvan y se salen de la recta verde." << endl;
        cout << "  Sin distorsión: con K y D los puntos quedan sobre la recta. Los bordes" << endl;
        cout << "  curvos de la foto muestran cuánto hubo que \"enderezar\" la imagen." << endl;
        cout << "  Cancha en 3D: con la calibración se sabe dónde estaba la cámara en cada" << endl;
        cout << "  foto, así que se puede dibujar una cancha de vóley encima del tablero." << endl;
        cout << "[n] siguiente foto, [g] guardar, [ESC] volver" << endl;

        const string ventana2 = "Calibracion: resultados";
        namedWindow(ventana2, WINDOW_AUTOSIZE);
        size_t vista = 0;
        Mat panel;
        bool cambiar = true;

        while (true)
        {
            if (cambiar)
            {
                cambiar = false;
                Mat original = imread(rutas[r.foto[vista]]);

                Mat conFilas = dibujarFilasTablero(original, r.esquinas[vista], tamanoPatron);
                Mat corregida = quitarDistorsion(original, r.esquinas[vista], tamanoPatron, r);
                Mat cancha = dibujarCanchaVoley(original, r.rvecs[vista], r.tvecs[vista], r);

                // Columna izquierda: original arriba y corregida abajo.
                // Columna derecha: la cancha en grande.
                Mat izquierda = apilarVertical({
                    unirConTitulos({ conFilas }, { "Original (con distorsion)" }, 300),
                    unirConTitulos({ corregida }, { "Sin distorsion" }, 300) });
                Mat derecha = unirConTitulos({ cancha }, { "Cancha de voley en 3D" }, izquierda.rows - 30);

                Mat separador(izquierda.rows, 4, CV_8UC3, Scalar(255, 255, 255));
                hconcat(vector<Mat>{ izquierda, separador, derecha }, panel);
                escribirTexto(panel, "Foto " + to_string(vista + 1) + " de " + to_string(r.foto.size()) +
                              "   [n] siguiente  [g] guardar  [ESC] volver", Point(10, panel.rows - 12));
                mostrar(ventana2, panel);
            }

            int tecla = waitKey(30);
            if (tecla == 27 || ventanaCerrada(ventana2))
            {
                break;
            }
            if (tecla == 'n' || tecla == 'N')
            {
                vista = (vista + 1) % r.foto.size();
                cambiar = true;
            }
            if (tecla == 'g' || tecla == 'G')
            {
                guardarResultado(panel, "calibracion_foto_" + to_string(vista + 1) + ".jpg");
            }
        }

        destroyAllWindows();
    }
}

void moduloModelosCamara()
{
    cout << endl << "------ MODELOS DE CÁMARA Y CALIBRACIÓN ------" << endl;
    interfazCalibracion();
}
