#include <stdio.h>
#include <locale.h>
#include <termios.h>
#include <sys/ioctl.h>
#include <unistd.h>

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

bool kbhit() {
    int bytes_waiting;
    int stdin_desc = fileno(stdin);
    ioctl(stdin_desc, FIONREAD, &bytes_waiting);
    return bytes_waiting > 0;
}

void recebe() {
}

void atende() {
}

int main() {
    define_idioma();

    int n, x;
    int cnt = 1;
    printf("ATENDIMENTO\n\n");
    printf("Informe o valor de N: ");
    scanf("%d", &n);
    if (n < 0) {
	printf("ERRO: N deve possuir um valor não-negativo.\n");
	return 1;
    }
    printf("Informe o valor de X: ");
    scanf("%d", &x);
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
	}
    } else if (n > 0) {
    }
    return 0;
}
