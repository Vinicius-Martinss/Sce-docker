#ifndef DB_H
#define DB_H

// Estrutura de dados para troca de informações de produtos
typedef struct {
    int codigo;
    char nome[51];
    int quantidade;
    double preco;
    char fornecedor[21];
} ProdutoDB;

// Perfis de acesso do sistema
typedef enum {
    PERFIL_NENHUM = 0,
    PERFIL_ADMIN = 1,
    PERFIL_OPERADOR = 2
} PerfilUsuario;

// Informações da sessão do usuário autenticado
typedef struct {
    char usuario[51];
    PerfilUsuario perfil;
} SessaoUsuario;

#define DB_MAX_FILTROS_LOG 9
#define DB_TAM_FILTRO_LOG 128

typedef enum {
    FILTRO_LOG_ID = 1,
    FILTRO_LOG_DATA_HORA,
    FILTRO_LOG_ACAO,
    FILTRO_LOG_CODIGO,
    FILTRO_LOG_PRODUTO,
    FILTRO_LOG_QUANTIDADE,
    FILTRO_LOG_PRECO,
    FILTRO_LOG_FORNECEDOR,
    FILTRO_LOG_USUARIO
} CampoFiltroLog;

typedef struct {
    CampoFiltroLog campo;
    char valor[DB_TAM_FILTRO_LOG];
} FiltroLog;

/**
 * Autentica um usuário no banco SQLite a partir do nome de usuário e senha.
 * Se as credenciais estiverem corretas, preenche sessao_out e retorna 1.
 * Caso contrário, zera o perfil em sessao_out e retorna 0.
 */
int db_autenticar_usuario(const char *usuario, const char *senha, SessaoUsuario *sessao_out);

/**
 * Inicializa a conexão com o banco SQLite e garante que a tabela de produtos exista.
 * Retorna 1 em caso de sucesso ou 0 em caso de erro.
 */
int db_inicializar(const char *caminho_banco);

/**
 * Fecha a conexão com o banco SQLite de forma segura.
 */
void db_fechar(void);

/**
 * Insere um novo produto no banco.
 * Retorna 1 em caso de sucesso ou 0 se falhar (ex.: código já existente).
 */
int db_inserir_produto(int codigo, const char *nome, int quantidade, double preco, const char *fornecedor);

/**
 * Busca um produto pelo código.
 * Se encontrado, preenche os ponteiros informados (não nulos) e retorna 1.
 * Caso contrário, retorna 0.
 */
int db_buscar_produto(int codigo, char *nome_out, int *quantidade_out, double *preco_out, char *fornecedor_out);

/**
 * Atualiza um campo específico de um produto.
 * campo 1: nome (usa novo_nome)
 * campo 2: quantidade (usa nova_qtd)
 * campo 3: preco (usa novo_preco)
 * campo 4: fornecedor (usa novo_fornecedor)
 * Retorna 1 se o registro foi atualizado com sucesso ou 0 se falhar.
 */
int db_atualizar_campo(int codigo, int campo, const char *novo_nome, int nova_qtd, double novo_preco, const char *novo_fornecedor);

/**
 * Exclui um produto a partir de seu código.
 * Retorna 1 se foi removido ou 0 se não foi encontrado.
 */
int db_deletar_produto(int codigo);

/**
 * Lista todos os produtos cadastrados formatados em tabela na tela.
 * Retorna a quantidade total de produtos exibidos.
 */
int db_listar_produtos(void);

/**
 * Verifica se um determinado código já existe no banco de dados.
 * Retorna 1 se existe ou 0 se não existe.
 */
int db_codigo_existe(int codigo);

/**
 * Registra uma acao de CADASTRO ou EXCLUSAO na tabela log_produtos.
 * Retorna 1 em caso de sucesso ou 0 se falhar.
 */
int db_inserir_log(const char *acao, int codigo_produto, const char *nome_produto,
                   int quantidade, double preco, const char *fornecedor,
                   const char *usuario);

/**
 * Exibe o relatorio completo de movimentacoes (cadastros e exclusoes).
 * Mostra resumo de totais e historico detalhado ordenado pelo mais recente.
 * Retorna a quantidade de registros exibidos.
 */
int db_listar_log(void);

/**
 * Exibe movimentacoes que correspondem aos filtros informados.
 * Campos textuais usam busca parcial; campos numericos usam igualdade.
 * Todos os filtros sao combinados com AND.
 */
int db_filtrar_log(const FiltroLog *filtros, int quantidade_filtros);

#endif // DB_H
