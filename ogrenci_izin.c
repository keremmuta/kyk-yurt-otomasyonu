#include <stdio.h>
#include <string.h>
#include <time.h>
#include "ogrenci_izin.h"
#include "storage.h"

static int findStudentIndex(const Student students[], int count, int id) {
    for (int i = 0; i < count; i++)
        if (students[i].studentId == id) return i;
    return -1;
}

static int dateToDays(const char *date, long *days) {
    int y, m, d;
    char extra;
    if (sscanf(date, "%4d-%2d-%2d%c", &y, &m, &d, &extra) != 3)
        return 0;
    if (y < 1900 || m < 1 || m > 12 || d < 1 || d > 31) return 0;

    struct tm value = {0};
    value.tm_year = y - 1900;
    value.tm_mon = m - 1;
    value.tm_mday = d;
    value.tm_isdst = -1;

    time_t stamp = mktime(&value);
    if (stamp == (time_t)-1 ||
        value.tm_year != y - 1900 ||
        value.tm_mon != m - 1 ||
        value.tm_mday != d) return 0;

    *days = (long)(stamp / 86400);
    return 1;
}

static long todayInDays(void) {
    time_t now = time(NULL);
    struct tm *local = localtime(&now);
    if (!local) return -1;
    struct tm today = *local;
    today.tm_hour = 0;
    today.tm_min = 0;
    today.tm_sec = 0;
    today.tm_isdst = -1;
    return (long)(mktime(&today) / 86400);
}

static void refreshRoomStatus(Room *room) {
    if (room->occupied >= room->capacity)
        strcpy(room->status, "DOLU");
    else
        strcpy(room->status, "MUSAIT");
}

void listRooms(const Room rooms[], int roomCount) {
    printf("\n--- ODA LISTESI ---\n");
    if (roomCount == 0) { puts("Kayitli oda yok."); return; }
    for (int i = 0; i < roomCount; i++)
        printf("Oda: %d | Kapasite: %d | Doluluk: %d | Durum: %s\n",
               rooms[i].roomId, rooms[i].capacity,
               rooms[i].occupied, rooms[i].status);
}

int addRoom(Room rooms[], int *roomCount, int roomId, int capacity) {
    if (*roomCount >= MAX_ROOMS || capacity <= 0) return 0;
    for (int i = 0; i < *roomCount; i++)
        if (rooms[i].roomId == roomId) return 0;
    Room *r = &rooms[*roomCount];
    r->roomId = roomId;
    r->capacity = capacity;
    r->occupied = 0;
    strcpy(r->status, "MUSAIT");
    (*roomCount)++;
    return saveRooms(rooms, *roomCount);
}

int addStudent(Student students[], int *studentCount,
               Room rooms[], int roomCount,
               int id, const char *name, const char *surname, int roomId) {
    if (*studentCount >= MAX_STUDENTS ||
        findStudentIndex(students, *studentCount, id) >= 0 ||
        !name || !surname || strlen(name) >= sizeof students[0].name ||
        strlen(surname) >= sizeof students[0].surname) return 0;

    int roomIndex = -1;
    for (int i = 0; i < roomCount; i++)
        if (rooms[i].roomId == roomId) { roomIndex = i; break; }

    if (roomIndex < 0 || rooms[roomIndex].occupied >= rooms[roomIndex].capacity)
        return 0;

    Student *s = &students[*studentCount];
    s->studentId = id;
    strcpy(s->name, name);
    strcpy(s->surname, surname);
    s->roomId = roomId;
    strcpy(s->status, "YURTTA");

    rooms[roomIndex].occupied++;
    refreshRoomStatus(&rooms[roomIndex]);
    (*studentCount)++;

    if (!saveStudents(students, *studentCount) ||
        !saveRooms(rooms, roomCount)) return 0;
    return 1;
}

void listStudents(const Student students[], int studentCount) {
    printf("\n--- OGRENCI LISTESI ---\n");
    if (studentCount == 0) { puts("Kayitli ogrenci yok."); return; }
    for (int i = 0; i < studentCount; i++)
        printf("ID: %d | Ad: %s %s | Oda: %d | Durum: %s\n",
               students[i].studentId, students[i].name,
               students[i].surname, students[i].roomId,
               students[i].status);
}

