#include "ean8.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const char *L_CODE[10] = {
    "0001101", // 0
    "0011001", // 1
    "0010011", // 2
    "0111101", // 3
    "0100011", // 4
    "0110001", // 5
    "0101111", // 6
    "0111011", // 7
    "0110111", // 8
    "0001011"  // 9
};

const char *R_CODE[10] = {
    "1110010", // 0
    "1100110", // 1
    "1101100", // 2
    "1000010", // 3
    "1011100", // 4
    "1001110", // 5
    "1010000", // 6
    "1000100", // 7
    "1001000", // 8
    "1110100"  // 9
};

/*
 * FONTE BITMAP 5x7 PARA DESENHAR OS DÍGITOS ABAIXO DO CÓDIGO (PONTO EXTRA)
 * Cada dígito (0 a 9) possui 7 linhas de 5 caracteres ('1' = preto, '0' = branco).
 */
static const char *FONTE_DIGITOS[10][7] = {
    {"01110", "10001", "10011", "10101", "11001", "10001", "01110"}, // 0
    {"00100", "01100", "00100", "00100", "00100", "00100", "01110"}, // 1
    {"01110", "10001", "00001", "00110", "01000", "10000", "11111"}, // 2
    {"11110", "00001", "00001", "01110", "00001", "00001", "11110"}, // 3
    {"00010", "00110", "01010", "10010", "11111", "00010", "00010"}, // 4
    {"11111", "10000", "11110", "00001", "00001", "10001", "01110"}, // 5
    {"00110", "01000", "10000", "11110", "10001", "10001", "01110"}, // 6
    {"11111", "00001", "00010", "00100", "01000", "01000", "01000"}, // 7
    {"01110", "10001", "10001", "01110", "10001", "10001", "01110"}, // 8
    {"01110", "10001", "10001", "01111", "00001", "00010", "01100"}  // 9
};

/*
 * Cria uma estrutura ImagemPBM na memória heap e inicializa todos os pixels
 * com '0' (fundo totalmente branco).
 */
ImagemPBM *criar_imagem_pbm(int largura, int altura)
{
    if (largura <= 0 || altura <= 0)
    {
        return NULL;
    }

    /* 1. Aloca a struct principal */
    ImagemPBM *img = (ImagemPBM *)malloc(sizeof(ImagemPBM));
    if (img == NULL)
    {
        return NULL;
    }

    img->largura = largura;
    img->altura = altura;

    /* 2. Aloca o vetor de ponteiros para as linhas (altura) */
    img->pixels = (char **)malloc((size_t)altura * sizeof(char *));
    if (img->pixels == NULL)
    {
        free(img);
        return NULL;
    }

    /* 3. Para cada linha, aloca um vetor de caracteres (largura) e preenche com '0' */
    for (int y = 0; y < altura; y++)
    {
        img->pixels[y] = (char *)malloc((size_t)largura * sizeof(char));
        if (img->pixels[y] == NULL)
        {
            /* Caso falhe no meio do caminho, libera o que já foi alocado */
            for (int k = 0; k < y; k++)
            {
                free(img->pixels[k]);
            }
            free(img->pixels);
            free(img);
            return NULL;
        }
        memset(img->pixels[y], '0', (size_t)largura);
    }

    return img;
}

/*
 * Libera toda a memória alocada na ordem inversa da criação (linhas -> vetor
 * de ponteiros -> struct), evitando vazamentos de memória (memory leaks).
 */
void liberar_imagem_pbm(ImagemPBM *img)
{
    if (img == NULL)
    {
        return;
    }
    if (img->pixels != NULL)
    {
        for (int y = 0; y < img->altura; y++)
        {
            free(img->pixels[y]);
        }
        free(img->pixels);
    }
    free(img);
}

