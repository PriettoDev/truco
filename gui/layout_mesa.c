#include <math.h>
#include <stddef.h>   /* NULL */

#include "layout_mesa.h"
#include "raymath.h"
#include "tela.h"

float layout_angulo_do_assento(int assento) {
    return (float)(((assento % 4) + 4) % 4) * 90.0f;
}

/* Gira (x, z) local pelo angulo: x local = direita de quem esta no lugar,
   z local = para fora, na direcao dele. Com angulo 0 e a propria base do
   mundo (o assento 0 olha para -Z e tem +X a direita). */
static Vector3 girar_local(Vector2 local, float graus) {
    float a = graus * DEG2RAD, c = cosf(a), s = sinf(a);
    return (Vector3){ local.x * c + local.y * s, 0.0f, -local.x * s + local.y * c };
}

Vector3 layout_ponto_do_assento(int assento, Vector2 local) {
    return girar_local(local, layout_angulo_do_assento(assento));
}

Vector3 layout_ponto_da_camera(float giro, Vector2 local) {
    return girar_local(local, giro);
}

/* Mesma conta da GetWorldToScreenEx da raylib (vista, projecao, divisao por
   w), mas para a tela logica fixa: nao depende do tamanho da janela nem de
   estar dentro de um BeginMode3D. */
Vector2 layout_projetar(Vector3 ponto, float giro, float *profundidade) {
    Vector3 olho = girar_local((Vector2){ 0.0f, CAMERA_DISTANCIA }, giro);
    Vector3 alvo = girar_local((Vector2){ 0.0f, CAMERA_ALVO_Z }, giro);
    Matrix vista, projecao;
    Quaternion q;

    olho.y = CAMERA_ALTURA;
    vista = MatrixLookAt(olho, alvo, (Vector3){ 0.0f, 1.0f, 0.0f });
    projecao = MatrixPerspective(CAMERA_FOV * DEG2RAD, (double)TELA_LARGURA / TELA_ALTURA, 0.05, 50.0);
    q = QuaternionTransform((Quaternion){ ponto.x, ponto.y, ponto.z, 1.0f }, vista);
    q = QuaternionTransform(q, projecao);
    if (profundidade) *profundidade = q.w;
    if (fabsf(q.w) < 1e-6f) q.w = 1e-6f;
    return (Vector2){ (q.x / q.w + 1.0f) * 0.5f * TELA_LARGURA,
                      (1.0f - q.y / q.w) * 0.5f * TELA_ALTURA };
}

float layout_escala_em(Vector3 ponto, float giro) {
    /* Distancia na tela entre o ponto e outro 1 cm ao lado, na horizontal da
       camera: basta para dimensionar cracha, sombra e halo. */
    Vector3 lado = girar_local((Vector2){ 0.01f, 0.0f }, giro);
    Vector2 a = layout_projetar(ponto, giro, NULL);
    Vector2 b = layout_projetar(Vector3Add(ponto, lado), giro, NULL);
    return Vector2Distance(a, b) * 100.0f;
}
