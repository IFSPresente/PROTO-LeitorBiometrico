#include <stdio.h>      // standard input / output functions
#include <stdlib.h>
#include <string.h>     // string function definitions
#include <unistd.h>     // UNIX standard function definitions
#include <fcntl.h>      // File control definitions
#include <errno.h>      // Error number definitions
#include <termios.h>    // POSIX terminal control definitions
#include <sys/ioctl.h>
#include "ComArduino.h"
#include "Teclado.h"
int main() {

    setMaxStringSizes(11,11); //Máximos tamanhos de user e pass
    probeSerial();
    //usleep(3000000);
    ping();
    setTime("B106",30000);
    setLecture("Inteligência Artificial", 30000);
    setSpeaker("Luís Henrique Sacchi", 30000);
    setAttendee("Estudante Fulano de Tal Júnior", 30000);

    //setSuccess();
    //usleep(3000000);
    //setFail();
    //usleep(3000000);
    registroPorTeclado();

    fechaSerial();
    return 0;
}
