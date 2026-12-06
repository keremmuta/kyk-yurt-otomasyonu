#ifndef STORAGE_H
#define STORAGE_H

#include <stddef.h>
#include "models.h"

void init_storage(void);

/* Son load_* cagrilarindan birinde oda, ogrenci veya izin dosyasinda bozuk satir /
   limit asimi goruldu mu? Evetse 1 doner; bagimli dosyalari etkileyen islemler
   (senkronizasyon, yazma) bu durumda yapilmamalidir. */
int dosya_bozuk_mu(void);

/* load_* : kayit sayisini dondurur. Bozuk satir ya da limit asimi varsa uyari
   yazar ve o dosya icin save_* engellenir (veri kaybini onlemek icin). */
int load_rooms(Oda odalar[], int max_size);
int load_students(Ogrenci ogrenciler[], int max_size);
int load_faults(Ariza arizalar[], int max_size);
int load_leaves(Izin izinler[], int max_size);

/* save_* : basarida 1, hatada (veya dosya bozuksa) 0 dondurur.
   Once gecici dosyaya yazar, sonra yerine koyar; yarim kalan yazma veriyi bozmaz. */
int save_rooms(const Oda odalar[], int count);
int save_students(const Ogrenci ogrenciler[], int count);
int save_faults(const Ariza arizalar[], int count);
int save_leaves(const Izin izinler[], int count);

/* Mevcut ID'lerin en buyuk sayisinin bir fazlasini uretir (OGR01, OGR02, ...).
   ilk_id : dizinin ilk elemaninin id alani, adim : dizi elemaninin sizeof'u. */
void generate_next_id(const char *prefix, const void *ilk_id, size_t adim,
                      int count, char *out_id);

#endif
