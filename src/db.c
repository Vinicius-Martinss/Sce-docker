#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sqlite3.h"
#include "db.h"

static sqlite3 *g_db = NULL;
static void ajustar_larguras_tabela(int *larguras,
                                    const char *const *celulas,
                                    int quantidade_colunas) {
    for (int i = 0; i < quantidade_colunas; i++) {
        int tamanho = (int)strlen(celulas[i] ? celulas[i] : "");
        if (tamanho > larguras[i]) larguras[i] = tamanho;
    }
}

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
        int tem_65535 = (strstr(sql_definicao, "65535") != NULL);
        int tem_fornecedor = (strstr(sql_definicao, "fornecedor") != NULL);

        if (!tem_65535 || !tem_fornecedor) {
            const char *sql_migracao = NULL;

            if (!tem_fornecedor) {
                sql_migracao =
                    "BEGIN TRANSACTION;"
                    "CREATE TABLE IF NOT EXISTS produtos_migracao ("
                    "   codigo INTEGER PRIMARY KEY,"
                    "   nome TEXT NOT NULL CHECK(length(nome) >= 1 AND length(nome) <= 50),"
                    "   quantidade INTEGER NOT NULL CHECK(quantidade >= 0 AND quantidade <= 65535),"
                    "   preco REAL NOT NULL CHECK(preco >= 0.0 AND preco <= 999999.99),"
                    "   fornecedor TEXT NOT NULL CHECK(length(fornecedor) >= 1 AND length(fornecedor) <= 20)"
                    ");"
                    "INSERT OR IGNORE INTO produtos_migracao (codigo, nome, quantidade, preco, fornecedor) "
                    "SELECT codigo, nome, quantidade, preco, 'Nao informado' FROM produtos "
                    "WHERE length(nome) >= 1 AND length(nome) <= 50 "
                    "AND quantidade >= 0 AND quantidade <= 65535 "
                    "AND preco >= 0.0 AND preco <= 999999.99;"
                    "DROP TABLE produtos;"
                    "ALTER TABLE produtos_migracao RENAME TO produtos;"
                    "COMMIT;";
            } else {
                sql_migracao =
                    "BEGIN TRANSACTION;"
                    "CREATE TABLE IF NOT EXISTS produtos_migracao ("
                    "   codigo INTEGER PRIMARY KEY,"
                    "   nome TEXT NOT NULL CHECK(length(nome) >= 1 AND length(nome) <= 50),"
                    "   quantidade INTEGER NOT NULL CHECK(quantidade >= 0 AND quantidade <= 65535),"
                    "   preco REAL NOT NULL CHECK(preco >= 0.0 AND preco <= 999999.99),"
                    "   fornecedor TEXT NOT NULL CHECK(length(fornecedor) >= 1 AND length(fornecedor) <= 20)"
                    ");"
                    "INSERT OR IGNORE INTO produtos_migracao (codigo, nome, quantidade, preco, fornecedor) "
                    "SELECT codigo, nome, quantidade, preco, fornecedor FROM produtos "
                    "WHERE length(nome) >= 1 AND length(nome) <= 50 "
                    "AND quantidade >= 0 AND quantidade <= 65535 "
                    "AND preco >= 0.0 AND preco <= 999999.99 "
                    "AND length(fornecedor) >= 1 AND length(fornecedor) <= 20;"
                    "DROP TABLE produtos;"
                    "ALTER TABLE produtos_migracao RENAME TO produtos;"
                    "COMMIT;";
            }

            char *errmsg = NULL;
            sqlite3_exec(g_db, sql_migracao, NULL, NULL, &errmsg);
            if (errmsg) {
                fprintf(stderr, "Erro ao migrar tabela 'produtos': %s\n", errmsg);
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
        "   preco REAL NOT NULL CHECK(preco >= 0.0 AND preco <= 999999.99),"
        "   fornecedor TEXT NOT NULL CHECK(length(fornecedor) >= 1 AND length(fornecedor) <= 20)"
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

int db_inserir_produto(int codigo, const char *nome, int quantidade, double preco, const char *fornecedor) {
    if (!g_db) return 0;
    if (nome == NULL || fornecedor == NULL) return 0;

    size_t len_nome = strlen(nome);
    size_t len_fornecedor = strlen(fornecedor);

    if (len_nome < 1 || len_nome > 50) return 0;
    if (quantidade < 0 || quantidade > 65535) return 0;
    if (preco < 0.0 || preco > 999999.99) return 0;
    if (len_fornecedor < 1 || len_fornecedor > 20) return 0;

    const char *sql = "INSERT INTO produtos (codigo, nome, quantidade, preco, fornecedor) VALUES (?, ?, ?, ?, ?);";
    sqlite3_stmt *stmt = NULL;
    int sucesso = 0;

    if (sqlite3_prepare_v2(g_db, sql, -1, &stmt, NULL) == SQLITE_OK) {
        sqlite3_bind_int(stmt, 1, codigo);
        sqlite3_bind_text(stmt, 2, nome, -1, SQLITE_TRANSIENT);
        sqlite3_bind_int(stmt, 3, quantidade);
        sqlite3_bind_double(stmt, 4, preco);
        sqlite3_bind_text(stmt, 5, fornecedor, -1, SQLITE_TRANSIENT);

        if (sqlite3_step(stmt) == SQLITE_DONE) {
            sucesso = 1;
        }
        sqlite3_finalize(stmt);
    }

    return sucesso;
}

int db_buscar_produto(int codigo, char *nome_out, int *quantidade_out, double *preco_out, char *fornecedor_out) {
    if (!g_db) return 0;

    const char *sql = "SELECT nome, quantidade, preco, fornecedor FROM produtos WHERE codigo = ?;";
    sqlite3_stmt *stmt = NULL;
    int encontrado = 0;

    if (sqlite3_prepare_v2(g_db, sql, -1, &stmt, NULL) == SQLITE_OK) {
        sqlite3_bind_int(stmt, 1, codigo);
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            const unsigned char *texto = sqlite3_column_text(stmt, 0);
            if (nome_out != NULL) {
                strncpy(nome_out, texto ? (const char *)texto : "", 50);
                nome_out[50] = '\0';
            }
            if (quantidade_out != NULL) {
                *quantidade_out = sqlite3_column_int(stmt, 1);
            }
            if (preco_out != NULL) {
                *preco_out = sqlite3_column_double(stmt, 2);
            }
            const unsigned char *forn = sqlite3_column_text(stmt, 3);
            if (fornecedor_out != NULL) {
                strncpy(fornecedor_out, forn ? (const char *)forn : "", 20);
                fornecedor_out[20] = '\0';
            }
            encontrado = 1;
        }
        sqlite3_finalize(stmt);
    }

    return encontrado;
}

int db_atualizar_campo(int codigo, int campo, const char *novo_nome, int nova_qtd, double novo_preco, const char *novo_fornecedor) {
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
        if (novo_preco < 0.0 || novo_preco > 999999.99) return 0;

        const char *sql = "UPDATE produtos SET preco = ? WHERE codigo = ?;";
        if (sqlite3_prepare_v2(g_db, sql, -1, &stmt, NULL) == SQLITE_OK) {
            sqlite3_bind_double(stmt, 1, novo_preco);
            sqlite3_bind_int(stmt, 2, codigo);
            if (sqlite3_step(stmt) == SQLITE_DONE && sqlite3_changes(g_db) > 0) {
                sucesso = 1;
            }
            sqlite3_finalize(stmt);
        }
    } else if (campo == 4) { // Fornecedor
        if (novo_fornecedor == NULL) return 0;
        size_t len = strlen(novo_fornecedor);
        if (len < 1 || len > 20) return 0;

        const char *sql = "UPDATE produtos SET fornecedor = ? WHERE codigo = ?;";
        if (sqlite3_prepare_v2(g_db, sql, -1, &stmt, NULL) == SQLITE_OK) {
            sqlite3_bind_text(stmt, 1, novo_fornecedor, -1, SQLITE_TRANSIENT);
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

    // Carrega em um buffer dinâmico para calcular larguras das colunas
    ProdutoDB *lista = (ProdutoDB *)malloc(sizeof(ProdutoDB) * total);
    if (!lista) {
        fprintf(stderr, "Erro de memoria ao listar produtos.\n");
        return 0;
    }

    const char *sql_select = "SELECT codigo, nome, quantidade, preco, fornecedor FROM produtos ORDER BY codigo ASC;";
    sqlite3_stmt *stmt = NULL;
    int count = 0;

    int larguras[5] = {
        (int)strlen("Codigo"), (int)strlen("Nome"), (int)strlen("Qtd"),
        (int)strlen("Preco"), (int)strlen("Fornecedor")
    };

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
            lista[count].preco = sqlite3_column_double(stmt, 3);

            const unsigned char *forn_col = sqlite3_column_text(stmt, 4);
            strncpy(lista[count].fornecedor, forn_col ? (const char *)forn_col : "", 20);
            lista[count].fornecedor[20] = '\0';

            snprintf(codigoTexto, sizeof(codigoTexto), "%d", lista[count].codigo);
            snprintf(qtdTexto, sizeof(qtdTexto), "%d", lista[count].quantidade);
            snprintf(precoTexto, sizeof(precoTexto), "%.2f", lista[count].preco);

            const char *celulas[] = {
                codigoTexto, lista[count].nome, qtdTexto,
                precoTexto, lista[count].fornecedor
            };
            ajustar_larguras_tabela(larguras, celulas, 5);

            count++;
        }
        sqlite3_finalize(stmt);
    }

    // Imprime cabeçalho
    printf("\n%-*s  %-*s  %*s  %*s  %-*s\n",
           larguras[0], "Codigo",
           larguras[1], "Nome",
           larguras[2], "Qtd",
           larguras[3], "Preco",
           larguras[4], "Fornecedor");

    int larguraTotal = larguras[0] + larguras[1] + larguras[2] + larguras[3] + larguras[4] + 8;
    for (int i = 0; i < larguraTotal; i++) printf("-");
    printf("\n");

    // Imprime cada linha
    for (int i = 0; i < count; i++) {
        printf("%-*d  %-*s  %*d  %*.2f  %-*s\n",
               larguras[0], lista[i].codigo,
               larguras[1], lista[i].nome,
               larguras[2], lista[i].quantidade,
               larguras[3], lista[i].preco,
               larguras[4], lista[i].fornecedor);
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
        "   fornecedor TEXT NOT NULL DEFAULT 'Nao informado',"
        "   usuario TEXT NOT NULL,"
        "   data_hora TEXT NOT NULL DEFAULT (strftime('%d/%m/%Y %H:%M:%S', 'now', 'localtime'))"
        ");";

    char *erro = NULL;
    if (sqlite3_exec(g_db, sql_log, NULL, NULL, &erro) != SQLITE_OK) {
        fprintf(stderr, "Erro ao criar tabela 'log_produtos': %s\n", erro);
        sqlite3_free(erro);
        return;
    }

    /* Bancos criados antes do fornecedor no relatório recebem a nova coluna. */
    sqlite3_stmt *stmt = NULL;
    int tem_fornecedor = 0;
    if (sqlite3_prepare_v2(g_db, "PRAGMA table_info(log_produtos);", -1, &stmt, NULL) == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            const char *coluna = (const char *)sqlite3_column_text(stmt, 1);
            if (coluna != NULL && strcmp(coluna, "fornecedor") == 0) {
                tem_fornecedor = 1;
                break;
            }
        }
        sqlite3_finalize(stmt);
    }

    if (!tem_fornecedor && sqlite3_exec(
            g_db,
            "ALTER TABLE log_produtos ADD COLUMN fornecedor TEXT NOT NULL DEFAULT 'Nao informado';",
            NULL, NULL, &erro) != SQLITE_OK) {
        fprintf(stderr, "Erro ao adicionar fornecedor ao log: %s\n", erro);
        sqlite3_free(erro);
    }
}

