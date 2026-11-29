#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sqlite3.h"
#include "db.h"

static sqlite3 *g_db = NULL;

// Protótipo antecipado para uso em db_inicializar
static void inicializar_tabela_log(void);

static void verificar_e_migrar_schema_produtos(void) {
    if (!g_db) return;

    // Verifica a definicao atual da tabela produtos
    const char *sql_check = "SELECT sql FROM sqlite_master WHERE type='table' AND name='produtos';";
    sqlite3_stmt *stmt = NULL;
    char *sql_definicao = NULL;

    if (sqlite3_prepare_v2(g_db, sql_check, -1, &stmt, NULL) == SQLITE_OK) {
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            const unsigned char *texto = sqlite3_column_text(stmt, 0);
            if (texto) {
                sql_definicao = (char *)malloc(strlen((const char *)texto) + 1);
                if (sql_definicao) {
                    strcpy(sql_definicao, (const char *)texto);
                }
            }
        }
        sqlite3_finalize(stmt);
    }

    if (sql_definicao != NULL) {
        // Se a definicao antiga nao contem '65535', migra para o novo schema com as novas constraints
        if (strstr(sql_definicao, "65535") == NULL) {
            const char *sql_migracao = 
                "BEGIN TRANSACTION;"
                "CREATE TABLE IF NOT EXISTS produtos_migracao ("
                "   codigo INTEGER PRIMARY KEY,"
                "   nome TEXT NOT NULL CHECK(length(nome) >= 1 AND length(nome) <= 50),"
                "   quantidade INTEGER NOT NULL CHECK(quantidade >= 0 AND quantidade <= 65535),"
                "   preco REAL NOT NULL CHECK(preco >= 0.0 AND preco <= 999999.99)"
                ");"
                "INSERT OR IGNORE INTO produtos_migracao SELECT * FROM produtos "
                "WHERE length(nome) >= 1 AND length(nome) <= 50 AND quantidade >= 0 AND quantidade <= 65535 AND preco >= 0.0 AND preco <= 999999.99;"
                "DROP TABLE produtos;"
                "ALTER TABLE produtos_migracao RENAME TO produtos;"
                "COMMIT;";
            char *errmsg = NULL;
            sqlite3_exec(g_db, sql_migracao, NULL, NULL, &errmsg);
            if (errmsg) {
                sqlite3_free(errmsg);
            }
        }
        free(sql_definicao);
    }
}

static void inicializar_usuarios_padrao(void) {
    if (!g_db) return;

    const char *sql_tabela = 
        "CREATE TABLE IF NOT EXISTS usuarios ("
        "   id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "   usuario TEXT NOT NULL UNIQUE,"
        "   senha TEXT NOT NULL,"
        "   perfil TEXT NOT NULL CHECK(perfil IN ('admin', 'operador'))"
        ");";

    char *mensagem_erro = NULL;
    int rc = sqlite3_exec(g_db, sql_tabela, NULL, NULL, &mensagem_erro);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "Erro ao criar tabela 'usuarios': %s\n", mensagem_erro);
        sqlite3_free(mensagem_erro);
        return;
    }

    // Se tabela estiver vazia, insere usuários padrão
    const char *sql_count = "SELECT COUNT(*) FROM usuarios;";
    sqlite3_stmt *stmt = NULL;
    int total = 0;

    if (sqlite3_prepare_v2(g_db, sql_count, -1, &stmt, NULL) == SQLITE_OK) {
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            total = sqlite3_column_int(stmt, 0);
        }
        sqlite3_finalize(stmt);
    }

    if (total == 0) {
        const char *sql_seed = 
            "INSERT INTO usuarios (usuario, senha, perfil) VALUES "
            "('admin', 'admin123', 'admin'), "
            "('operador', 'operador123', 'operador');";
        sqlite3_exec(g_db, sql_seed, NULL, NULL, NULL);
    }
}

