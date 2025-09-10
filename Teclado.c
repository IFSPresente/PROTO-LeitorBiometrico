#include <termios.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <sys/select.h>
#include <stdbool.h>
#include "ComArduino.h"

#define DEBOUNCE_INTERVAL 0.10  // Intervalo de debounce em milissegundos
#define NANO_PER_SEC 1000000000.0

struct termios orig_termios; //Guarda a configuração inicial do teclado para restaurar no exit()

int maxUserSize = 0;
int maxPassSize = 0;

/*****************************************************************************/
/** Ajusta os tamanhos máximos de user e pass                                */
/*****************************************************************************/
void setMaxStringSizes(int userSize, int passSize) {
    maxUserSize = userSize;
    maxPassSize = passSize;
}

/*****************************************************************************/
/** Restaura o teclado para a configuração original                          */
/*****************************************************************************/
void reset_terminal_mode(){
    tcsetattr(0, TCSANOW, &orig_termios);
}

/*****************************************************************************/
/**  Prepara o teclado para modo RAW                                         */
/*****************************************************************************/
void set_conio_terminal_mode(){
    struct termios new_termios;

    //Vai trabalhar em uma cópia dos parâmetros de teclado, new_termios
    //Vai colocar a leitura de teclado em modo polling comm VMIN e VTIME zerados
    tcgetattr(0, &orig_termios);
    memcpy(&new_termios, &orig_termios, sizeof(new_termios));
    new_termios.c_cc[VMIN] = 0;
    new_termios.c_cc[VTIME] = 0;

    // Registra para restabelecer na saída do programa os parâmetros originais do terminal
    // Coloca o terminal em modo raw.
    atexit(reset_terminal_mode);
    cfmakeraw(&new_termios);
    tcsetattr(0, TCSANOW, &new_termios);
}

/*****************************************************************************/
/** Aguarda uma tecla por até 10 milissegundos.                              */
/** Se não vier nada, termina por timeout                                    */
/*****************************************************************************/
int kbhit(){
    struct timeval tv = { 0L, 10000L };  //10 milisegundos de timeout
    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(0, &fds);
    int ret;
    ret = select(1, &fds, NULL, NULL, &tv);
    return ret > 0;
}

/*****************************************************************************/
/**  Lê um único caractere do teclado (0 a 255). Não bloqueia.               */
/**  Caso não haja nenhum caractere, retorna um valor negativo.              */
/*****************************************************************************/
int getch(){
    int r;
    unsigned char c;
    if ((r = read(0, &c, sizeof(c))) < 0) {
        return r;
    } else {
        return c;
    }
}

/*****************************************************************************/
/** Apoio a testes unitários.                                                */
/*****************************************************************************/
int validaUsuario(char* user, char* senha) {
    return (strcmp(user,"1234") == 0 && strcmp(senha, "1234") == 0 );
}

/*****************************************************************************/
/** Gera em mask uma string do tamanho de source formada de '*'              */
/** NÃO FAZ CHECAGEM DE ESTOURO DE BUFFER, MAS ONDE É USADA, NÃO DEVE OCORRER*/
/*****************************************************************************/
void criaMascara(char* mask, char* source) {
   while(*source++)
      *mask++ = '*';
   *mask = '\0';
}