int createLeave(Leave leaves[], int *leaveCount,
                const Student students[], int studentCount,
                int studentId, const char *startDate,
                const char *returnDate, const char *destination) {
    if (*leaveCount >= MAX_LEAVES || findStudentIndex(students, studentCount, studentId) < 0 ||
        !destination || strlen(destination) >= sizeof leaves[0].destination)
        return 0;

    long start, end;
    if (!dateToDays(startDate, &start) || !dateToDays(returnDate, &end) || end < start)
        return 0;

    for (int i = 0; i < *leaveCount; i++) {
        if (leaves[i].studentId != studentId ||
            strcmp(leaves[i].status, "DONDU") == 0 ||
            strcmp(leaves[i].status, "IPTAL") == 0) continue;
        long oldStart, oldEnd;
        if (dateToDays(leaves[i].startDate, &oldStart) &&
            dateToDays(leaves[i].returnDate, &oldEnd) &&
            start <= oldEnd && end >= oldStart) return 0;
    }

    int nextId = 1;
    for (int i = 0; i < *leaveCount; i++)
        if (leaves[i].leaveId >= nextId) nextId = leaves[i].leaveId + 1;

    Leave *l = &leaves[*leaveCount];
    l->leaveId = nextId;
    l->studentId = studentId;
    snprintf(l->startDate, sizeof l->startDate, "%s", startDate);
    snprintf(l->returnDate, sizeof l->returnDate, "%s", returnDate);
    snprintf(l->destination, sizeof l->destination, "%s", destination);
    l->duration = (int)(end - start) + 1;
    strcpy(l->status, "BEKLIYOR");
    (*leaveCount)++;
    return saveLeaves(leaves, *leaveCount);
}

void listLeaves(const Leave leaves[], int leaveCount) {
    printf("\n--- IZIN LISTESI ---\n");
    if (leaveCount == 0) { puts("Izin kaydi yok."); return; }
    for (int i = 0; i < leaveCount; i++)
        printf("Izin: %d | Ogrenci: %d | %s - %s | Yer: %s | %d gun | %s\n",
               leaves[i].leaveId, leaves[i].studentId,
               leaves[i].startDate, leaves[i].returnDate,
               leaves[i].destination, leaves[i].duration,
               leaves[i].status);
}

int approveLeave(Leave leaves[], int leaveCount,
                 Student students[], int studentCount, int leaveId) {
    for (int i = 0; i < leaveCount; i++) {
        if (leaves[i].leaveId != leaveId) continue;
        if (strcmp(leaves[i].status, "BEKLIYOR") != 0) return 0;
        int si = findStudentIndex(students, studentCount, leaves[i].studentId);
        if (si < 0 || strcmp(students[si].status, "YURTTA") != 0) return 0;
        strcpy(leaves[i].status, "ONAYLI");
        strcpy(students[si].status, "IZINDE");
        return saveLeaves(leaves, leaveCount) &&
               saveStudents(students, studentCount);
    }
    return 0;
}

void updateLateLeaves(Leave leaves[], int leaveCount,
                      Student students[], int studentCount) {
    long today = todayInDays();
    if (today < 0) return;
    int changed = 0;
    for (int i = 0; i < leaveCount; i++) {
        long returnDay;
        if (strcmp(leaves[i].status, "ONAYLI") == 0 &&
            dateToDays(leaves[i].returnDate, &returnDay) && today > returnDay) {
            strcpy(leaves[i].status, "GECIKTI");
            changed = 1;
        }
    }
    if (changed) saveLeaves(leaves, leaveCount);
    (void)students;
    (void)studentCount;
}

int studentReturn(Leave leaves[], int leaveCount,
                  Student students[], int studentCount, int leaveId) {
    for (int i = 0; i < leaveCount; i++) {
        if (leaves[i].leaveId != leaveId) continue;
        if (strcmp(leaves[i].status, "ONAYLI") != 0 &&
            strcmp(leaves[i].status, "GECIKTI") != 0) return 0;
        int si = findStudentIndex(students, studentCount, leaves[i].studentId);
        if (si < 0 || strcmp(students[si].status, "IZINDE") != 0) return 0;
        strcpy(leaves[i].status, "DONDU");
        strcpy(students[si].status, "YURTTA");
        return saveLeaves(leaves, leaveCount) &&
               saveStudents(students, studentCount);
    }
    return 0;
}