int db_inicializar(const char *caminho_banco) {
    if (g_db != NULL) {
        return 1; // Já aberto
    }

    int rc = sqlite3_open(caminho_banco, &g_db);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "Erro ao abrir o banco de dados SQLite: %s\n", sqlite3_errmsg(g_db));
        g_db = NULL;
        return 0;
    }

    // Criação da tabela de produtos com constraints de integridade atualizadas
    const char *sql_tabela = 
        "CREATE TABLE IF NOT EXISTS produtos ("
        "   codigo INTEGER PRIMARY KEY,"
        "   nome TEXT NOT NULL CHECK(length(nome) >= 1 AND length(nome) <= 50),"
        "   quantidade INTEGER NOT NULL CHECK(quantidade >= 0 AND quantidade <= 65535),"
        "   preco REAL NOT NULL CHECK(preco >= 0.0 AND preco <= 999999.99)"
        ");";

    char *mensagem_erro = NULL;
    rc = sqlite3_exec(g_db, sql_tabela, NULL, NULL, &mensagem_erro);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "Erro ao criar tabela 'produtos': %s\n", mensagem_erro);
        sqlite3_free(mensagem_erro);
        sqlite3_close(g_db);
        g_db = NULL;
        return 0;
    }

    verificar_e_migrar_schema_produtos();
    inicializar_usuarios_padrao();
    inicializar_tabela_log();
    return 1;
}

int db_autenticar_usuario(const char *usuario, const char *senha, SessaoUsuario *sessao_out) {
    if (sessao_out != NULL) {
        memset(sessao_out, 0, sizeof(SessaoUsuario));
        sessao_out->perfil = PERFIL_NENHUM;
    }

    if (!g_db || !usuario || !senha || !sessao_out) {
        return 0;
    }

    if (strlen(usuario) == 0 || strlen(senha) == 0) {
        return 0;
    }

    const char *sql = "SELECT usuario, perfil FROM usuarios WHERE usuario = ? AND senha = ? LIMIT 1;";
    sqlite3_stmt *stmt = NULL;
    int autenticado = 0;

    if (sqlite3_prepare_v2(g_db, sql, -1, &stmt, NULL) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, usuario, -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 2, senha, -1, SQLITE_TRANSIENT);

        if (sqlite3_step(stmt) == SQLITE_ROW) {
            const unsigned char *usr = sqlite3_column_text(stmt, 0);
            const unsigned char *prf = sqlite3_column_text(stmt, 1);

            if (usr != NULL) {
                strncpy(sessao_out->usuario, (const char *)usr, 50);
                sessao_out->usuario[50] = '\0';
            }

            if (prf != NULL) {
                if (strcmp((const char *)prf, "admin") == 0) {
                    sessao_out->perfil = PERFIL_ADMIN;
                } else if (strcmp((const char *)prf, "operador") == 0) {
                    sessao_out->perfil = PERFIL_OPERADOR;
                } else {
                    sessao_out->perfil = PERFIL_NENHUM;
                }
            }

            if (sessao_out->perfil != PERFIL_NENHUM) {
                autenticado = 1;
            }
        }
        sqlite3_finalize(stmt);
    }

    return autenticado;
}

void db_fechar(void) {
    if (g_db != NULL) {
        sqlite3_close(g_db);
        g_db = NULL;
    }
}

int db_codigo_existe(int codigo) {
    if (!g_db) return 0;

    const char *sql = "SELECT 1 FROM produtos WHERE codigo = ? LIMIT 1;";
    sqlite3_stmt *stmt = NULL;
    int existe = 0;

    if (sqlite3_prepare_v2(g_db, sql, -1, &stmt, NULL) == SQLITE_OK) {
        sqlite3_bind_int(stmt, 1, codigo);
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            existe = 1;
        }
        sqlite3_finalize(stmt);
    }
    return existe;
}

int db_inserir_produto(int codigo, const char *nome, int quantidade, double preco) {
    if (!g_db) return 0;
    if (nome == NULL) return 0;

    size_t len_nome = strlen(nome);
    if (len_nome < 1 || len_nome > 50) return 0;
    if (quantidade < 0 || quantidade > 65535) return 0;
    if (preco < 0.0f || preco > 999999.99f) return 0;

    const char *sql = "INSERT INTO produtos (codigo, nome, quantidade, preco) VALUES (?, ?, ?, ?);";
    sqlite3_stmt *stmt = NULL;
    int sucesso = 0;

    if (sqlite3_prepare_v2(g_db, sql, -1, &stmt, NULL) == SQLITE_OK) {
        sqlite3_bind_int(stmt, 1, codigo);
        sqlite3_bind_text(stmt, 2, nome, -1, SQLITE_TRANSIENT);
        sqlite3_bind_int(stmt, 3, quantidade);
        sqlite3_bind_double(stmt, 4, (double)preco);

        if (sqlite3_step(stmt) == SQLITE_DONE) {
            sucesso = 1;
        }
        sqlite3_finalize(stmt);
    }

    return sucesso;
}

