#ifndef STORAGE_H
#define STORAGE_H

#include "models.h"

void init_storage(void);

int load_rooms(Oda odalar[], int max_size);
int load_students(Ogrenci ogrenciler[], int max_size);
int load_faults(Ariza arizalar[], int max_size);
int load_leaves(Izin izinler[], int max_size);

int save_rooms(const Oda odalar[], int count);
int save_students(const Ogrenci ogrenciler[], int count);
int save_faults(const Ariza arizalar[], int count);
int save_leaves(const Izin izinler[], int count);

void generate_next_id(const char *prefix, int count, char *out_id);

#endif
