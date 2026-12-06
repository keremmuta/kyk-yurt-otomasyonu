#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <direct.h>
#define MKDIR(dir) _mkdir(dir)
#else
#include <sys/stat.h>
#include <sys/types.h>
#define MKDIR(dir) mkdir(dir, 0777)
#endif
#include "storage.h"

/* =========================================================================
   YARDIMCI FONKSIYONLAR
   ========================================================================= */

static void trim_newline(char *s) {
    if (!s) return;
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r')) {
        s[--len] = '\0';
    }
}

static void safe_copy(char *dst, size_t dst_size, const char *src) {
    if (!dst || dst_size == 0) return;
    if (!src) {
        dst[0] = '\0';
        return;
    }
    strncpy(dst, src, dst_size - 1);
    dst[dst_size - 1] = '\0';
}

static int split_pipe(char *line, char *fields[], int max_fields) {
    int n = 0;
    char *p = line;

    while (n < max_fields) {
        fields[n++] = p;
        char *bar = strchr(p, '|');
        if (!bar) break;
        *bar = '\0';
        p = bar + 1;
    }
    return n;
}

static const char *or_dash(const char *s) {
    return (s && s[0] != '\0') ? s : "-";
}

/* =========================================================================
   GENEL DEPOLAMA VE ID ISLEMLERI
   ========================================================================= */

void init_storage(void) {
    MKDIR("data");

    const char *files[] = {
        FILE_ROOMS,
        FILE_STUDENTS,
        FILE_FAULTS,
        FILE_LEAVES
    };

    for (int i = 0; i < 4; i++) {
        FILE *fp = fopen(files[i], "a");
        if (fp) fclose(fp);
    }
}

void generate_next_id(const char *prefix, int count, char *out_id) {
    sprintf(out_id, "%s%02d", prefix, count + 1);
}

/* =========================================================================
   ODA ISLEMLERI
   ========================================================================= */

int load_rooms(Oda odalar[], int max_size) {
    FILE *fp = fopen(FILE_ROOMS, "r");
    if (!fp) return 0;

    int count = 0;
    char line[256];

    while (count < max_size && fgets(line, sizeof(line), fp)) {
        trim_newline(line);
        if (line[0] == '\0') continue;

        char *f[4];
        if (split_pipe(line, f, 4) != 4) continue;

        safe_copy(odalar[count].oda_no, sizeof(odalar[count].oda_no), f[0]);
        odalar[count].kapasite    = atoi(f[1]);
        odalar[count].mevcut_kisi = atoi(f[2]);
        safe_copy(odalar[count].durum,  sizeof(odalar[count].durum),  f[3]);
        count++;
    }

    fclose(fp);
    return count;
}

int save_rooms(const Oda odalar[], int count) {
    FILE *fp = fopen(FILE_ROOMS, "w");
    if (!fp) return 0;

    for (int i = 0; i < count; i++) {
        fprintf(fp, "%s|%d|%d|%s\n",
                odalar[i].oda_no,
                odalar[i].kapasite,
                odalar[i].mevcut_kisi,
                odalar[i].durum);
    }

    fclose(fp);
    return 1;
}

/* =========================================================================
   OGRENCI ISLEMLERI
   ========================================================================= */

int load_students(Ogrenci ogrenciler[], int max_size) {
    FILE *fp = fopen(FILE_STUDENTS, "r");
    if (!fp) return 0;

    int count = 0;
    char line[512];

    while (count < max_size && fgets(line, sizeof(line), fp)) {
        trim_newline(line);
        if (line[0] == '\0') continue;

        char *f[6];
        if (split_pipe(line, f, 6) != 6) continue;

        safe_copy(ogrenciler[count].id,       sizeof(ogrenciler[count].id),       f[0]);
        safe_copy(ogrenciler[count].ad_soyad, sizeof(ogrenciler[count].ad_soyad), f[1]);
        safe_copy(ogrenciler[count].tc_no,    sizeof(ogrenciler[count].tc_no),    f[2]);
        safe_copy(ogrenciler[count].telefon,  sizeof(ogrenciler[count].telefon),  f[3]);
        safe_copy(ogrenciler[count].oda_no,   sizeof(ogrenciler[count].oda_no),   f[4]);
        safe_copy(ogrenciler[count].durum,    sizeof(ogrenciler[count].durum),    f[5]);
        count++;
    }

    fclose(fp);
    return count;
}

