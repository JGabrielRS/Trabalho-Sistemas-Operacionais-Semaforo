#pragma once

struct cliente_f{
    int pid;
    int hora_chegada;
    int prioridade;
    int tempo;
};

struct no{
    struct no* next;
    struct cliente_f cf;
};