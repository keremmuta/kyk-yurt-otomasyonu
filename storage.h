#ifndef STORAGE_H
#define STORAGE_H

#include <stddef.h>
#include "models.h"

void init_storage(void);


int dosya_bozuk_mu(void);

int load_rooms(Oda odalar[], int max_size);
int load_students(Ogrenci ogrenciler[], int max_size);
int load_faults(Ariza arizalar[], int max_size);
int load_leaves(Izin izinler[], int max_size);


int save_rooms(const Oda odalar[], int count);
int save_students(const Ogrenci ogrenciler[], int count);
int save_faults(const Ariza arizalar[], int count);
int save_leaves(const Izin izinler[], int count);

void generate_next_id(const char *prefix, const void *ilk_id, size_t adim,
                      int count, char *out_id);

#endif
