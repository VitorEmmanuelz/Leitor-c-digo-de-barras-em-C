#ifndef EAN8_H
#define EAN8_H

#include <stdbool.h>

 /*CONSTANTES DO PADRÃO EAN-8
 * Um código EAN-8 completo possui exatamente 67 áreas (módulos) horizontais:
 *    3 áreas: marcador inicial ("101")
 *    28 áreas: 4 primeiros dígitos em L-code (4 * 7 = 28)
 *    5 áreas: marcador central ("01010")
 *   28 áreas: 4 últimos dígitos em R-code (4 * 7 = 28)
 *    3 áreas: marcador final ("101")
 *  3 + 28 + 5 + 28 + 3 = 67 áreas.
 */
#define TOTAL_AREAS 67
#define TOTAL_DIGITOS 8

/*
 * ESTRUTURA DE DADOS COMPARTILHADA (ImagemPBM)
 * Representa uma imagem monocromática no formato PBM ASCII (P1) na memória.
 * largura: número de colunas (pixels na horizontal)
 * altura:  número de linhas (pixels na vertical)
 *  pixels:  matriz bidimensional alocada dinamicamente [altura][largura],
 *            onde '0' = pixel branco e '1' = pixel preto.
 */
typedef struct
{
    int largura;
    int altura;
    char **pixels;
} ImagemPBM;

/* Tabelas globais de codificação (definidas em ean8.c) */
extern const char *L_CODE[10];
extern const char *R_CODE[10];

/*
 * PROTÓTIPOS DAS FUNÇÕES COMPARTILHADAS
*/

/* Gerenciamento de memória e arquivos PBM */
ImagemPBM *criar_imagem_pbm(int largura, int altura);
void liberar_imagem_pbm(ImagemPBM *img);
bool salvar_imagem_pbm(const ImagemPBM *img, const char *caminho);
ImagemPBM *carregar_imagem_pbm(const char *caminho);

/* Codificação, decodificação e validação EAN-8 */
int calcular_digito_verificador(const char *codigo7);
int validar_identificador_ean8(const char *codigo);
void montar_sequencia_areas(const char *codigo8, char saida[TOTAL_AREAS + 1]);
int decodificar_bloco(const char *bloco7, bool usar_r_code);

/* Recurso extra (+pontos): desenha os 8 dígitos abaixo das barras */
void desenhar_digito_bitmap(ImagemPBM *img, int digito, int x_inicio, int y_inicio);

#endif