int db_inserir_log(const char *acao, int codigo_produto, const char *nome_produto,
                   int quantidade, double preco, const char *fornecedor,
                   const char *usuario) {
    if (!g_db || !acao || !nome_produto || !fornecedor || !usuario) return 0;

    const char *sql =
        "INSERT INTO log_produtos (acao, codigo_produto, nome_produto, quantidade, preco, fornecedor, usuario) "
        "VALUES (?, ?, ?, ?, ?, ?, ?);";

    sqlite3_stmt *stmt = NULL;
    int sucesso = 0;

    if (sqlite3_prepare_v2(g_db, sql, -1, &stmt, NULL) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, acao, -1, SQLITE_TRANSIENT);
        sqlite3_bind_int(stmt, 2, codigo_produto);
        sqlite3_bind_text(stmt, 3, nome_produto, -1, SQLITE_TRANSIENT);
        sqlite3_bind_int(stmt, 4, quantidade);
        sqlite3_bind_double(stmt, 5, preco);
        sqlite3_bind_text(stmt, 6, fornecedor, -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 7, usuario, -1, SQLITE_TRANSIENT);

        if (sqlite3_step(stmt) == SQLITE_DONE) {
            sucesso = 1;
        }
        sqlite3_finalize(stmt);
    }
    return sucesso;
}

