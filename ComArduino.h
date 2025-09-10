#ifndef COMARDUINO_H_INCLUDED
#define COMARDUINO_H_INCLUDED

#define MAX_COM_NAME 64
int probeSerial(void);
int ping(void);
int setTime(char*, int timeout);
int setLecture(char*, int timeout);
int setSpeaker(char*, int timeout);
int setAttendee(char*, int timeout);
int setSuccess(void);
int setFail(void);
void fechaSerial(void);

#endif // COMARDUINO_H_INCLUDED
