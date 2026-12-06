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
#include "utils.h"

/* =========================================================================
   YARDIMCI FONKSIYONLAR
   ========================================================================= */

enum { D_ODA, D_OGR, D_ARZ, D_IZN, D_SAYI };

/* Son okumada dosyada bozuk satir / limit asimi goruldu mu? Goruldiyse
   save_* o dosyanin ustune yazmaz; boylece bozuk satirlar sessizce silinmez. */
static int dosya_bozuk[D_SAYI];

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

static void bozuk_satir_bildir(const char *yol, int satir_no) {
    printf("[UYARI] %s dosyasinda %d. satir bozuk, atlandi.\n", yol, satir_no);
}

static void dosya_durumu_isle(int idx, const char *yol, int bozuk, int tasti) {
    dosya_bozuk[idx] = (bozuk > 0 || tasti) ? 1 : 0;
    if (tasti) {
        printf("[UYARI] %s dosyasi program limitinden fazla kayit iceriyor.\n", yol);
    }
    if (dosya_bozuk[idx]) {
        printf("[UYARI] %s icin kayit islemleri durduruldu. Dosyayi elle duzeltin.\n", yol);
    }
}

/* Gecici dosyaya yaz -> basariliysa asil dosyanin yerine koy */
static FILE *yaz_ac(int idx, const char *yol, char *tmp, size_t tmp_boyut) {
    if (dosya_bozuk[idx]) return NULL;
    snprintf(tmp, tmp_boyut, "%s.tmp", yol);
    return fopen(tmp, "w");
}

static int yaz_kapat(FILE *fp, const char *tmp, const char *yol) {
    int hata = ferror(fp);
    if (fclose(fp) != 0) hata = 1;
    if (hata) {
        remove(tmp);
        return 0;
    }
#ifdef _WIN32
    remove(yol);   /* Windows'ta rename mevcut dosyanin ustune yazmaz */
#endif
    if (rename(tmp, yol) != 0) {
        remove(tmp);
        return 0;
    }
    return 1;
}

/* =========================================================================
   GENEL DEPOLAMA VE ID ISLEMLERI
   ========================================================================= */

int dosya_bozuk_mu(void) {
    return dosya_bozuk[D_ODA] || dosya_bozuk[D_OGR] || dosya_bozuk[D_IZN];
}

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

void generate_next_id(const char *prefix, const void *ilk_id, size_t adim,
                      int count, char *out_id) {
    int en_buyuk = 0;
    size_t pl = strlen(prefix);
    const char *p = (const char *)ilk_id;

    for (int i = 0; i < count; i++, p += adim) {
        if (strncmp(p, prefix, pl) == 0) {
            int n = atoi(p + pl);
            if (n > en_buyuk) en_buyuk = n;
        }
    }
    char tmp[48];
    snprintf(tmp, sizeof(tmp), "%s%02d", prefix, en_buyuk + 1);
    size_t n = strlen(tmp);
    if (n > 9) n = 9;               /* id[10] alanina sigsin */
    memcpy(out_id, tmp, n);
    out_id[n] = '\0';
}

/* =========================================================================
   ODA ISLEMLERI
   ========================================================================= */

int load_rooms(Oda odalar[], int max_size) {
    dosya_bozuk[D_ODA] = 0;
    FILE *fp = fopen(FILE_ROOMS, "r");
    if (!fp) return 0;

    int count = 0, satir_no = 0, bozuk = 0, tasti = 0;
    char line[256];

    while (fgets(line, sizeof(line), fp)) {
        satir_no++;
        trim_newline(line);
        if (line[0] == '\0') continue;
        if (count >= max_size) { tasti = 1; break; }

        char *f[4];
        int kap, mevcut;
        if (split_pipe(line, f, 4) != 4 ||
            !sayi_oku(f[1], 1, 1000000, &kap) ||
            !sayi_oku(f[2], 0, 1000000, &mevcut)) {
            bozuk_satir_bildir(FILE_ROOMS, satir_no);
            bozuk++;
            continue;
        }

        safe_copy(odalar[count].oda_no, sizeof(odalar[count].oda_no), f[0]);
        odalar[count].kapasite    = kap;
        odalar[count].mevcut_kisi = mevcut;
        safe_copy(odalar[count].durum, sizeof(odalar[count].durum), f[3]);
        count++;
    }

    fclose(fp);
    dosya_durumu_isle(D_ODA, FILE_ROOMS, bozuk, tasti);
    return count;
}

int save_rooms(const Oda odalar[], int count) {
    char tmp[64];
    FILE *fp = yaz_ac(D_ODA, FILE_ROOMS, tmp, sizeof(tmp));
    if (!fp) return 0;

    for (int i = 0; i < count; i++) {
        fprintf(fp, "%s|%d|%d|%s\n",
                odalar[i].oda_no,
                odalar[i].kapasite,
                odalar[i].mevcut_kisi,
                odalar[i].durum);
    }
    return yaz_kapat(fp, tmp, FILE_ROOMS);
}

