#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "db.h"

int main(void) {
    printf("=== INICIANDO TESTES DE AUTENTICACAO (TASK 2) ===\n");

    remove("teste_auth_temp.db");
    int init_ok = db_inicializar("teste_auth_temp.db");
    assert(init_ok == 1);

    SessaoUsuario sessao;
    memset(&sessao, 0, sizeof(sessao));

    // 1. Login Admin com sucesso
    int r1 = db_autenticar_usuario("admin", "admin123", &sessao);
    assert(r1 == 1);
    assert(sessao.perfil == PERFIL_ADMIN);
    assert(strcmp(sessao.usuario, "admin") == 0);
    printf("[OK] Autenticacao Admin bem-sucedida.\n");

    // 2. Login Operador com sucesso
    memset(&sessao, 0, sizeof(sessao));
    int r2 = db_autenticar_usuario("operador", "operador123", &sessao);
    assert(r2 == 1);
    assert(sessao.perfil == PERFIL_OPERADOR);
    assert(strcmp(sessao.usuario, "operador") == 0);
    printf("[OK] Autenticacao Operador bem-sucedida.\n");

    // 3. Login com senha incorreta
    memset(&sessao, 0, sizeof(sessao));
    int r3 = db_autenticar_usuario("admin", "senha_errada", &sessao);
    assert(r3 == 0);
    assert(sessao.perfil == PERFIL_NENHUM);
    printf("[OK] Senha incorreta rejeitada.\n");

    // 4. Login com usuario inexistente
    memset(&sessao, 0, sizeof(sessao));
    int r4 = db_autenticar_usuario("nao_existe", "admin123", &sessao);
    assert(r4 == 0);
    assert(sessao.perfil == PERFIL_NENHUM);
    printf("[OK] Usuario inexistente rejeitado.\n");

    // 5. Login com entradas nulas ou vazias
    memset(&sessao, 0, sizeof(sessao));
    int r5 = db_autenticar_usuario("", "", &sessao);
    assert(r5 == 0);
    int r6 = db_autenticar_usuario(NULL, NULL, &sessao);
    assert(r6 == 0);
    printf("[OK] Entradas vazias/nulas rejeitadas.\n");

    db_fechar();
    remove("teste_auth_temp.db");

    printf("\n=== TODOS OS TESTES DE AUTENTICACAO PASSARAM! ===\n");
    return 0;
}
