#ifndef STORAGE_H
#define STORAGE_H

#include "models.h"

int loadRooms(Room rooms[], int max);
int saveRooms(const Room rooms[], int count);

int loadStudents(Student students[], int max);
int saveStudents(const Student students[], int count);

int loadLeaves(Leave leaves[], int max);
int saveLeaves(const Leave leaves[], int count);

#endif
