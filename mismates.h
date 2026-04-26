#ifndef MISMATES_H
#define MISMATES_H

#include <cmath>

//vector 3D
struct MiVector3 {
    float x, y, z;
    MiVector3() : x(0), y(0), z(0) {}
    MiVector3(float _x, float _y, float _z) : x(_x), y(_y), z(_z) {}

    // Operaciones basicas
    MiVector3 operator-(const MiVector3& v) const { return MiVector3(x - v.x, y - v.y, z - v.z); }
    MiVector3 operator+(const MiVector3& v) const { return MiVector3(x + v.x, y + v.y, z + v.z); }
    MiVector3 operator*(float s) const { return MiVector3(x * s, y * s, z * s); }

    MiVector3 normalizado() const {
        float mag = std::sqrt(x*x + y*y + z*z);
        if (mag == 0) return MiVector3();
        return MiVector3(x/mag, y/mag, z/mag);
    }

    static float productoPunto(const MiVector3& a, const MiVector3& b) {
        return a.x*b.x + a.y*b.y + a.z*b.z;
    }

    static MiVector3 productoCruz(const MiVector3& a, const MiVector3& b) {
        return MiVector3(a.y*b.z - a.z*b.y, a.z*b.x - a.x*b.z, a.x*b.y - a.y*b.x);
    }
};

//matriz 4x4
struct MiMatriz4
{
    float m[4][4];

    MiMatriz4() { identidad(); }

    void identidad() {
        for(int i=0; i<4; i++)
            for(int j=0; j<4; j++)
                m[i][j] = (i == j) ? 1.0f : 0.0f;
    }

    //funcion para crear la camara
    static MiMatriz4 lookAt(MiVector3 ojo, MiVector3 centro, MiVector3 arriba) {
        MiVector3 f = (centro - ojo).normalizado();
        MiVector3 s = MiVector3::productoCruz(f, arriba).normalizado();
        MiVector3 u = MiVector3::productoCruz(s, f);

        MiMatriz4 mat;
        mat.m[0][0] = s.x; mat.m[0][1] = s.y; mat.m[0][2] = s.z; mat.m[0][3] = -MiVector3::productoPunto(s, ojo);
        mat.m[1][0] = u.x; mat.m[1][1] = u.y; mat.m[1][2] = u.z; mat.m[1][3] = -MiVector3::productoPunto(u, ojo);
        mat.m[2][0] = -f.x; mat.m[2][1] = -f.y; mat.m[2][2] = -f.z; mat.m[2][3] = MiVector3::productoPunto(f, ojo);
        mat.m[3][0] = 0.0f; mat.m[3][1] = 0.0f; mat.m[3][2] = 0.0f; mat.m[3][3] = 1.0f;
        return mat;
    }

    //funcion para la perspectiva
    static MiMatriz4 perspectiva(float fovGados, float aspecto, float cerca, float lejos) {
        MiMatriz4 mat;
        for(int i=0; i<4; i++) for(int j=0; j<4; j++) mat.m[i][j] = 0.0f;

        float fovRad = fovGados * 3.14159265359f / 180.0f;
        float tanMitadFov = std::tan(fovRad / 2.0f);

        mat.m[0][0] = 1.0f / (aspecto * tanMitadFov);
        mat.m[1][1] = 1.0f / tanMitadFov;
        mat.m[2][2] = -(lejos + cerca) / (lejos - cerca);
        mat.m[2][3] = -(2.0f * lejos * cerca) / (lejos - cerca);
        mat.m[3][2] = -1.0f;
        return mat;
    }

    //multiplicacion de Matrices
    MiMatriz4 operator*(const MiMatriz4& otra) const {
        MiMatriz4 res;
        for(int i=0; i<4; i++) {
            for(int j=0; j<4; j++) {
                res.m[i][j] = m[i][0]*otra.m[0][j] + m[i][1]*otra.m[1][j] +
                              m[i][2]*otra.m[2][j] + m[i][3]*otra.m[3][j];
            }
        }
        return res;
    }

    //transformar de 3D a la Pantalla 2D (division de perspectiva)
    MiVector3 transformar(const MiVector3& v) const {
        float x = v.x*m[0][0] + v.y*m[0][1] + v.z*m[0][2] + m[0][3];
        float y = v.x*m[1][0] + v.y*m[1][1] + v.z*m[1][2] + m[1][3];
        float z = v.x*m[2][0] + v.y*m[2][1] + v.z*m[2][2] + m[2][3];
        float w = v.x*m[3][0] + v.y*m[3][1] + v.z*m[3][2] + m[3][3];

        if (w != 0.0f) { x /= w; y /= w; z /= w; } // Magia del 3D
        return MiVector3(x, y, z);
    }
};

#endif // MISMATES_H