/* =========================================================================
   OGRENCI ISLEMLERI
   ========================================================================= */

int load_students(Ogrenci ogrenciler[], int max_size) {
    dosya_bozuk[D_OGR] = 0;
    FILE *fp = fopen(FILE_STUDENTS, "r");
    if (!fp) return 0;

    int count = 0, satir_no = 0, bozuk = 0, tasti = 0;
    char line[512];

    while (fgets(line, sizeof(line), fp)) {
        satir_no++;
        trim_newline(line);
        if (line[0] == '\0') continue;
        if (count >= max_size) { tasti = 1; break; }

        char *f[6];
        if (split_pipe(line, f, 6) != 6) {
            bozuk_satir_bildir(FILE_STUDENTS, satir_no);
            bozuk++;
            continue;
        }

        safe_copy(ogrenciler[count].id,       sizeof(ogrenciler[count].id),       f[0]);
        safe_copy(ogrenciler[count].ad_soyad, sizeof(ogrenciler[count].ad_soyad), f[1]);
        safe_copy(ogrenciler[count].tc_no,    sizeof(ogrenciler[count].tc_no),    f[2]);
        safe_copy(ogrenciler[count].telefon,  sizeof(ogrenciler[count].telefon),  f[3]);
        safe_copy(ogrenciler[count].oda_no,   sizeof(ogrenciler[count].oda_no),   f[4]);
        safe_copy(ogrenciler[count].durum,    sizeof(ogrenciler[count].durum),    f[5]);
        count++;
    }

    fclose(fp);
    dosya_durumu_isle(D_OGR, FILE_STUDENTS, bozuk, tasti);
    return count;
}

int save_students(const Ogrenci ogrenciler[], int count) {
    char tmp[64];
    FILE *fp = yaz_ac(D_OGR, FILE_STUDENTS, tmp, sizeof(tmp));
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
    return yaz_kapat(fp, tmp, FILE_STUDENTS);
}

/* =========================================================================
   ARIZA ISLEMLERI
   ========================================================================= */

int load_faults(Ariza arizalar[], int max_size) {
    dosya_bozuk[D_ARZ] = 0;
    FILE *fp = fopen(FILE_FAULTS, "r");
    if (!fp) return 0;

    int count = 0, satir_no = 0, bozuk = 0, tasti = 0;
    char line[1024];

    while (fgets(line, sizeof(line), fp)) {
        satir_no++;
        trim_newline(line);
        if (line[0] == '\0') continue;
        if (count >= max_size) { tasti = 1; break; }

        char *f[7];
        if (split_pipe(line, f, 7) != 7) {
            bozuk_satir_bildir(FILE_FAULTS, satir_no);
            bozuk++;
            continue;
        }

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
    dosya_durumu_isle(D_ARZ, FILE_FAULTS, bozuk, tasti);
    return count;
}

int save_faults(const Ariza arizalar[], int count) {
    char tmp[64];
    FILE *fp = yaz_ac(D_ARZ, FILE_FAULTS, tmp, sizeof(tmp));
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
    return yaz_kapat(fp, tmp, FILE_FAULTS);
}

/* =========================================================================
   IZIN ISLEMLERI
   ========================================================================= */

int load_leaves(Izin izinler[], int max_size) {
    dosya_bozuk[D_IZN] = 0;
    FILE *fp = fopen(FILE_LEAVES, "r");
    if (!fp) return 0;

    int count = 0, satir_no = 0, bozuk = 0, tasti = 0;
    char line[512];

    while (fgets(line, sizeof(line), fp)) {
        satir_no++;
        trim_newline(line);
        if (line[0] == '\0') continue;
        if (count >= max_size) { tasti = 1; break; }

        char *f[6];
        if (split_pipe(line, f, 6) != 6) {
            bozuk_satir_bildir(FILE_LEAVES, satir_no);
            bozuk++;
            continue;
        }

        safe_copy(izinler[count].id,           sizeof(izinler[count].id),           f[0]);
        safe_copy(izinler[count].ogrenci_id,   sizeof(izinler[count].ogrenci_id),   f[1]);
        safe_copy(izinler[count].baslangic,    sizeof(izinler[count].baslangic),    f[2]);
        safe_copy(izinler[count].bitis,        sizeof(izinler[count].bitis),        f[3]);
        safe_copy(izinler[count].donus_tarihi, sizeof(izinler[count].donus_tarihi), f[4]);
        safe_copy(izinler[count].durum,        sizeof(izinler[count].durum),        f[5]);
        count++;
    }

    fclose(fp);
    dosya_durumu_isle(D_IZN, FILE_LEAVES, bozuk, tasti);
    return count;
}

int save_leaves(const Izin izinler[], int count) {
    char tmp[64];
    FILE *fp = yaz_ac(D_IZN, FILE_LEAVES, tmp, sizeof(tmp));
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
    return yaz_kapat(fp, tmp, FILE_LEAVES);
}
