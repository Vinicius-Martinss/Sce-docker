#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "db.h"

// Leitura de inteiro com validação (RNF01, RF10)
int lerInteiro(const char *mensagem, int *numero) {
    while (1) {
        printf("%s", mensagem);

        if (scanf("%d", numero) == 1) {
            int c = getchar();
            if (c == '\n' || c == EOF) {
                return *numero;
            }
        }

        int c;
        while ((c = getchar()) != '\n' && c != EOF);
        printf("Entrada invalida. Digite apenas numeros inteiros.\n");
    }
}

// Leitura de inteiro com validação de faixa
int lerInteiroComFaixa(const char *mensagem, int *numero, int min, int max) {
    while (1) {
        lerInteiro(mensagem, numero);
        if (*numero >= min && *numero <= max) {
            return *numero;
        }
        printf("Valor fora do intervalo permitido (%d a %d). Tente novamente.\n", min, max);
    }
}

// Leitura de ponto flutuante com validação (RNF01, RF10)
double lerFloat(const char *mensagem, double *numero) {
    while (1) {
        printf("%s", mensagem);

        if (scanf("%lf", numero) == 1) {
            int c = getchar();
            if (c == '\n' || c == EOF) {
                return *numero;
            }
        }

        int c;
        while ((c = getchar()) != '\n' && c != EOF);
        printf("Entrada invalida. Digite apenas numeros.\n");
    }
}

// Leitura de ponto flutuante com validação de faixa
double lerFloatComFaixa(const char *mensagem, double *numero, double min, double max) {
    while (1) {
        lerFloat(mensagem, numero);
        if (*numero >= min && *numero <= max) {
            return *numero;
        }
        printf("Valor fora do intervalo permitido (%.2f a %.2f). Tente novamente.\n", min, max);
    }
}

// Leitura de string com limite de caracteres e sem deixar caracteres soltos no buffer
void lerString(const char *mensagem, char *buffer, int minTam, int maxTam) {
    char temp[256];
    while (1) {
        printf("%s", mensagem);
        if (fgets(temp, sizeof(temp), stdin) != NULL) {
            temp[strcspn(temp, "\r\n")] = '\0';
            size_t len = strlen(temp);
            if (len >= (size_t)minTam && len <= (size_t)maxTam) {
                strncpy(buffer, temp, maxTam);
                buffer[maxTam] = '\0';
                return;
            }
            printf("Entrada invalida. O texto deve ter entre %d e %d caracteres (digitados: %d).\n",
                   minTam, maxTam, (int)len);
        } else {
            clearerr(stdin);
        }
    }
}

// Tela de Login com validação e tentativa contínua
int telaLogin(SessaoUsuario *sessao) {
    char usuario[100];
    char senha[100];

    printf("\n==================================================\n");
    printf("         SISTEMA DE ESTOQUE (SCE) - LOGIN         \n");
    printf("==================================================\n");
    printf("Digite '0' no usuario para cancelar e sair.\n\n");

    while (1) {
        printf("Usuario: ");
        if (fgets(usuario, sizeof(usuario), stdin) == NULL) {
            return 0;
        }
        usuario[strcspn(usuario, "\r\n")] = '\0';

        if (strcmp(usuario, "0") == 0) {
            printf("Operacao cancelada.\n");
            return 0;
        }

        if (strlen(usuario) == 0) {
            printf("O nome de usuario nao pode ser vazio.\n\n");
            continue;
        }

        printf("Senha: ");
        if (fgets(senha, sizeof(senha), stdin) == NULL) {
            return 0;
        }
        senha[strcspn(senha, "\r\n")] = '\0';

        if (db_autenticar_usuario(usuario, senha, sessao)) {
            printf("\n[SUCESSO] Bem-vindo(a), %s! (Perfil: %s)\n",
                   sessao->usuario,
                   sessao->perfil == PERFIL_ADMIN ? "Administrador" : "Operador");
            return 1;
        } else {
            printf("\n[ERRO] Usuario ou senha incorretos. Tente novamente.\n\n");
        }
    }
}

