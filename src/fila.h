#pragma once

#include "aux.h"

struct fila{
    struct no* ini;
    struct no* fim;
};

void add_fila(struct cliente_f cf, struct fila *f);

struct cliente_f next_fila(struct fila *f);

int empty_fila(struct fila *f);
