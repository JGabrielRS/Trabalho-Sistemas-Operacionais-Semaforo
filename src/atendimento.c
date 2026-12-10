//#include "../include/recepcao.h"
#include <stdio.h>
#include <locale.h>
#include <termios.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <sys/time.h>
#include <stdlib.h>

void define_idioma() {
    setlocale(LC_ALL, "pt_BR.UTF-8");
}

void desativa_modo_canon() {
    struct termios settings;
    int result;
    int stdin_desc = fileno(stdin);

    result = tcgetattr(stdin_desc, &settings);
    if (result < 0) {
	printf("ERRO: O descritor de arquivo passado é inválido.\n");
	return;
    }

    settings.c_lflag &= ~ICANON;

    result = tcsetattr(stdin_desc, TCSANOW, &settings);
    if (result < 0) {
	printf("ERRO: Erro no tcsetattr.\n");
	return;
    }
}

void nao_mostra_input() {
    struct termios settings;
    int result;
    int stdin_desc = fileno(stdin);

    result = tcgetattr(stdin_desc, &settings);
    if (result < 0) {
	printf("ERRO: O descritor de arquivo passado é inválido.\n");
	return;
    }

    settings.c_lflag &= ~ECHO;

    result = tcsetattr(stdin_desc, TCSANOW, &settings);
    if (result < 0) {
	printf("ERRO: Erro no tcsetattr.\n");
	return;
    }
}

int kbhit() {
    int bytes_waiting;
    int stdin_desc = fileno(stdin);
    ioctl(stdin_desc, FIONREAD, &bytes_waiting);
    return bytes_waiting > 0;
}

// TODO: transferir para outro arquivo
struct cliente_f{
    int pid;
    int hora_chegada;
    int prioridade;
};

struct no{
    struct no* next;
    struct cliente_f cf;
};

struct fila{
    struct no* ini;
    struct no* fim;
};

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

static struct timeval inicio_prog, creation_client;
static struct fila fila_clientes;

char *args[] = {"./cliente", NULL};
void create_cliente(int PID){
    pid_t id = fork();

    if(id < 0){
        perror("Erro no fork");
        exit(1);
    }
    
    if(id == 0){
        execv("../cliente", args);
        perror("Erro no execv");
        exit(1);
    } else {
        struct cliente_f new_c;
        srand(time(NULL));
        new_c.prioridade = rand() % 2;
        gettimeofday(&creation_client, NULL);
        new_c.hora_chegada = (creation_client.tv_sec - inicio_prog.tv_sec) * 1000 
            + (creation_client.tv_usec - inicio_prog.tv_usec) / 1000;
        new_c.pid = PID;
        add_fila(new_c, &fila_clientes);
    }
}

void start_reception(){
    define_idioma();
    gettimeofday(&inicio_prog, NULL);

    int n, x;
    int cnt = 1;
    printf("ATENDIMENTO\n\n");
    printf("Informe o valor de N: ");
    scanf("%d", &n);
    if (n < 0) {
	printf("ERRO: N deve possuir um valor não-negativo.\n");
	return;
    }
    printf("Informe o valor de X: ");
    scanf("%d", &x);

    int pid = 1;
    if (n == 0) {
    desativa_modo_canon();
    nao_mostra_input();
    int run = 1;
    while (run) {
        printf("%d\n", cnt++);
        sleep(1);
        while (kbhit()) {
        char pressed = getchar();
        if (pressed == 's') run = 0;
        }
        create_cliente(pid++);
    }
    } else while (n > 0) {
        int lim = n;
        if(n > 10) lim = 10;
        for(int i = 0; i < lim; i++)
            create_cliente(pid++);
        n -= lim;
    }
}
