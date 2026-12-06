#include <stdio.h>
#include "storage.h"

int loadRooms(Room rooms[], int max) {
    FILE *fp = fopen("rooms.txt", "r");
    if (!fp) return 0;
    int count = 0;
    while (count < max &&
           fscanf(fp, "%d|%d|%d|%19[^\n]\n",
                  &rooms[count].roomId,
                  &rooms[count].capacity,
                  &rooms[count].occupied,
                  rooms[count].status) == 4) {
        count++;
    }
    fclose(fp);
    return count;
}

int saveRooms(const Room rooms[], int count) {
    FILE *fp = fopen("rooms.txt", "w");
    if (!fp) return 0;
    for (int i = 0; i < count; i++) {
        if (fprintf(fp, "%d|%d|%d|%s\n",
                    rooms[i].roomId, rooms[i].capacity,
                    rooms[i].occupied, rooms[i].status) < 0) {
            fclose(fp);
            return 0;
        }
    }
    return fclose(fp) == 0;
}

int loadStudents(Student students[], int max) {
    FILE *fp = fopen("students.txt", "r");
    if (!fp) return 0;
    int count = 0;
    while (count < max &&
           fscanf(fp, "%d|%49[^|]|%49[^|]|%d|%19[^\n]\n",
                  &students[count].studentId,
                  students[count].name,
                  students[count].surname,
                  &students[count].roomId,
                  students[count].status) == 5) {
        count++;
    }
    fclose(fp);
    return count;
}

int saveStudents(const Student students[], int count) {
    FILE *fp = fopen("students.txt", "w");
    if (!fp) return 0;
    for (int i = 0; i < count; i++) {
        if (fprintf(fp, "%d|%s|%s|%d|%s\n",
                    students[i].studentId, students[i].name,
                    students[i].surname, students[i].roomId,
                    students[i].status) < 0) {
            fclose(fp);
            return 0;
        }
    }
    return fclose(fp) == 0;
}

int loadLeaves(Leave leaves[], int max) {
    FILE *fp = fopen("leaves.txt", "r");
    if (!fp) return 0;
    int count = 0;
    while (count < max &&
           fscanf(fp, "%d|%d|%10[^|]|%10[^|]|%99[^|]|%d|%19[^\n]\n",
                  &leaves[count].leaveId,
                  &leaves[count].studentId,
                  leaves[count].startDate,
                  leaves[count].returnDate,
                  leaves[count].destination,
                  &leaves[count].duration,
                  leaves[count].status) == 7) {
        count++;
    }
    fclose(fp);
    return count;
}

int saveLeaves(const Leave leaves[], int count) {
    FILE *fp = fopen("leaves.txt", "w");
    if (!fp) return 0;
    for (int i = 0; i < count; i++) {
        if (fprintf(fp, "%d|%d|%s|%s|%s|%d|%s\n",
                    leaves[i].leaveId, leaves[i].studentId,
                    leaves[i].startDate, leaves[i].returnDate,
                    leaves[i].destination, leaves[i].duration,
                    leaves[i].status) < 0) {
            fclose(fp);
            return 0;
        }
    }
    return fclose(fp) == 0;
}