int db_buscar_produto(int codigo, char *nome_out, int *quantidade_out, double *preco_out) {
    if (!g_db) return 0;

    const char *sql = "SELECT nome, quantidade, preco FROM produtos WHERE codigo = ?;";
    sqlite3_stmt *stmt = NULL;
    int encontrado = 0;

    if (sqlite3_prepare_v2(g_db, sql, -1, &stmt, NULL) == SQLITE_OK) {
        sqlite3_bind_int(stmt, 1, codigo);
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            const unsigned char *texto = sqlite3_column_text(stmt, 0);
            if (nome_out != NULL && texto != NULL) {
                strncpy(nome_out, (const char *)texto, 50);
                nome_out[50] = '\0';
            }
            if (quantidade_out != NULL) {
                *quantidade_out = sqlite3_column_int(stmt, 1);
            }
            if (preco_out != NULL) {
                *preco_out = (float)sqlite3_column_double(stmt, 2);
            }
            encontrado = 1;
        }
        sqlite3_finalize(stmt);
    }

    return encontrado;
}

int db_atualizar_campo(int codigo, int campo, const char *novo_nome, int nova_qtd, double novo_preco) {
    if (!g_db) return 0;

    sqlite3_stmt *stmt = NULL;
    int sucesso = 0;

    if (campo == 1) { // Nome
        if (novo_nome == NULL) return 0;
        size_t len = strlen(novo_nome);
        if (len < 1 || len > 50) return 0;

        const char *sql = "UPDATE produtos SET nome = ? WHERE codigo = ?;";
        if (sqlite3_prepare_v2(g_db, sql, -1, &stmt, NULL) == SQLITE_OK) {
            sqlite3_bind_text(stmt, 1, novo_nome, -1, SQLITE_TRANSIENT);
            sqlite3_bind_int(stmt, 2, codigo);
            if (sqlite3_step(stmt) == SQLITE_DONE && sqlite3_changes(g_db) > 0) {
                sucesso = 1;
            }
            sqlite3_finalize(stmt);
        }
    } else if (campo == 2) { // Quantidade
        if (nova_qtd < 0 || nova_qtd > 65535) return 0;

        const char *sql = "UPDATE produtos SET quantidade = ? WHERE codigo = ?;";
        if (sqlite3_prepare_v2(g_db, sql, -1, &stmt, NULL) == SQLITE_OK) {
            sqlite3_bind_int(stmt, 1, nova_qtd);
            sqlite3_bind_int(stmt, 2, codigo);
            if (sqlite3_step(stmt) == SQLITE_DONE && sqlite3_changes(g_db) > 0) {
                sucesso = 1;
            }
            sqlite3_finalize(stmt);
        }
    } else if (campo == 3) { // Preço
        if (novo_preco < 0.0f || novo_preco > 999999.99f) return 0;

        const char *sql = "UPDATE produtos SET preco = ? WHERE codigo = ?;";
        if (sqlite3_prepare_v2(g_db, sql, -1, &stmt, NULL) == SQLITE_OK) {
            sqlite3_bind_double(stmt, 1, (double)novo_preco);
            sqlite3_bind_int(stmt, 2, codigo);
            if (sqlite3_step(stmt) == SQLITE_DONE && sqlite3_changes(g_db) > 0) {
                sucesso = 1;
            }
            sqlite3_finalize(stmt);
        }
    }

    return sucesso;
}

int db_deletar_produto(int codigo) {
    if (!g_db) return 0;

    const char *sql = "DELETE FROM produtos WHERE codigo = ?;";
    sqlite3_stmt *stmt = NULL;
    int removido = 0;

    if (sqlite3_prepare_v2(g_db, sql, -1, &stmt, NULL) == SQLITE_OK) {
        sqlite3_bind_int(stmt, 1, codigo);
        if (sqlite3_step(stmt) == SQLITE_DONE && sqlite3_changes(g_db) > 0) {
            removido = 1;
        }
        sqlite3_finalize(stmt);
    }

    return removido;
}