bool salvar_imagem_pbm(const ImagemPBM *img, const char *caminho)
{
    if (img == NULL || caminho == NULL)
    {
        return false;
    }

    FILE *fp = fopen(caminho, "w");
    if (fp == NULL)
    {
        return false;
    }

    /* Cabeçalho obrigatório do formato PBM ASCII: P1 na 1ª linha, largura e altura na 2ª */
    fprintf(fp, "P1\n%d %d\n", img->largura, img->altura);

    /* Escreve cada linha da matriz de pixels seguida de quebra de linha */
    for (int y = 0; y < img->altura; y++)
    {
        for (int x = 0; x < img->largura; x++)
        {
            fputc(img->pixels[y][x], fp);
        }
        fputc('\n', fp);
    }

    fclose(fp);
    return true;
}

/* Função auxiliar interna para ignorar espaços em branco e comentários ('#') no PBM */
static void pular_espacos_e_comentarios(FILE *fp)
{
    int c;
    while ((c = fgetc(fp)) != EOF)
    {
        if (isspace(c))
        {
            continue;
        }
        if (c == '#')
        {
            while ((c = fgetc(fp)) != EOF && c != '\n')
            {
                /* Descarta até o fim da linha de comentário */
            }
            continue;
        }
        ungetc(c, fp);
        break;
    }
}

/* ============================================================================
 * CARREGA UM ARQUIVO PBM ASCII (P1) DO DISCO PARA A MEMÓRIA DINÂMICA
 * ============================================================================
 * Retorna NULL caso o arquivo não exista, não comece com "P1", tenha dimensões
 * inválidas ou não possua todos os (largura * altura) pixels necessários.
 */
ImagemPBM *carregar_imagem_pbm(const char *caminho)
{
    FILE *fp = fopen(caminho, "r");
    if (fp == NULL)
    {
        return NULL;
    }

    /* 1. Verifica o número mágico "P1" */
    char magic[3] = {0};
    pular_espacos_e_comentarios(fp);
    if (fscanf(fp, "%2s", magic) != 1 || strcmp(magic, "P1") != 0)
    {
        fclose(fp);
        return NULL;
    }

    /* 2. Lê largura e altura */
    int largura = 0, altura = 0;
    pular_espacos_e_comentarios(fp);
    if (fscanf(fp, "%d", &largura) != 1)
    {
        fclose(fp);
        return NULL;
    }
    pular_espacos_e_comentarios(fp);
    if (fscanf(fp, "%d", &altura) != 1 || largura <= 0 || altura <= 0)
    {
        fclose(fp);
        return NULL;
    }

    /* 3. Aloca dinamicamente a matriz que receberá os pixels */
    ImagemPBM *img = criar_imagem_pbm(largura, altura);
    if (img == NULL)
    {
        fclose(fp);
        return NULL;
    }

    /* 4. Lê cada pixel ('0' ou '1'), ignorando espaços e quebras de linha */
    size_t total_pixels = (size_t)largura * (size_t)altura;
    size_t lidos = 0;
    int c;

    while (lidos < total_pixels && (c = fgetc(fp)) != EOF)
    {
        if (c == '#')
        {
            while ((c = fgetc(fp)) != EOF && c != '\n')
            {
                /* Ignora comentários no meio dos dados */
            }
            continue;
        }
        if (c == '0' || c == '1')
        {
            int y = (int)(lidos / (size_t)largura);
            int x = (int)(lidos % (size_t)largura);
            img->pixels[y][x] = (char)c;
            lidos++;
        }
        else if (!isspace(c))
        {
            /* Encontrou caractere inválido (nem '0', nem '1', nem espaço) */
            liberar_imagem_pbm(img);
            fclose(fp);
            return NULL;
        }
    }

    fclose(fp);

    /* Se o arquivo acabou antes de preencher todos os pixels declarados no cabeçalho */
    if (lidos < total_pixels)
    {
        liberar_imagem_pbm(img);
        return NULL;
    }

    return img;
}