/*****************************************************************************/
/** Faz a leitura de uma string pelo teclado ecoando o resultado no display  */
/** de quatro linhas.                                                        */
/**                                                                          */
/** buffer:     guarda o texto lido do teclado.                              */
/** size:       o tamanho do buffer, pode ler até buffer-1 chars             */
/** prefixo:    prefixo que é exibido no display para orientar a leitura     */
/** exibeTexto: Se false, exibe '*' no lugar de cada char digitado           */
/** timeout:    é o tempo que pode ficar sem pressionar uma tecla. Caso con- */
/**             trário, a função encerra em erro de timeout.                 */
/**                                                                          */
/** CARACTERES RETORNADOS COM NUM LOCK DESLIGADO:                            */
/** ---------------------------------------------                            */
/** ZERO   --> 27 91 50 126                                                  */
/** UM     --> 27 91 70                                                      */
/** DOIS   --> 27 91 66                                                      */
/** TRÊS   --> 27 91 54 126                                                  */
/** QUATRO --> 27 91 68                                                      */
/** CINCO  --> 27 91 69                                                      */
/** SEIS   --> 27 91 67                                                      */
/** SETE   --> 27 91 72                                                      */
/** OITO   --> 27 91 65                                                      */
/** NOVE   --> 27 91 53 126                                                  */
/**                                                                          */
/** CARACTERES RETORNADOS COM NUM LOCK LIGADO:                               */
/** ------------------------------------------                               */
/** ZERO   --> 48                                                            */
/** UM     --> 49                                                            */
/** DOIS   --> 50                                                            */
/** TRÊS   --> 51                                                            */
/** QUATRO --> 52                                                            */
/** CINCO  --> 53                                                            */
/** SEIS   --> 54                                                            */
/** SETE   --> 55                                                            */
/** OITO   --> 56                                                            */
/** NOVE   --> 57                                                            */
/*****************************************************************************/
/*****************************************************************************/
int leTextoTeclado(char* buffer, int size, char* prefixo, bool exibeTexto, double timeOut) {
    static bool preparaTeclado = true;
    if (preparaTeclado) {
        set_conio_terminal_mode();
        preparaTeclado = false;
    }
    int idx = 0;
    int sizePrefixo = strlen(prefixo);
    char mensagem[size+sizePrefixo+1];
    char mascara[size];
    mascara[0] = mensagem[0] = buffer[0] = '\0';
    int last_key = -1;
    struct timespec now;
    double now_sec, last_sec;
    clock_gettime(CLOCK_REALTIME, &now);
    now_sec = now.tv_sec + now.tv_nsec / NANO_PER_SEC;
    last_sec = now_sec;

    int retorno = -1; //Assume que vai terminar por timeout
    double espereAte;
    double tempoAtual;
    double backFactor = 1.0; //O debouncer para backspace é menor
    clock_gettime(CLOCK_REALTIME, &now);
    espereAte  = now.tv_sec + now.tv_nsec / NANO_PER_SEC + timeOut;
    tempoAtual = now.tv_sec + now.tv_nsec / NANO_PER_SEC;
    //Este loop controla o timeout de entrada de texto
    //Se o usuário deixar de apertar uma tecla por timout milissegundos, o loop se encerra
    while (tempoAtual < espereAte) {
        //Aguarda uma tecla ser pressionada
        if (!kbhit()) {
          clock_gettime(CLOCK_REALTIME, &now);
          now_sec = now.tv_sec + now.tv_nsec / NANO_PER_SEC;
          tempoAtual = now.tv_sec + now.tv_nsec / NANO_PER_SEC;
          continue;
        }
        //fseek(stdin,0,SEEK_END);
        int ch = getch(); // Le um caracter que seguramente está ali no buffer

        //Se o NUM LOCK estiver desativado, precisamos entrar com o tratamento
        //multichar para as teclas do teclado numérico.
        if (ch == 27) {
            ch = getch(); //é o 91
            ch = getch();
            if (ch == 50) {
                ch = '0';
                getch(); // é o 126
            }
            else if (ch == 70)
                ch = '1';
            else if (ch == 66)
                ch = '2';
            else if (ch == 54) {
                ch = '3';
                getch();  // é o 126
            }
            else if (ch == 68)
                ch = '4';
            else if (ch == 69)
                ch = '5';
            else if (ch == 67)
                ch = '6';
            else if (ch == 72)
                ch = '7';
            else if (ch == 65)
                ch = '8';
            else if (ch == 53) {
                ch = '9';
                getch();  // é o 126
            }
        }
        //Se o tempo entre a chegada de dois caracteres IGUAIS for muito curto, temos auto-repeat
        //que é filtrado com essa técnica de debouncer.
        //Mas para backspace, o tempo é reduzido para não 'irritar' o usuário que errou a digitação
        if (ch == last_key && ( now_sec - last_sec ) < DEBOUNCE_INTERVAL * backFactor ) {
           last_sec = now_sec;
           clock_gettime(CLOCK_REALTIME, &now);
           espereAte  = now.tv_sec + now.tv_nsec / NANO_PER_SEC + timeOut;
           tempoAtual = now.tv_sec + now.tv_nsec / NANO_PER_SEC;
           continue;
        }
        clock_gettime(CLOCK_REALTIME, &now);
        now_sec = now.tv_sec + now.tv_nsec / NANO_PER_SEC;
        last_key  = ch;
        last_sec = now_sec;
        if (ch >= '0' && ch <= '9') {
            if (idx < size-1) {
                buffer[idx++] = ch;
                buffer[idx] = '\0';
                espereAte  = now.tv_sec + now.tv_nsec / NANO_PER_SEC + timeOut;
                tempoAtual = now.tv_sec + now.tv_nsec / NANO_PER_SEC;
            }
            criaMascara(mascara, buffer);
            sprintf(mensagem, "%s%s", prefixo, exibeTexto?buffer:mascara);
            //printf("[%s]\n", mensagem);
            setAttendee(mensagem,10000);
        }
        if (ch == '*') {
            if (idx < size-1) {
                buffer[idx++] = 'X';      //Asterisco faz o papel de X no prontuário
                buffer[idx] = '\0';
                espereAte  = now.tv_sec + now.tv_nsec / NANO_PER_SEC + timeOut;
                tempoAtual = now.tv_sec + now.tv_nsec / NANO_PER_SEC;
            }
            criaMascara(mascara, buffer);
            sprintf(mensagem, "%s%s", prefixo, exibeTexto?buffer:mascara);
            //printf("[%s]\n", mensagem);
            setAttendee(mensagem,10000);
        }

        if (ch == 127) {
            if (idx > 0) {
                buffer[--idx] = '\0';      //Backspace
                espereAte  = now.tv_sec + now.tv_nsec / NANO_PER_SEC + timeOut;
                tempoAtual = now.tv_sec + now.tv_nsec / NANO_PER_SEC;
            }
            criaMascara(mascara, buffer);
            sprintf(mensagem, "%s%s", prefixo, exibeTexto?buffer:mascara);
            //printf("[%s]\n", mensagem);
            setAttendee(mensagem,10000);
            backFactor = 0.1;
        }
        else {
            backFactor = 1.0;
        }
       if (ch == 13) {
           retorno = 0;
           goto SAI;
       }
       clock_gettime(CLOCK_REALTIME, &now);
       tempoAtual = now.tv_sec + now.tv_nsec / NANO_PER_SEC;
    }
    SAI:
    return retorno;
}

