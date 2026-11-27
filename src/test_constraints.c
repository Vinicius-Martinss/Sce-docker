#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "db.h"

int main(void) {
    printf("=== INICIANDO TESTES DE CONSTRAINTS (TASK 1) ===\n");

    // Remove banco temporário de teste se existir
    remove("teste_temp.db");

    int init_ok = db_inicializar("teste_temp.db");
    assert(init_ok == 1);
    printf("[OK] Inicializacao do banco temporario.\n");

    // 1. Insercao valida
    int r1 = db_inserir_produto(1, "Produto Valido", 100, 50.0f);
    assert(r1 == 1);
    printf("[OK] Insercao valida passou.\n");

    // 2. Insercao nome vazio (0 caracteres) -> DEVE FALHAR
    int r2 = db_inserir_produto(2, "", 10, 20.0f);
    assert(r2 == 0);
    printf("[OK] Insercao nome vazio rejeitada.\n");

    // 3. Insercao nome com 51 caracteres -> DEVE FALHAR
    char nome51[52];
    memset(nome51, 'A', 51);
    nome51[51] = '\0';
    int r3 = db_inserir_produto(3, nome51, 10, 20.0f);
    assert(r3 == 0);
    printf("[OK] Insercao nome com 51 chars rejeitada.\n");

    // 4. Insercao quantidade negativa -> DEVE FALHAR
    int r4 = db_inserir_produto(4, "Qtd Negativa", -1, 20.0f);
    assert(r4 == 0);
    printf("[OK] Insercao quantidade negativa rejeitada.\n");

    // 5. Insercao quantidade acima de 65535 -> DEVE FALHAR
    int r5 = db_inserir_produto(5, "Qtd Acima Limite", 65536, 20.0f);
    assert(r5 == 0);
    printf("[OK] Insercao quantidade > 65535 rejeitada.\n");

    // 6. Insercao preco negativo -> DEVE FALHAR
    int r6 = db_inserir_produto(6, "Preco Negativo", 10, -0.5f);
    assert(r6 == 0);
    printf("[OK] Insercao preco negativo rejeitada.\n");

    // 7. Insercao preco acima de 999999.99 -> DEVE FALHAR
    int r7 = db_inserir_produto(7, "Preco Acima Limite", 10, 1000000.0f);
    assert(r7 == 0);
    printf("[OK] Insercao preco > 999999.99 rejeitada.\n");

    // 8. Atualizar campo nome para vazio ou >50 -> DEVE FALHAR
    int r8 = db_atualizar_campo(1, 1, "", 0, 0.0f);
    assert(r8 == 0);
    int r8b = db_atualizar_campo(1, 1, nome51, 0, 0.0f);
    assert(r8b == 0);
    printf("[OK] Atualizacao nome invalido rejeitada.\n");

    // 9. Atualizar campo quantidade para > 65535 ou negativo -> DEVE FALHAR
    int r9 = db_atualizar_campo(1, 2, NULL, 65536, 0.0f);
    assert(r9 == 0);
    int r9b = db_atualizar_campo(1, 2, NULL, -10, 0.0f);
    assert(r9b == 0);
    printf("[OK] Atualizacao quantidade invalida rejeitada.\n");

    // 10. Atualizar campo preco para > 999999.99 ou negativo -> DEVE FALHAR
    int r10 = db_atualizar_campo(1, 3, NULL, 0, 1000000.0f);
    assert(r10 == 0);
    int r10b = db_atualizar_campo(1, 3, NULL, 0, -1.0f);
    assert(r10b == 0);
    printf("[OK] Atualizacao preco invalido rejeitada.\n");

    db_fechar();
    remove("teste_temp.db");

    printf("\n=== TODOS OS TESTES DE CONSTRAINTS PASSARAM! ===\n");
    return 0;
}
