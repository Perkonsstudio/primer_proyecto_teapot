#include "mainwindow.h"
#include <QFile>
#include <QTextStream>
#include <QStringList>
#include <QRegularExpression>
#include <QDebug>
#include <QKeyEvent>
#include <QPainter>
#include <algorithm>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
    perspectivaActiva(true), camaraActual(0),
    luzBlancaActiva(true), luzAzulActiva(false),
    materialAlternativo(false)
{
    resize(400, 400);
    bufferImagen = new QImage(400, 400, QImage::Format_RGB32);

    //ruta
    cargarModelo("C:/Users/antra/OneDrive/Documentos/Codigo en visualstudio/cutie/proyecto_uno/teapot/Teapot.obj");
}

MainWindow::~MainWindow() {
    delete bufferImagen;
}

void MainWindow::cargarModelo(const QString& rutaArchivo) {
    QFile archivo(rutaArchivo);
    if (!archivo.open(QIODevice::ReadOnly | QIODevice::Text)) return;

    posicionesModelo.clear();
    texturasModelo.clear();
    normalesModelo.clear();
    carasModelo.clear();

    QTextStream entrada(&archivo);
    while (!entrada.atEnd()) {
        QString linea = entrada.readLine().trimmed();

        if (linea.startsWith("v ")) {
            QStringList p = linea.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);

            posicionesModelo.push_back(MiVector3(p[1].toFloat(), p[2].toFloat(), p[3].toFloat()) * 10.0f);
        }
        else if (linea.startsWith("vt ")) { //Coordenadas de textura
            QStringList p = linea.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
            texturasModelo.push_back(MiVector3(p[1].toFloat(), p[2].toFloat(), 0.0f));
        }
        else if (linea.startsWith("vn ")) {
            QStringList p = linea.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
            normalesModelo.push_back(MiVector3(p[1].toFloat(), p[2].toFloat(), p[3].toFloat()));
        }
        else if (linea.startsWith("f ")) {
            QStringList p = linea.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
            Cara nuevaCara;
            for (int i = 1; i < p.size(); ++i) {
                QStringList indices = p[i].split("/");

                //indice de Vértice
                nuevaCara.indicesPosiciones.push_back(indices[0].toInt() - 1);

                //indice de Textura (vt)
                if (indices.size() >= 2 && !indices[1].isEmpty()) {
                    nuevaCara.indicesTexturas.push_back(indices[1].toInt() - 1);
                }

                //indice de Normal (vn)
                if (indices.size() >= 3 && !indices[2].isEmpty()) {
                    nuevaCara.indicesNormales.push_back(indices[2].toInt() - 1);
                }
            }
            carasModelo.push_back(nuevaCara);
        }
    }


    qDebug() << "Total posiciones:" << posicionesModelo.size();
    qDebug() << "Total caras:" << carasModelo.size();
    if (!posicionesModelo.empty()) {
        qDebug() << "Primer vértice:" << posicionesModelo[0].x << posicionesModelo[0].y << posicionesModelo[0].z;
    }
}

//EVENTOS, CÁMARAS Y SOMBREADO PHONG
void MainWindow::keyPressEvent(QKeyEvent *event)
{
    //tecla 'C' cambio de camara
    if (event->key() == Qt::Key_C) camaraActual = (camaraActual + 1) % 3;

    //controles de luces
    else if (event->key() == Qt::Key_1) luzBlancaActiva = !luzBlancaActiva;
    else if (event->key() == Qt::Key_2) luzAzulActiva = !luzAzulActiva;
    
    //control de material
    else if (event->key() == Qt::Key_M) materialAlternativo = !materialAlternativo;

    update(); //actualiza pantalla
}