static const char *const colunas_filtro_log[] = {
    "id", "data_hora", "acao", "codigo_produto", "nome_produto",
    "quantidade", "preco", "fornecedor", "usuario"
};

static const int filtro_log_textual[] = {0, 1, 1, 0, 1, 0, 0, 1, 1};

static const char *const titulos_log[] = {
    "ID", "Data/Hora", "Acao", "Codigo", "Produto",
    "Qtd", "Preco", "Fornecedor", "Usuario"
};

static int montar_where_log(const FiltroLog *filtros, int quantidade,
                            char *where, size_t capacidade) {
    size_t usada = 0;
    where[0] = '\0';

    if (quantidade < 0 || quantidade > DB_MAX_FILTROS_LOG ||
        (quantidade > 0 && filtros == NULL)) return 0;

    for (int i = 0; i < quantidade; i++) {
        int campo = (int)filtros[i].campo - 1;
        if (campo < 0 || campo >= DB_MAX_FILTROS_LOG ||
            filtros[i].valor[0] == '\0' ||
            memchr(filtros[i].valor, '\0', sizeof(filtros[i].valor)) == NULL) {
            return 0;
        }

        int n = snprintf(where + usada, capacidade - usada, "%s%s %s ?",
                         i == 0 ? " WHERE " : " AND ",
                         colunas_filtro_log[campo],
                         filtro_log_textual[campo] ? "LIKE" : "=");
        if (n < 0 || (size_t)n >= capacidade - usada) return 0;
        usada += (size_t)n;
    }
    return 1;
}

