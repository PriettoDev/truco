#include <math.h>
#include <stddef.h>   /* NULL */

#include "layout_mesa.h"
#include "raymath.h"
#include "tela.h"

float layout_angulo_do_assento(int assento) {
    return (float)(((assento % 4) + 4) % 4) * 90.0f;
}

/* Gira (x, y, z) local pelo angulo em volta de Y: x local = direita de quem
   esta no lugar, z local = para fora, na direcao dele. Com angulo 0 e a
   propria base do mundo (o assento 0 olha para -Z e tem +X a direita). */
Vector3 layout_local_para_mundo(float angulo, Vector3 local) {
    float a = angulo * DEG2RAD, c = cosf(a), s = sinf(a);
    return (Vector3){ local.x * c + local.z * s, local.y, -local.x * s + local.z * c };
}

Vector3 layout_ponto_do_assento(int assento, Vector2 local) {
    return layout_local_para_mundo(layout_angulo_do_assento(assento), (Vector3){ local.x, 0.0f, local.y });
}

Vector3 layout_ponto_da_camera(float giro, Vector2 local) {
    return layout_local_para_mundo(giro, (Vector3){ local.x, 0.0f, local.y });
}

/* Mesma conta da GetWorldToScreenEx da raylib (vista, projecao, divisao por
   w), mas para a tela logica fixa: nao depende do tamanho da janela nem de
   estar dentro de um BeginMode3D. */
Vector2 layout_projetar(Vector3 ponto, float giro, float *profundidade) {
    float inc = CAMERA_INCLINACAO * DEG2RAD;
    Vector3 olho = layout_local_para_mundo(giro, (Vector3){ 0.0f, CAMERA_ALTURA, CAMERA_DISTANCIA });
    /* Olha para a frente (para o centro) e para baixo pela inclinacao. */
    Vector3 frente = layout_local_para_mundo(giro, (Vector3){ 0.0f, -sinf(inc), -cosf(inc) });
    Matrix vista, projecao;
    Quaternion q;

    vista = MatrixLookAt(olho, Vector3Add(olho, frente), (Vector3){ 0.0f, 1.0f, 0.0f });
    projecao = MatrixPerspective(CAMERA_FOV * DEG2RAD, (double)TELA_LARGURA / TELA_ALTURA, 0.02, 50.0);
    q = QuaternionTransform((Quaternion){ ponto.x, ponto.y, ponto.z, 1.0f }, vista);
    q = QuaternionTransform(q, projecao);
    if (profundidade) *profundidade = q.w;
    if (fabsf(q.w) < 1e-6f) q.w = 1e-6f;
    return (Vector2){ (q.x / q.w + 1.0f) * 0.5f * TELA_LARGURA,
                      (1.0f - q.y / q.w) * 0.5f * TELA_ALTURA };
}

void layout_eixos_da_camera(float giro, Vector3 *olho, Vector3 *frente, Vector3 *direita, Vector3 *cima) {
    float inc = CAMERA_INCLINACAO * DEG2RAD;
    *olho = layout_local_para_mundo(giro, (Vector3){ 0.0f, CAMERA_ALTURA, CAMERA_DISTANCIA });
    *frente = layout_local_para_mundo(giro, (Vector3){ 0.0f, -sinf(inc), -cosf(inc) });
    /* como a MatrixLookAt da raylib: direita = frente x cima do mundo */
    *direita = Vector3Normalize(Vector3CrossProduct(*frente, (Vector3){ 0.0f, 1.0f, 0.0f }));
    *cima = Vector3CrossProduct(*direita, *frente);
}

float layout_mundo_por_pixel(float profundidade) {
    return 2.0f * profundidade * tanf(CAMERA_FOV * DEG2RAD * 0.5f) / TELA_ALTURA;
}

Vector3 layout_desprojetar(Vector2 tela, float profundidade, float giro) {
    Vector3 olho, frente, direita, cima;
    float k = layout_mundo_por_pixel(profundidade);
    layout_eixos_da_camera(giro, &olho, &frente, &direita, &cima);
    /* a partir do centro da tela: x para a direita, y para cima */
    return Vector3Add(Vector3Add(Vector3Add(olho, Vector3Scale(frente, profundidade)),
                                 Vector3Scale(direita, (tela.x - TELA_LARGURA * 0.5f) * k)),
                      Vector3Scale(cima, (TELA_ALTURA * 0.5f - tela.y) * k));
}

float layout_escala_em(Vector3 ponto, float giro) {
    /* Distancia na tela entre o ponto e outro 1 cm ao lado, na horizontal da
       camera: basta para dimensionar cracha, sombra e halo. */
    Vector3 lado = layout_local_para_mundo(giro, (Vector3){ 0.01f, 0.0f, 0.0f });
    Vector2 a = layout_projetar(ponto, giro, NULL);
    Vector2 b = layout_projetar(Vector3Add(ponto, lado), giro, NULL);
    return Vector2Distance(a, b) * 100.0f;
}

void layout_contorno_zona_central(float giro, Vector2 saida[ZONA_PONTOS]) {
    for (int i = 0; i < ZONA_PONTOS; i++) {
        float a = (float)i / ZONA_PONTOS * 2.0f * PI;
        saida[i] = layout_projetar((Vector3){ ZONA_CENTRAL_RAIO * cosf(a), 0.0f, ZONA_CENTRAL_RAIO * sinf(a) },
                                   giro, NULL);
    }
}

Rectangle layout_area_zona_central(float giro) {
    float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
    for (int i = 0; i < 64; i++) {
        float a = (float)i / 64.0f * 2.0f * PI;
        Vector2 p = layout_projetar((Vector3){ ZONA_CENTRAL_RAIO * cosf(a), 0.0f, ZONA_CENTRAL_RAIO * sinf(a) },
                                    giro, NULL);
        x0 = fminf(x0, p.x); y0 = fminf(y0, p.y); x1 = fmaxf(x1, p.x); y1 = fmaxf(y1, p.y);
    }
    return (Rectangle){ x0, y0, x1 - x0, y1 - y0 };
}
