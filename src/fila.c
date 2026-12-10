#include <stdio.h>
#include <stdlib.h>
#include "fila.h"

void add_fila(struct cliente_f cf, struct fila *f) {
    struct no *new_no = malloc(sizeof(struct no));
    if (new_no == NULL) {
        perror("Erro ao alocar nó");
        exit(1);
    }
    new_no->next = NULL;
    new_no->cf = cf;
    
    if (f->fim != NULL) {
        f->fim->next = new_no;
    } else {
        f->ini = new_no;
    }
    f->fim = new_no;
}

struct cliente_f next_fila(struct fila *f) {
    struct cliente_f retorno = {0};
    if (f->ini == NULL) {
        printf("ERRO: A fila está vazia.\n");
        return retorno;
    }
    struct no *temp = f->ini;
    retorno = temp->cf;
    f->ini = temp->next;
    if (f->ini == NULL) {
        f->fim = NULL;
    }
    free(temp);
    return retorno;
}

int empty_fila(struct fila *f) {
    return f->ini == NULL;
}