// Cadastrar Produto (RF01, RF05, RF09)
void cadastrarProduto(const SessaoUsuario *sessao) {
    int codigo;
    char nome[51];
    int quantidade;
    double preco;
    char fornecedor[21];

    lerInteiroComFaixa("Codigo: ", &codigo, 1, 2147483647);

    // Verificação de código duplicado no SQLite (RF09)
    if (db_codigo_existe(codigo)) {
        printf("\nEste Codigo(%d) ja esta ligado a um produto. Cancelando cadastro...\n", codigo);
        return;
    }

    lerString("Nome (1 a 50 caracteres): ", nome, 1, 50);
    lerInteiroComFaixa("Quantidade (0 a 65535): ", &quantidade, 0, 65535);
    lerFloatComFaixa("Preco (0.00 a 999999.99): ", &preco, 0.0, 999999.99);
    lerString("Fornecedor (1 a 20 caracteres): ", fornecedor, 1, 20);

    if (db_inserir_produto(codigo, nome, quantidade, preco, fornecedor)) {
        db_inserir_log("CADASTRO", codigo, nome, quantidade, preco, fornecedor, sessao->usuario);
        printf("Produto Cadastrado.\n");
    } else {
        printf("Erro ao salvar produto no banco de dados.\n");
    }
}

// Procurar Produto pelo código (RF06)
void procurarProduto(void) {
    int codigo;
    lerInteiro("Digite o codigo do produto que busca: ", &codigo);

    char nome[51];
    int quantidade;
    double preco;
    char fornecedor[21];

    if (db_buscar_produto(codigo, nome, &quantidade, &preco, fornecedor)) {
        printf("\n--- PRODUTO ENCONTRADO ---\n");
        printf("Codigo: %d\nNome: %s\nQuantidade: %d\nPreco: R$ %.2f\nFornecedor: %s\n",
               codigo, nome, quantidade, preco, fornecedor);
    } else {
        printf("Produto com codigo %d nao encontrado.\n", codigo);
    }
}

// Atualizar informações do Produto (RF07)
void atualizarProduto(void) {
    int codigo, campo;
    char entrada[100];
    int atualizado = 0;

    lerInteiro("Digite o codigo do produto que deseja atualizar: ", &codigo);

    char nomeAtual[51];
    int qtdAtual;
    double precoAtual;
    char fornecedorAtual[21];

    if (!db_buscar_produto(codigo, nomeAtual, &qtdAtual, &precoAtual, fornecedorAtual)) {
        printf("\nProduto nao encontrado.\n");
        return;
    }

    printf("Escolha qual campo deseja atualizar: \n");
    printf("1 - Nome\n");
    printf("2 - Quantidade\n");
    printf("3 - Preco\n");
    printf("4 - Fornecedor\n");
    lerInteiro("Opcao: ", &campo);

    if (campo > 4 || campo < 1) {
        printf("\nEste campo nao existe.\n");
        return;
    }

    printf("\n--- ATUALIZAR PRODUTO ---\n");
    printf("Pressione Enter para manter o valor atual.\n\n");

    switch (campo) {
    case 1:
        // Nome (1 a 50 caracteres)
        printf("Nome atual: %s\n", nomeAtual);
        printf("Novo nome (1 a 50 caracteres): ");
        if (fgets(entrada, sizeof(entrada), stdin) != NULL && entrada[0] != '\n') {
            entrada[strcspn(entrada, "\r\n")] = '\0';
            size_t len = strlen(entrada);
            if (len >= 1 && len <= 50) {
                if (db_atualizar_campo(codigo, 1, entrada, 0, 0.0, NULL)) {
                    atualizado = 1;
                } else {
                    printf("Erro ao atualizar nome no banco de dados.\n");
                }
            } else {
                printf("Nome invalido. Deve possuir de 1 a 50 caracteres. Valor anterior mantido.\n");
            }
        }
        break;

    case 2:
        // Quantidade (0 a 65535)
        printf("\nQuantidade atual: %d\n", qtdAtual);
        printf("Nova quantidade (0 a 65535): ");
        if (fgets(entrada, sizeof(entrada), stdin) != NULL && entrada[0] != '\n') {
            char *fim;
            long valor = strtol(entrada, &fim, 10);

            if (fim != entrada && strspn(fim, " \t\r\n") == strlen(fim)
                && valor >= 0 && valor <= 65535) {
                int novaQuantidade = (int)valor;
                if (db_atualizar_campo(codigo, 2, NULL, novaQuantidade, 0.0, NULL)) {
                    atualizado = 1;
                } else {
                    printf("Erro ao atualizar quantidade no banco de dados.\n");
                }
            } else {
                printf("Quantidade invalida. Deve estar entre 0 e 65535. Valor anterior mantido.\n");
            }
        }
        break;

    case 3:
        // Preço (0.00 a 999999.99)
        printf("\nPreco atual: R$ %.2f\n", precoAtual);
        printf("Novo preco (0.00 a 999999.99): ");
        if (fgets(entrada, sizeof(entrada), stdin) != NULL && entrada[0] != '\n') {
            char *fim;
            double novoPreco = strtod(entrada, &fim);

            if (fim != entrada && strspn(fim, " \t\r\n") == strlen(fim)
                && novoPreco >= 0.0 && novoPreco <= 999999.99) {
                if (db_atualizar_campo(codigo, 3, NULL, 0, novoPreco, NULL)) {
                    atualizado = 1;
                } else {
                    printf("Erro ao atualizar preco no banco de dados.\n");
                }
            } else {
                printf("Preco invalido. Deve estar entre 0.00 e 999999.99. Valor anterior mantido.\n");
            }
        }
        break;

    case 4:
        // Fornecedor (1 a 20 caracteres)
        printf("\nFornecedor atual: %s\n", fornecedorAtual);
        printf("Novo fornecedor (1 a 20 caracteres): ");
        if (fgets(entrada, sizeof(entrada), stdin) != NULL && entrada[0] != '\n') {
            entrada[strcspn(entrada, "\r\n")] = '\0';
            size_t len = strlen(entrada);
            if (len >= 1 && len <= 20) {
                if (db_atualizar_campo(codigo, 4, NULL, 0, 0.0, entrada)) {
                    atualizado = 1;
                } else {
                    printf("Erro ao atualizar fornecedor no banco de dados.\n");
                }
            } else {
                printf("Fornecedor invalido. Deve possuir de 1 a 20 caracteres. Valor anterior mantido.\n");
            }
        }
        break;

    default:
        break;
    }

    if (atualizado == 1) {
        printf("\nProduto atualizado com sucesso!\n");
    }
}