int save_students(const Ogrenci ogrenciler[], int count) {
    FILE *fp = fopen(FILE_STUDENTS, "w");
    if (!fp) return 0;

    for (int i = 0; i < count; i++) {
        fprintf(fp, "%s|%s|%s|%s|%s|%s\n",
                ogrenciler[i].id,
                ogrenciler[i].ad_soyad,
                ogrenciler[i].tc_no,
                ogrenciler[i].telefon,
                or_dash(ogrenciler[i].oda_no),
                ogrenciler[i].durum);
    }

    fclose(fp);
    return 1;
}

/* =========================================================================
   ARIZA ISLEMLERI
   ========================================================================= */

int load_faults(Ariza arizalar[], int max_size) {
    FILE *fp = fopen(FILE_FAULTS, "r");
    if (!fp) return 0;

    int count = 0;
    char line[1024];

    while (count < max_size && fgets(line, sizeof(line), fp)) {
        trim_newline(line);
        if (line[0] == '\0') continue;

        char *f[7];
        if (split_pipe(line, f, 7) != 7) continue;

        safe_copy(arizalar[count].id,         sizeof(arizalar[count].id),         f[0]);
        safe_copy(arizalar[count].oda_no,     sizeof(arizalar[count].oda_no),     f[1]);
        safe_copy(arizalar[count].aciklama,   sizeof(arizalar[count].aciklama),   f[2]);
        safe_copy(arizalar[count].oncelik,    sizeof(arizalar[count].oncelik),    f[3]);
        safe_copy(arizalar[count].durum,      sizeof(arizalar[count].durum),      f[4]);
        safe_copy(arizalar[count].tarih,      sizeof(arizalar[count].tarih),      f[5]);
        safe_copy(arizalar[count].cozum_notu, sizeof(arizalar[count].cozum_notu), f[6]);
        count++;
    }

    fclose(fp);
    return count;
}

int save_faults(const Ariza arizalar[], int count) {
    FILE *fp = fopen(FILE_FAULTS, "w");
    if (!fp) return 0;

    for (int i = 0; i < count; i++) {
        fprintf(fp, "%s|%s|%s|%s|%s|%s|%s\n",
                arizalar[i].id,
                arizalar[i].oda_no,
                arizalar[i].aciklama,
                arizalar[i].oncelik,
                arizalar[i].durum,
                arizalar[i].tarih,
                or_dash(arizalar[i].cozum_notu));
    }

    fclose(fp);
    return 1;
}

/* =========================================================================
   IZIN ISLEMLERI
   ========================================================================= */

int load_leaves(Izin izinler[], int max_size) {
    FILE *fp = fopen(FILE_LEAVES, "r");
    if (!fp) return 0;

    int count = 0;
    char line[512];

    while (count < max_size && fgets(line, sizeof(line), fp)) {
        trim_newline(line);
        if (line[0] == '\0') continue;

        char *f[6];
        if (split_pipe(line, f, 6) != 6) continue;

        safe_copy(izinler[count].id,           sizeof(izinler[count].id),           f[0]);
        safe_copy(izinler[count].ogrenci_id,   sizeof(izinler[count].ogrenci_id),   f[1]);
        safe_copy(izinler[count].baslangic,    sizeof(izinler[count].baslangic),    f[2]);
        safe_copy(izinler[count].bitis,        sizeof(izinler[count].bitis),        f[3]);
        safe_copy(izinler[count].donus_tarihi, sizeof(izinler[count].donus_tarihi), f[4]);
        safe_copy(izinler[count].durum,        sizeof(izinler[count].durum),        f[5]);
        count++;
    }

    fclose(fp);
    return count;
}

int save_leaves(const Izin izinler[], int count) {
    FILE *fp = fopen(FILE_LEAVES, "w");
    if (!fp) return 0;

    for (int i = 0; i < count; i++) {
        fprintf(fp, "%s|%s|%s|%s|%s|%s\n",
                izinler[i].id,
                izinler[i].ogrenci_id,
                izinler[i].baslangic,
                izinler[i].bitis,
                or_dash(izinler[i].donus_tarihi),
                izinler[i].durum);
    }

    fclose(fp);
    return 1;
}