static int vincular_filtros_log(sqlite3_stmt *stmt,
                                const FiltroLog *filtros, int quantidade) {
    for (int i = 0; i < quantidade; i++) {
        int campo = (int)filtros[i].campo - 1;
        int rc;
        if (filtro_log_textual[campo]) {
            char padrao[DB_TAM_FILTRO_LOG + 3];
            snprintf(padrao, sizeof(padrao), "%%%s%%", filtros[i].valor);
            rc = sqlite3_bind_text(stmt, i + 1, padrao, -1, SQLITE_TRANSIENT);
        } else {
            rc = sqlite3_bind_text(stmt, i + 1, filtros[i].valor, -1, SQLITE_TRANSIENT);
        }
        if (rc != SQLITE_OK) return 0;
    }
    return 1;
}

static void obter_celulas_log(sqlite3_stmt *stmt, const char **celulas,
                              char numericos[4][64]) {
    snprintf(numericos[0], 64, "%lld",
             (long long)sqlite3_column_int64(stmt, 0));
    snprintf(numericos[1], 64, "%d", sqlite3_column_int(stmt, 3));
    snprintf(numericos[2], 64, "%d", sqlite3_column_int(stmt, 5));
    snprintf(numericos[3], 64, "R$%.2f", sqlite3_column_double(stmt, 6));

    celulas[0] = numericos[0];
    celulas[1] = (const char *)sqlite3_column_text(stmt, 1);
    celulas[2] = (const char *)sqlite3_column_text(stmt, 2);
    celulas[3] = numericos[1];
    celulas[4] = (const char *)sqlite3_column_text(stmt, 4);
    celulas[5] = numericos[2];
    celulas[6] = numericos[3];
    celulas[7] = (const char *)sqlite3_column_text(stmt, 7);
    celulas[8] = (const char *)sqlite3_column_text(stmt, 8);
    for (int i = 0; i < 9; i++) {
        if (celulas[i] == NULL) celulas[i] = "";
    }
}

static void imprimir_linha_log(const char **celulas, const int *larguras) {
    static const int alinhar_direita[] = {1, 0, 0, 1, 0, 1, 1, 0, 0};
    for (int i = 0; i < 9; i++) {
        if (alinhar_direita[i]) printf("%*s", larguras[i], celulas[i]);
        else printf("%-*s", larguras[i], celulas[i]);
        if (i < 8) printf("  ");
    }
    printf("\n");
}

static void imprimir_resumo_log(void) {
    const char *sql = "SELECT acao, COUNT(*) FROM log_produtos GROUP BY acao;";
    sqlite3_stmt *stmt = NULL;
    int total_cadastros = 0;
    int total_exclusoes = 0;

    if (sqlite3_prepare_v2(g_db, sql, -1, &stmt, NULL) == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            const char *acao = (const char *)sqlite3_column_text(stmt, 0);
            int quantidade = sqlite3_column_int(stmt, 1);
            if (acao && strcmp(acao, "CADASTRO") == 0) total_cadastros = quantidade;
            else if (acao && strcmp(acao, "EXCLUSAO") == 0) total_exclusoes = quantidade;
        }
        sqlite3_finalize(stmt);
    }

    printf("\nTotal de itens cadastrados : %d\n", total_cadastros);
    printf("Total de itens excluidos   : %d\n", total_exclusoes);
}