// Deletar Produto com confirmação (RF08)
void deletarProduto(const SessaoUsuario *sessao) {
    int codigo;
    lerInteiro("Digite o codigo do produto que deseja excluir: ", &codigo);

    char nome[51];
    int qtd;
    double preco;
    char fornecedor[21];

    if (!db_buscar_produto(codigo, nome, &qtd, &preco, fornecedor)) {
        printf("Produto nao encontrado.\n");
        return;
    }

    char resposta;
    printf("Deseja realmente excluir esse item ( %s ) ?(s/n): ", nome);
    scanf(" %c", &resposta);
    if (resposta != 's' && resposta != 'S') {
        printf("Exclusao cancelada.\n");
        return;
    }

    if (db_deletar_produto(codigo)) {
        db_inserir_log("EXCLUSAO", codigo, nome, qtd, preco, fornecedor, sessao->usuario);
        printf("Produto removido com sucesso!\n");
    } else {
        printf("Erro ao remover produto do banco.\n");
    }
}

// Listar todos os produtos (RF02)
void listarProduto(void) {
    db_listar_produtos();
}

static void filtrarRelatorio(void) {
    const char *nomes_campos[DB_MAX_FILTROS_LOG + 1] = {
        NULL, "ID", "Data/Hora", "Acao", "Codigo",
        "Produto", "Quantidade", "Preco", "Fornecedor", "Usuario"
    };
    FiltroLog filtros[DB_MAX_FILTROS_LOG];
    int selecionados[DB_MAX_FILTROS_LOG + 1] = {0};
    int quantidade_filtros = 0;

    while (quantidade_filtros < DB_MAX_FILTROS_LOG) {
        int opcao;
        printf("\n--- FILTROS DO RELATORIO ---\n");
        for (int campo = 1; campo <= DB_MAX_FILTROS_LOG; campo++) {
            printf("%d - %s%s\n", campo, nomes_campos[campo],
                   selecionados[campo] ? " [selecionado]" : "");
        }
        printf("10 - Pesquisar com os filtros informados\n");
        printf("0 - Voltar ao relatorio\n");
        opcao = lerInteiroComFaixa("Opcao: ", &opcao, 0, 10);

        if (opcao == 0) return;
        if (opcao == 10) {
            if (quantidade_filtros == 0) {
                printf("Selecione ao menos um campo para filtrar.\n");
                continue;
            }
            db_filtrar_log(filtros, quantidade_filtros);
            return;
        }
        if (selecionados[opcao]) {
            printf("Esse campo ja foi selecionado.\n");
            continue;
        }

        filtros[quantidade_filtros].campo = (CampoFiltroLog)opcao;
        lerString("Valor para o campo: ",
                  filtros[quantidade_filtros].valor, 1, DB_TAM_FILTRO_LOG - 1);
        selecionados[opcao] = 1;
        quantidade_filtros++;
    }

    db_filtrar_log(filtros, quantidade_filtros);
}