MiVector3 MainWindow::calcularIluminacionPhong(const MiVector3& posV, const MiVector3& normV, const MiVector3& posC)
{
    MiVector3 matAmbient, matDiffuse, matSpecular;
    float matShininess;

    if (!materialAlternativo) {
        //material textura marmoleada A
        matAmbient = MiVector3(0.00f, 0.00f, 0.00f);
        matDiffuse = MiVector3(0.50f, 0.50f, 0.50f);
        
        float escalaA = 0.5f;
        int check = std::abs((int)std::floor(posV.x * escalaA) + 
                             (int)std::floor(posV.y * escalaA) + 
                             (int)std::floor(posV.z * escalaA)) % 2;
        if (check == 0) {
            matDiffuse.x *= 0.3f; matDiffuse.y *= 0.3f; matDiffuse.z *= 0.3f; //cuadros oscuros
        }

        matSpecular = MiVector3(0.70f, 0.70f, 0.70f);
        matShininess = 32.00f;
    } else {
        //material textura marmoleada B
        matAmbient = MiVector3(0.23125f, 0.23125f, 0.23125f);
        matDiffuse = MiVector3(0.2775f, 0.2775f, 0.2775f);
        
        float onda = std::sin(posV.y * 1.5f) * std::cos(posV.x * 1.5f);
        if (onda > 0.0f) {
            matDiffuse.x *= 1.5f; matDiffuse.y *= 1.5f; matDiffuse.z *= 1.5f; //color claro
        } else {
            matDiffuse.x *= 0.5f; matDiffuse.y *= 0.5f; matDiffuse.z *= 0.5f; //color oscuro
        }

        matSpecular = MiVector3(0.773911f, 0.773911f, 0.773911f);
        matShininess = 89.60f;
    }

    MiVector3 N = normV.normalizado();
    MiVector3 V = (posC - posV).normalizado();

    //ambiental base
    MiVector3 colorFinal = matAmbient;

    //luz blanca
    if (luzBlancaActiva) {
        MiVector3 posLuz1(0.0f, 50.0f, 100.0f);
        MiVector3 L1 = (posLuz1 - posV).normalizado();
        float diff1 = std::max(0.0f, MiVector3::productoPunto(N, L1));
        
        MiVector3 R1 = (N * 2.0f * MiVector3::productoPunto(N, L1) - L1).normalizado();
        float spec1 = std::pow(std::max(0.0f, MiVector3::productoPunto(V, R1)), matShininess);
        
        //intensidad
        colorFinal = colorFinal + (matDiffuse * diff1) + (matSpecular * spec1);
    }

    //luz Azul
    if (luzAzulActiva) {
        MiVector3 posLuz2(100.0f, 0.0f, 50.0f);
        MiVector3 L2 = (posLuz2 - posV).normalizado();
        float diff2 = std::max(0.0f, MiVector3::productoPunto(N, L2));
        
        MiVector3 R2 = (N * 2.0f * MiVector3::productoPunto(N, L2) - L2).normalizado();
        float spec2 = std::pow(std::max(0.0f, MiVector3::productoPunto(V, R2)), matShininess);
        
        MiVector3 colorLuzAzul(0.2f, 0.2f, 1.0f);
        
        MiVector3 compDifusa = matDiffuse * diff2;
        compDifusa.x *= colorLuzAzul.x; compDifusa.y *= colorLuzAzul.y; compDifusa.z *= colorLuzAzul.z;
        
        MiVector3 compEspecular = matSpecular * spec2;
        compEspecular.x *= colorLuzAzul.x; compEspecular.y *= colorLuzAzul.y; compEspecular.z *= colorLuzAzul.z;

        colorFinal = colorFinal + compDifusa + compEspecular;
    }

    colorFinal.x = std::min(255.0f, std::max(0.0f, colorFinal.x * 255.0f));
    colorFinal.y = std::min(255.0f, std::max(0.0f, colorFinal.y * 255.0f));
    colorFinal.z = std::min(255.0f, std::max(0.0f, colorFinal.z * 255.0f));

    return colorFinal;
}

void MainWindow::paintEvent(QPaintEvent *event) {
    bufferImagen->fill(Qt::black);
    QPainter pb(bufferImagen);

    //camara
    MiVector3 posC;
    if (camaraActual == 0) posC = MiVector3(00.0f, 20.0f, 81.0f);       //frontal elevada
    else if (camaraActual == 1) posC = MiVector3(50.0f, 25.0f, 50.0f); //lateral derecha
    else posC = MiVector3(0.0f, 60.0f, 0.1f);                         //vista desde arriba(Zenital)

    MiMatriz4 mVista = MiMatriz4::lookAt(posC, MiVector3(0.0f, 5.0f, 0.0f), MiVector3(0.0f, 1.0f, 0.0f));
    MiMatriz4 mProy = MiMatriz4::perspectiva(45.0f, 1.0f, 0.1f, 1000.0f);
    MiMatriz4 pipeline = mProy * mVista;

    //render
    struct CaraOrdenada {
        float distanciaZ;
        Cara cara;
    };
    std::vector<CaraOrdenada> carasOrdenadas;

    for (const auto& cara : carasModelo) {
        if (cara.indicesPosiciones.size() < 3) continue;

        MiVector3 v0 = posicionesModelo[cara.indicesPosiciones[0]];
        MiVector3 v1 = posicionesModelo[cara.indicesPosiciones[1]];
        MiVector3 v2 = posicionesModelo[cara.indicesPosiciones[2]];

        MiVector3 normal = MiVector3::productoCruz(v1 - v0, v2 - v0).normalizado();
        MiVector3 centroide = (v0 + v1 + v2) * (1.0f / 3.0f);
        MiVector3 dirCamara = (posC - centroide).normalizado();

        //culling trasero
        if (MiVector3::productoPunto(normal, dirCamara) <= 0) continue;

        MiVector3 vecDist = posC - centroide;
        float distSq = vecDist.x*vecDist.x + vecDist.y*vecDist.y + vecDist.z*vecDist.z;

        carasOrdenadas.push_back({distSq, cara});
    }

    //orden de caras
    std::sort(carasOrdenadas.begin(), carasOrdenadas.end(), [](const CaraOrdenada& a, const CaraOrdenada& b) {
        return a.distanciaZ > b.distanciaZ;
    });

    for (const auto& co : carasOrdenadas) {
        const auto& cara = co.cara;
        
        MiVector3 v0 = posicionesModelo[cara.indicesPosiciones[0]];
        MiVector3 v1 = posicionesModelo[cara.indicesPosiciones[1]];
        MiVector3 v2 = posicionesModelo[cara.indicesPosiciones[2]];

        MiVector3 normal = MiVector3::productoCruz(v1 - v0, v2 - v0).normalizado();
        MiVector3 centroide = (v0 + v1 + v2) * (1.0f / 3.0f);

        QPolygonF poly;
        for (int idx : cara.indicesPosiciones) {
            MiVector3 vt = pipeline.transformar(posicionesModelo[idx]);
            poly << QPointF((vt.x + 1.0f) * 200.0f, (1.0f - vt.y) * 200.0f);
        }

        MiVector3 colorPhong = calcularIluminacionPhong(centroide, normal, posC);
        QColor colorQt(colorPhong.x, colorPhong.y, colorPhong.z);

        pb.setBrush(QBrush(colorQt));
        pb.setPen(Qt::NoPen); //dibujar sin bordes
        pb.drawPolygon(poly);
    }

    pb.end();
    QPainter painterPantalla(this);
    painterPantalla.drawImage(0, 0, *bufferImagen);
}