static int listar_log_com_filtros(const FiltroLog *filtros, int quantidade,
                                  int mostrar_resumo) {
    if (!g_db) {
        printf("\nErro: Banco de dados nao inicializado.\n");
        return 0;
    }

    char where[768];
    char sql_contagem[1024];
    char sql_lista[1200];
    sqlite3_stmt *stmt = NULL;
    int total = 0;

    if (!montar_where_log(filtros, quantidade, where, sizeof(where))) {
        printf("Filtros invalidos.\n");
        return 0;
    }

    if (mostrar_resumo) {
        imprimir_resumo_log();
    } else {
        printf("\n=== RESULTADOS DO FILTRO (criterios combinados com AND) ===\n");
    }

    snprintf(sql_contagem, sizeof(sql_contagem),
             "SELECT COUNT(*) FROM log_produtos%s;", where);
    if (sqlite3_prepare_v2(g_db, sql_contagem, -1, &stmt, NULL) != SQLITE_OK ||
        !vincular_filtros_log(stmt, filtros, quantidade)) {
        fprintf(stderr, "Erro ao preparar consulta do relatorio: %s\n", sqlite3_errmsg(g_db));
        if (stmt) sqlite3_finalize(stmt);
        return 0;
    }
    if (sqlite3_step(stmt) == SQLITE_ROW) total = sqlite3_column_int(stmt, 0);
    sqlite3_finalize(stmt);
    stmt = NULL;

    if (total == 0) {
        printf("Nenhuma movimentacao encontrada.\n");
        return 0;
    }

    snprintf(sql_lista, sizeof(sql_lista),
             "SELECT id, data_hora, acao, codigo_produto, nome_produto, "
             "quantidade, preco, fornecedor, usuario "
             "FROM log_produtos%s ORDER BY id DESC;", where);

    int larguras[9];
    for (int i = 0; i < 9; i++) larguras[i] = (int)strlen(titulos_log[i]);

    if (sqlite3_prepare_v2(g_db, sql_lista, -1, &stmt, NULL) != SQLITE_OK ||
        !vincular_filtros_log(stmt, filtros, quantidade)) {
        fprintf(stderr, "Erro ao preparar consulta do relatorio: %s\n", sqlite3_errmsg(g_db));
        if (stmt) sqlite3_finalize(stmt);
        return 0;
    }
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        const char *celulas[9];
        char numericos[4][64];
        obter_celulas_log(stmt, celulas, numericos);
        ajustar_larguras_tabela(larguras, celulas, 9);
    }
    sqlite3_finalize(stmt);
    stmt = NULL;

    int largura_total = 2 * 8;
    for (int i = 0; i < 9; i++) largura_total += larguras[i];
    for (int i = 0; i < largura_total; i++) printf("-");
    printf("\n");
    imprimir_linha_log(titulos_log, larguras);
    for (int i = 0; i < largura_total; i++) printf("-");
    printf("\n");

    if (sqlite3_prepare_v2(g_db, sql_lista, -1, &stmt, NULL) != SQLITE_OK ||
        !vincular_filtros_log(stmt, filtros, quantidade)) {
        fprintf(stderr, "Erro ao consultar relatorio: %s\n", sqlite3_errmsg(g_db));
        if (stmt) sqlite3_finalize(stmt);
        return 0;
    }
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        const char *celulas[9];
        char numericos[4][64];
        obter_celulas_log(stmt, celulas, numericos);
        imprimir_linha_log(celulas, larguras);
    }
    sqlite3_finalize(stmt);

    if (!mostrar_resumo) printf("Total de registros encontrados: %d\n", total);
    return total;
}

int db_listar_log(void) {
    if (!g_db) {
        printf("\nErro: Banco de dados nao inicializado.\n");
        return 0;
    }
    printf("\n========== RELATORIO DE ENTRADAS E EXCLUSOES ==========\n");
    return listar_log_com_filtros(NULL, 0, 1);
}

int db_filtrar_log(const FiltroLog *filtros, int quantidade_filtros) {
    if (filtros == NULL || quantidade_filtros < 1 ||
        quantidade_filtros > DB_MAX_FILTROS_LOG) {
        printf("Informe pelo menos um filtro valido.\n");
        return 0;
    }
    return listar_log_com_filtros(filtros, quantidade_filtros, 0);
}