void relatorioProdutos(void) {
    int opcao;
    do {
        printf("\n========== RELATORIO DE ENTRADAS E EXCLUSOES ==========\n");
        printf("1 - Exibir todos os registros\n");
        printf("2 - Filtrar registros\n");
        printf("0 - Voltar\n");
        opcao = lerInteiroComFaixa("Opcao: ", &opcao, 0, 2);

        if (opcao == 1) {
            db_listar_log();
        } else if (opcao == 2) {
            filtrarRelatorio();
        }
    } while (opcao != 0);
}

// Menu principal numérico com informação do usuário logado (RNF01, RNF02)
int menu(const SessaoUsuario *sessao) {
    int opcao;
    printf("\n=== ESTOQUE - PROTOTIPO V3 (SQLite) ===\n");
    printf("Usuario: %s | Perfil: %s\n",
           sessao->usuario,
           sessao->perfil == PERFIL_ADMIN ? "Administrador (Acesso Total)" : "Operador (Sem Exclusao)");
    printf("1 - Cadastrar Produto\n");
    printf("2 - Listar Produtos\n");
    printf("3 - Procurar Produto\n");
    printf("4 - Atualizar Produto\n");
    printf("5 - Deletar Produto\n");
    if (sessao->perfil == PERFIL_ADMIN) {
        printf("6 - Relatorio de Entradas e Exclusoes\n");
    }
    printf("0 - Sair\n");
    opcao = lerInteiro("Opcao: ", &opcao);
    return opcao;
}

int main(void) {
    const char *caminho_db = getenv("DB_PATH");
    if (caminho_db == NULL || caminho_db[0] == '\0') {
        caminho_db = "estoque.db";
    }

    if (!db_inicializar(caminho_db)) {
        fprintf(stderr, "Erro ao inicializar o banco de dados '%s'.\n", caminho_db);
        return 1;
    }

    // Tela de Login obrigatória antes de acessar o sistema
    SessaoUsuario sessao;
    if (!telaLogin(&sessao)) {
        db_fechar();
        return 0;
    }

    int escolha;
    do {
        escolha = menu(&sessao);
        if (escolha == 1) {
            cadastrarProduto(&sessao);
        } else if (escolha == 2) {
            listarProduto();
        } else if (escolha == 3) {
            procurarProduto();
        } else if (escolha == 4) {
            atualizarProduto();
        } else if (escolha == 5) {
            if (sessao.perfil != PERFIL_ADMIN) {
                printf("\n[ACESSO NEGADO] Operadores nao possuem permissao para remover produtos.\n");
            } else {
                deletarProduto(&sessao);
            }
        } else if (escolha == 6) {
            if (sessao.perfil != PERFIL_ADMIN) {
                printf("\nACESSO NEGADO! Apenas o Administrador pode acessar o relatorio.\n");
            } else {
                relatorioProdutos();
            }
        } else if (escolha == 0) {
            printf("Tchau, %s.\n", sessao.usuario);
        } else {
            printf("Esta escolha nao existe. Tente novamente.\n");
        }
    } while (escolha != 0);

    // Fechamento da conexão do banco
    db_fechar();
    return 0;
}
