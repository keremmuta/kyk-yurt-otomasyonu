#ifndef OGRENCI_IZIN_H
#define OGRENCI_IZIN_H

#include "models.h"

void listRooms(const Room rooms[], int roomCount);
int addRoom(Room rooms[], int *roomCount, int roomId, int capacity);
int addStudent(Student students[], int *studentCount,
               Room rooms[], int roomCount,
               int id, const char *name, const char *surname, int roomId);
void listStudents(const Student students[], int studentCount);
int createLeave(Leave leaves[], int *leaveCount,
                const Student students[], int studentCount,
                int studentId, const char *startDate,
                const char *returnDate, const char *destination);
void listLeaves(const Leave leaves[], int leaveCount);
int approveLeave(Leave leaves[], int leaveCount,
                 Student students[], int studentCount, int leaveId);
void updateLateLeaves(Leave leaves[], int leaveCount,
                      Student students[], int studentCount);
int studentReturn(Leave leaves[], int leaveCount,
                  Student students[], int studentCount, int leaveId);

#endif
