#pragma once

struct cliente_f{
    int pid;
    int hora_chegada;
    int prioridade;
};

struct no{
    struct no* next;
    struct cliente_f cf;
};