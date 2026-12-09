#include "ean8.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Verifica se um arquivo já existe no disco tentando abri-lo para leitura */
static bool arquivo_existe(const char *caminho)
{
    FILE *fp = fopen(caminho, "r");
    if (fp != NULL)
    {
        fclose(fp);
        return true;
    }
    return false;
}

/* Pergunta ao usuário se deseja sobrescrever o arquivo existente */
static bool confirmar_sobrescrita(const char *caminho)
{
    char resposta[32];
    printf("O arquivo '%s' ja existe. Deseja sobrescreve-lo? (sim/nao): ", caminho);
    if (fgets(resposta, sizeof(resposta), stdin) == NULL)
    {
        return false;
    }

    /* Converte a resposta para minúsculas e remove quebra de linha */
    for (size_t i = 0; resposta[i] != '\0'; i++)
    {
        if (resposta[i] == '\n' || resposta[i] == '\r')
        {
            resposta[i] = '\0';
            break;
        }
        resposta[i] = (char)tolower((unsigned char)resposta[i]);
    }

    return (strcmp(resposta, "sim") == 0 || strcmp(resposta, "s") == 0);
}

int main(int argc, char *argv[])
{
    /* 1. Verifica se o argumento obrigatório (identificador) foi informado */
    if (argc < 2)
    {
        fprintf(stderr,
                "Uso: %s <identificador_8_digitos> [espacamento] [pixels_por_area] [altura] [arquivo.pbm]\n",
                argv[0]);
        return 1;
    }

    const char *identificador = argv[1];

    /* 2. Valida o identificador e exibe a mensagem exata para cada tipo de falha */
    int status_validacao = validar_identificador_ean8(identificador);
    if (status_validacao == 1)
    {
        fprintf(stderr, "Erro: identificador contem valores nao numericos.\n");
        return 1;
    }
    else if (status_validacao == 2)
    {
        fprintf(stderr, "Erro: identificador nao possui 8 digitos.\n");
        return 1;
    }
    else if (status_validacao == 3)
    {
        fprintf(stderr, "Erro: o digito verificador do identificador e invalido.\n");
        return 1;
    }

    /* 3. Define valores padrão caso os argumentos opcionais não sejam informados */
    int espacamento = (argc >= 3) ? atoi(argv[2]) : 4;
    int largura_area = (argc >= 4) ? atoi(argv[3]) : 3;
    int altura_barras = (argc >= 5) ? atoi(argv[4]) : 50;
    const char *arquivo_saida = (argc >= 6) ? argv[5] : "codigo.pbm";

    if (espacamento < 0 || largura_area <= 0 || altura_barras <= 0)
    {
        fprintf(stderr, "Erro: parametros de dimensao invalidos.\n");
        return 1;
    }

    /* 4. Se o arquivo de saída já existir, pergunta se pode sobrescrever */
    if (arquivo_existe(arquivo_saida))
    {
        if (!confirmar_sobrescrita(arquivo_saida))
        {
            fprintf(stderr, "arquivo resultante ja existe\n");
            return 1;
        }
    }

    /* 5. Gera a sequência lógica das 67 áreas ('0' e '1') */
    char areas[TOTAL_AREAS + 1];
    montar_sequencia_areas(identificador, areas);

    /* 6. Calcula as dimensões totais da imagem PBM.
     * Quando largura_area >= 2, reservamos 9 pixels extras abaixo das barras
     * (2 px de folga + 7 px de altura da fonte) para desenhar os 8 dígitos. */
    bool incluir_digitos = (largura_area >= 2);
    int altura_extra_digitos = incluir_digitos ? 9 : 0;

    int largura_imagem = TOTAL_AREAS * largura_area + 2 * espacamento;
    int altura_imagem = altura_barras + altura_extra_digitos + 2 * espacamento;

    /* 7. Aloca dinamicamente a imagem em memória */
    ImagemPBM *img = criar_imagem_pbm(largura_imagem, altura_imagem);
    if (img == NULL)
    {
        fprintf(stderr, "Erro: falha ao alocar memoria para a imagem.\n");
        return 1;
    }

    /* 8. Preenche as barras principais na matriz de pixels */
    for (int y = 0; y < altura_barras; y++)
    {
        int linha = espacamento + y;
        for (int a = 0; a < TOTAL_AREAS; a++)
        {
            if (areas[a] == '1')
            {
                int x_base = espacamento + a * largura_area;
                for (int p = 0; p < largura_area; p++)
                {
                    img->pixels[linha][x_base + p] = '1';
                }
            }
        }
    }

    /* 9. Recurso extra (+pontos): estende os marcadores (início, centro, fim)
     * e desenha os 8 dígitos legíveis abaixo do código de barras */
    if (incluir_digitos)
    {
        for (int y = 0; y < altura_extra_digitos; y++)
        {
            int linha = espacamento + altura_barras + y;
            for (int a = 0; a < TOTAL_AREAS; a++)
            {
                /* Marcadores ficam nas áreas 0..2, 31..35 e 64..66 */
                bool eh_marcador = (a < 3) || (a >= 31 && a <= 35) || (a >= 64);
                if (eh_marcador && areas[a] == '1')
                {
                    int x_base = espacamento + a * largura_area;
                    for (int p = 0; p < largura_area; p++)
                    {
                        img->pixels[linha][x_base + p] = '1';
                    }
                }
            }
        }

        int y_digitos = espacamento + altura_barras + 2;
        int largura_slot = 7 * largura_area; /* Cada dígito ocupa 7 áreas */

        /* Desenha os 4 primeiros dígitos (após as 3 áreas do marcador inicial) */
        for (int i = 0; i < 4; i++)
        {
            int x_slot = espacamento + (3 + i * 7) * largura_area;
            int x_centralizado = x_slot + (largura_slot - 5) / 2;
            desenhar_digito_bitmap(img, identificador[i] - '0', x_centralizado, y_digitos);
        }

        /* Desenha os 4 últimos dígitos (após marcador inicial + 28 + central 5 = 36 áreas) */
        for (int i = 0; i < 4; i++)
        {
            int x_slot = espacamento + (36 + i * 7) * largura_area;
            int x_centralizado = x_slot + (largura_slot - 5) / 2;
            desenhar_digito_bitmap(img, identificador[4 + i] - '0', x_centralizado, y_digitos);
        }
    }

    /* 10. Grava o arquivo PBM no disco e libera a memória alocada */
    if (!salvar_imagem_pbm(img, arquivo_saida))
    {
        fprintf(stderr, "Erro: nao foi possivel salvar o arquivo '%s'.\n", arquivo_saida);
        liberar_imagem_pbm(img);
        return 1;
    }

    liberar_imagem_pbm(img);
    printf("Imagem '%s' gerada com sucesso (%dx%d pixels).\n",
           arquivo_saida, largura_imagem, altura_imagem);
    return 0;
}   