int db_listar_produtos(void) {
    if (!g_db) {
        printf("\nErro: Banco de dados nao inicializado.\n");
        return 0;
    }

    // Primeiro, conta quantos produtos existem
    const char *sql_count = "SELECT COUNT(*) FROM produtos;";
    sqlite3_stmt *stmt_count = NULL;
    int total = 0;

    if (sqlite3_prepare_v2(g_db, sql_count, -1, &stmt_count, NULL) == SQLITE_OK) {
        if (sqlite3_step(stmt_count) == SQLITE_ROW) {
            total = sqlite3_column_int(stmt_count, 0);
        }
        sqlite3_finalize(stmt_count);
    }

    if (total == 0) {
        printf("\nNao ha nenhum produto cadastrado.\n");
        return 0;
    }

    // Carrega em um buffer dinâmico para calcular larguras das colunas exatamente como no original
    ProdutoDB *lista = (ProdutoDB *)malloc(sizeof(ProdutoDB) * total);
    if (!lista) {
        fprintf(stderr, "Erro de memoria ao listar produtos.\n");
        return 0;
    }

    const char *sql_select = "SELECT codigo, nome, quantidade, preco FROM produtos ORDER BY codigo ASC;";
    sqlite3_stmt *stmt = NULL;
    int count = 0;

    int larguraCodigo = (int)strlen("Codigo");
    int larguraNome = (int)strlen("Nome");
    int larguraQtd = (int)strlen("Qtd");
    int larguraPreco = (int)strlen("Preco");

    char codigoTexto[20];
    char qtdTexto[20];
    char precoTexto[30];

    if (sqlite3_prepare_v2(g_db, sql_select, -1, &stmt, NULL) == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW && count < total) {
            lista[count].codigo = sqlite3_column_int(stmt, 0);
            const unsigned char *nome_col = sqlite3_column_text(stmt, 1);
            strncpy(lista[count].nome, nome_col ? (const char *)nome_col : "", 50);
            lista[count].nome[50] = '\0';
            lista[count].quantidade = sqlite3_column_int(stmt, 2);
            lista[count].preco = (float)sqlite3_column_double(stmt, 3);

            snprintf(codigoTexto, sizeof(codigoTexto), "%d", lista[count].codigo);
            snprintf(qtdTexto, sizeof(qtdTexto), "%d", lista[count].quantidade);
            snprintf(precoTexto, sizeof(precoTexto), "%.2f", lista[count].preco);

            int tam = (int)strlen(codigoTexto);
            if (tam > larguraCodigo) larguraCodigo = tam;

            tam = (int)strlen(lista[count].nome);
            if (tam > larguraNome) larguraNome = tam;

            tam = (int)strlen(qtdTexto);
            if (tam > larguraQtd) larguraQtd = tam;

            tam = (int)strlen(precoTexto);
            if (tam > larguraPreco) larguraPreco = tam;

            count++;
        }
        sqlite3_finalize(stmt);
    }

    // Imprime cabeçalho
    printf("\n%-*s  %-*s  %*s  %*s\n", larguraCodigo, "Codigo", larguraNome, "Nome", larguraQtd, "Qtd", larguraPreco, "Preco");
    int larguraTotal = larguraCodigo + larguraNome + larguraQtd + larguraPreco + 6;
    for (int i = 0; i < larguraTotal; i++) printf("-");
    printf("\n");

    // Imprime cada linha
    for (int i = 0; i < count; i++) {
        printf("%-*d  %-*s  %*d  %*.2f\n", 
               larguraCodigo, lista[i].codigo, 
               larguraNome, lista[i].nome, 
               larguraQtd, lista[i].quantidade, 
               larguraPreco, lista[i].preco);
    }

    free(lista);
    return count;
}

static void inicializar_tabela_log(void) {
    if (!g_db) return;

    const char *sql_log =
        "CREATE TABLE IF NOT EXISTS log_produtos ("
        "   id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "   acao TEXT NOT NULL CHECK(acao IN ('CADASTRO', 'EXCLUSAO')),"
        "   codigo_produto INTEGER NOT NULL,"
        "   nome_produto TEXT NOT NULL,"
        "   quantidade INTEGER NOT NULL,"
        "   preco REAL NOT NULL,"
        "   usuario TEXT NOT NULL,"
        "   data_hora TEXT NOT NULL DEFAULT (strftime('%d/%m/%Y %H:%M:%S', 'now', 'localtime'))"
        ");";

    char *erro = NULL;
    if (sqlite3_exec(g_db, sql_log, NULL, NULL, &erro) != SQLITE_OK) {
        fprintf(stderr, "Erro ao criar tabela 'log_produtos': %s\n", erro);
        sqlite3_free(erro);
    }
}

