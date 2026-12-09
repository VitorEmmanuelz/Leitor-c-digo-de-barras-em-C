#include "ean8.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char *argv[])
{
    /* 1. Verifica se o nome do arquivo PBM foi passado na linha de comando */
    if (argc != 2)
    {
        fprintf(stderr, "Uso: %s <arquivo_entrada.pbm>\n", argv[0]);
        return 1;
    }

    /* 2. Tenta carregar e validar o cabeçalho e os pixels do arquivo PBM */
    ImagemPBM *img = carregar_imagem_pbm(argv[1]);
    if (img == NULL)
    {
        fprintf(stderr, "Erro: arquivo invalido.\n");
        return 1;
    }

    /* 3. Procura de cima para baixo a primeira linha que contenha pelo menos
     * um pixel preto ('1'), que corresponde ao topo das barras do código */
    int linha_codigo = -1;
    for (int y = 0; y < img->altura && linha_codigo == -1; y++)
    {
        for (int x = 0; x < img->largura; x++)
        {
            if (img->pixels[y][x] == '1')
            {
                linha_codigo = y;
                break;
            }
        }
    }

    /* Se toda a imagem for branca ('0'), não há código de barras */
    if (linha_codigo == -1)
    {
        fprintf(stderr, "Erro: codigo de barras nao encontrado na imagem.\n");
        liberar_imagem_pbm(img);
        return 1;
    }

    /* 4. Identifica o primeiro pixel preto (início) e o último pixel preto (fim)
     * nessa linha para descontar as margens laterais */
    const char *linha = img->pixels[linha_codigo];
    int inicio = 0;
    while (inicio < img->largura && linha[inicio] == '0')
    {
        inicio++;
    }

    int fim = img->largura - 1;
    while (fim >= 0 && linha[fim] == '0')
    {
        fim--;
    }

    /* 5. Calcula a largura total do código e descobre quantos pixels cada área ocupa */
    int largura_codigo = fim - inicio + 1;
    if (largura_codigo <= 0 || largura_codigo % TOTAL_AREAS != 0)
    {
        fprintf(stderr, "Erro: codigo de barras nao encontrado na imagem.\n");
        liberar_imagem_pbm(img);
        return 1;
    }

    int largura_area = largura_codigo / TOTAL_AREAS;

    /* 6. Reduz os pixels agrupados de volta para as 67 áreas lógicas ('0' ou '1'),
     * garantindo que todos os pixels dentro de uma mesma área sejam idênticos */
    char areas[TOTAL_AREAS + 1];
    for (int a = 0; a < TOTAL_AREAS; a++)
    {
        int x_base = inicio + a * largura_area;
        char bit = linha[x_base];
        for (int p = 1; p < largura_area; p++)
        {
            if (linha[x_base + p] != bit)
            {
                fprintf(stderr, "Erro: codigo de barras nao encontrado na imagem.\n");
                liberar_imagem_pbm(img);
                return 1;
            }
        }
        areas[a] = bit;
    }
    areas[TOTAL_AREAS] = '\0';

    /* Libera a imagem da memória, pois já extraímos a sequência de 67 áreas */
    liberar_imagem_pbm(img);

    /* 7. Valida os marcadores fixos do padrão EAN-8:
     * - Início (índices 0..2):  "101"
     * - Centro (índices 31..35): "01010"
     * - Fim    (índices 64..66): "101" */
    if (strncmp(&areas[0], "101", 3) != 0 ||
        strncmp(&areas[31], "01010", 5) != 0 ||
        strncmp(&areas[64], "101", 3) != 0)
    {
        fprintf(stderr, "Erro: codigo de barras nao encontrado na imagem.\n");
        return 1;
    }

    /* 8. Decodifica os 4 primeiros dígitos usando L-code e os 4 últimos usando R-code */
    char identificador[TOTAL_DIGITOS + 1];

    for (int i = 0; i < 4; i++)
    {
        int d = decodificar_bloco(&areas[3 + i * 7], false);
        if (d < 0)
        {
            fprintf(stderr, "Erro: codigo de barras nao encontrado na imagem.\n");
            return 1;
        }
        identificador[i] = (char)('0' + d);
    }

    for (int i = 0; i < 4; i++)
    {
        int d = decodificar_bloco(&areas[36 + i * 7], true);
        if (d < 0)
        {
            fprintf(stderr, "Erro: codigo de barras nao encontrado na imagem.\n");
            return 1;
        }
        identificador[4 + i] = (char)('0' + d);
    }
    identificador[TOTAL_DIGITOS] = '\0';

    /* 9. Confere o dígito verificador para garantir que não houve erro de leitura */
    if (validar_identificador_ean8(identificador) != 0)
    {
        fprintf(stderr, "Erro: digito verificador invalido na leitura do codigo.\n");
        return 1;
    }

    /* 10. Envia o identificador extraído para a saída padrão (stdout) */
    printf("%s\n", identificador);
    return 0;
}