/*****************************************************************************/
/**  Fluxo de registro de presença quando é usado o teclado.                 */
/** 1) Ler o usuário                                                         */
/** 2) Ler a senha                                                           */
/** 3) Validar o acesso                                                      */
/** A operação pode falhar por timeout tanto na leitura de user como pass    */
/*****************************************************************************/
int registroPorTeclado(void) {
    printf("Iniciando\n");
    char user[maxUserSize+1];
    char pass[maxPassSize+1];

    //printf("[USER: ]\n");
    setAttendee("USER:",10000);
    int entrouComUser = leTextoTeclado(user, maxUserSize+1, "USER:", true, 10.0);
    int entrouComPass = 0;
    if (entrouComUser == 0) {
        //printf("[PASS: ]\n");
        setAttendee("PASS:",10000);
        entrouComPass = leTextoTeclado(pass, maxPassSize+1, "PASS:", false, 10.0);
        if (entrouComPass == 0) {
            if (validaUsuario(user, pass)) {
                printf("Evento Registrado com sucesso\n");
                setAttendee("Evento Registrado",4000);
                setSuccess();
                return 0;
            }
            else {
                printf("Usuario e/ou senha invalidos\n");
                setAttendee("Usuario e/ou senha invalidos",4000);
                setFail();
                return -1;
            }
        }
        else {
            printf("Timout na senha...\n");
            setFail();
            return -2;
        }
    }
    else {
        printf("Timout no usuario...\n");
        setFail();
        return -3;
    }
}
