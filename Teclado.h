#ifndef TECLADO_H_INCLUDED
#define TECLADO_H_INCLUDED
#include<stdbool.h>
int leTextoTeclado(char* buffer, int size, char* prefixo, bool exibeTexto, double timeOut);
int validaUsuario(char* user, char* senha);
int registroPorTeclado(void);
void setMaxStringSizes(int userSize, int passSize);
#endif // TECLADO_H_INCLUDED
