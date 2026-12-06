#ifndef MODELS_H
#define MODELS_H

#define MAX_ROOMS 100
#define MAX_STUDENTS 500
#define MAX_LEAVES 500

typedef struct {
    int roomId;
    int capacity;
    int occupied;
    char status[20];
} Room;

typedef struct {
    int studentId;
    char name[50];
    char surname[50];
    int roomId;
    char status[20]; /* YURTTA veya IZINDE */
} Student;

typedef struct {
    int leaveId;
    int studentId;
    char startDate[11];  /* YYYY-MM-DD */
    char returnDate[11]; /* YYYY-MM-DD */
    char destination[100];
    int duration;
    char status[20];     /* BEKLIYOR, ONAYLI, GECIKTI, DONDU, IPTAL */
} Leave;

#endif