/* ============================================================================
 * CÁLCULO DO DÍGITO VERIFICADOR EAN-8
 * ============================================================================
 * Multiplica os dígitos de posição ímpar (índices 0, 2, 4, 6) por 3 e os de
 * posição par (índices 1, 3, 5) por 1. Retorna quanto falta para o próximo
 * múltiplo de 10.
 */
int calcular_digito_verificador(const char *codigo7)
{
    int soma = 0;
    for (int i = 0; i < 7; i++)
    {
        int digito = codigo7[i] - '0';
        int peso = (i % 2 == 0) ? 3 : 1;
        soma += digito * peso;
    }
    return (10 - (soma % 10)) % 10;
}

/* ============================================================================
 * VALIDAÇÃO DO IDENTIFICADOR DE 8 DÍGITOS
 * ============================================================================
 * Códigos de retorno:
 *   0 -> Identificador válido
 *   1 -> Contém caracteres não numéricos
 *   2 -> Não possui exatamente 8 dígitos
 *   3 -> Dígito verificador inválido
 */
int validar_identificador_ean8(const char *codigo)
{
    size_t tamanho = strlen(codigo);

    /* Verifica primeiro se há caracteres que não sejam dígitos ('0' a '9') */
    for (size_t i = 0; i < tamanho; i++)
    {
        if (!isdigit((unsigned char)codigo[i]))
        {
            return 1;
        }
    }

    /* Verifica se possui exatamente 8 dígitos */
    if (tamanho != TOTAL_DIGITOS)
    {
        return 2;
    }

    /* Verifica se o 8º dígito corresponde ao dígito verificador calculado */
    int dv_esperado = calcular_digito_verificador(codigo);
    int dv_informado = codigo[7] - '0';
    if (dv_esperado != dv_informado)
    {
        return 3;
    }

    return 0;
}

/* 
 * MONTA A STRING DE 67 ÁREAS ('0' E '1') A PARTIR DOS 8 DÍGITOS
*/
void montar_sequencia_areas(const char *codigo8, char saida[TOTAL_AREAS + 1])
{
    int pos = 0;

    /* Marcador inicial: 3 áreas ("101") */
    memcpy(&saida[pos], "101", 3);
    pos += 3;

    /* 4 primeiros dígitos codificados com L-code (28 áreas) */
    for (int i = 0; i < 4; i++)
    {
        memcpy(&saida[pos], L_CODE[codigo8[i] - '0'], 7);
        pos += 7;
    }

    /* Marcador central: 5 áreas ("01010") */
    memcpy(&saida[pos], "01010", 5);
    pos += 5;

    /* 4 últimos dígitos codificados com R-code (28 áreas) */
    for (int i = 4; i < 8; i++)
    {
        memcpy(&saida[pos], R_CODE[codigo8[i] - '0'], 7);
        pos += 7;
    }

    /* Marcador final: 3 áreas ("101") */
    memcpy(&saida[pos], "101", 3);
    pos += 3;

    saida[pos] = '\0';
}

int decodificar_bloco(const char *bloco7, bool usar_r_code)
{
    const char **tabela = usar_r_code ? R_CODE : L_CODE;
    for (int d = 0; d < 10; d++)
    {
        if (strncmp(bloco7, tabela[d], 7) == 0)
        {
            return d;
        }
    }
    return -1; /* Sequência não corresponde a nenhum dígito válido */
}

void desenhar_digito_bitmap(ImagemPBM *img, int digito, int x_inicio, int y_inicio)
{
    if (img == NULL || digito < 0 || digito > 9)
    {
        return;
    }
    for (int dy = 0; dy < 7; dy++)
    {
        for (int dx = 0; dx < 5; dx++)
        {
            int y = y_inicio + dy;
            int x = x_inicio + dx;
            if (y >= 0 && y < img->altura && x >= 0 && x < img->largura)
            {
                img->pixels[y][x] = FONTE_DIGITOS[digito][dy][dx];
            }
        }
    }
}   