int db_inserir_log(const char *acao, int codigo_produto, const char *nome_produto,
                   int quantidade, double preco, const char *usuario) {
    if (!g_db || !acao || !nome_produto || !usuario) return 0;

    const char *sql =
        "INSERT INTO log_produtos (acao, codigo_produto, nome_produto, quantidade, preco, usuario) "
        "VALUES (?, ?, ?, ?, ?, ?);";

    sqlite3_stmt *stmt = NULL;
    int sucesso = 0;

    if (sqlite3_prepare_v2(g_db, sql, -1, &stmt, NULL) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, acao, -1, SQLITE_TRANSIENT);
        sqlite3_bind_int(stmt, 2, codigo_produto);
        sqlite3_bind_text(stmt, 3, nome_produto, -1, SQLITE_TRANSIENT);
        sqlite3_bind_int(stmt, 4, quantidade);
        sqlite3_bind_double(stmt, 5, preco);
        sqlite3_bind_text(stmt, 6, usuario, -1, SQLITE_TRANSIENT);

        if (sqlite3_step(stmt) == SQLITE_DONE) {
            sucesso = 1;
        }
        sqlite3_finalize(stmt);
    }
    return sucesso;
}

int db_listar_log(void) {
    if (!g_db) {
        printf("\nErro: Banco de dados nao inicializado.\n");
        return 0;
    }

    // Resumo de totais
    const char *sql_resumo = "SELECT acao, COUNT(*) FROM log_produtos GROUP BY acao;";
    sqlite3_stmt *stmt_resumo = NULL;
    int total_cadastros = 0;
    int total_exclusoes = 0;

    if (sqlite3_prepare_v2(g_db, sql_resumo, -1, &stmt_resumo, NULL) == SQLITE_OK) {
        while (sqlite3_step(stmt_resumo) == SQLITE_ROW) {
            const char *acao = (const char *)sqlite3_column_text(stmt_resumo, 0);
            int qtd = sqlite3_column_int(stmt_resumo, 1);
            if (acao && strcmp(acao, "CADASTRO") == 0) total_cadastros = qtd;
            else if (acao && strcmp(acao, "EXCLUSAO") == 0) total_exclusoes = qtd;
        }
        sqlite3_finalize(stmt_resumo);
    }

    printf("\n========== RELATORIO DE ENTRADAS E EXCLUSOES ==========\n");
    printf("Total de itens cadastrados : %d\n", total_cadastros);
    printf("Total de itens excluidos   : %d\n", total_exclusoes);

    // Historico detalhado
    const char *sql =
        "SELECT id, data_hora, acao, codigo_produto, nome_produto, quantidade, preco, usuario "
        "FROM log_produtos ORDER BY id DESC;";
    sqlite3_stmt *stmt = NULL;
    int count = 0;

    if (sqlite3_prepare_v2(g_db, sql, -1, &stmt, NULL) == SQLITE_OK) {
        printf("\n%-4s  %-19s  %-9s  %-6s  %-25s  %-5s  %-10s  %-12s\n",
               "ID", "Data/Hora", "Acao", "Codigo", "Produto", "Qtd", "Preco", "Usuario");
        printf("-----------------------------------------------------------------------------------------------\n");
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            int id        = sqlite3_column_int(stmt, 0);
            const char *data  = (const char *)sqlite3_column_text(stmt, 1);
            const char *acao  = (const char *)sqlite3_column_text(stmt, 2);
            int cod       = sqlite3_column_int(stmt, 3);
            const char *nome  = (const char *)sqlite3_column_text(stmt, 4);
            int qtd       = sqlite3_column_int(stmt, 5);
            double preco  = sqlite3_column_double(stmt, 6);
            const char *usr   = (const char *)sqlite3_column_text(stmt, 7);

            printf("%-4d  %-19s  %-9s  %-6d  %-25s  %-5d  R$%-8.2f  %-12s\n",
                   id, data ? data : "", acao ? acao : "", cod,
                   nome ? nome : "", qtd, preco, usr ? usr : "");
            count++;
        }
        sqlite3_finalize(stmt);
    }

    if (count == 0) {
        printf("Nenhuma movimentacao registrada ate o momento.\n");
    }
    return count;
}