#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QImage>
#include <QColor>
#include <vector>
#include "mismates.h" //mis matrices

struct Cara {
    std::vector<int> indicesPosiciones;
    std::vector<int> indicesTexturas; //guardar las Coordenadas UV
    std::vector<int> indicesNormales;
};

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    void paintEvent(QPaintEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    void cargarModelo(const QString& rutaArchivo);
    MiVector3 calcularIluminacionPhong(const MiVector3& posicionVertice, const MiVector3& normalVertice, const MiVector3& posCamara);

    QImage *bufferImagen;

    //Vector3
    std::vector<MiVector3> posicionesModelo;
    std::vector<MiVector3> texturasModelo; //para las coordenadas UV
    std::vector<MiVector3> normalesModelo;
    std::vector<Cara> carasModelo;

    bool perspectivaActiva;
    int camaraActual;
    bool luzBlancaActiva;
    bool luzAzulActiva;
    bool materialAlternativo;
};

#endif
