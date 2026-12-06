#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include "models.h"
#include "storage.h"
#include "ariza_rapor.h"

static void satir_al(const char *soru, char *hedef, int boyut) {
    printf("%s", soru);
    if (fgets(hedef, boyut, stdin) == NULL) {
        hedef[0] = '\0';
        return;
    }
    size_t u = strlen(hedef);
    if (u > 0 && hedef[u - 1] == '\n') {
        hedef[--u] = '\0';
    } else {
        int c;
        while ((c = getchar()) != '\n' && c != EOF) { }
    }
    if (u > 0 && hedef[u - 1] == '\r') {
        hedef[--u] = '\0';
    }
    for (char *p = hedef; *p != '\0'; p++) {
        if (*p == '|') *p = ' ';
    }
}

static void buyuk_yap(char *s) {
    for (int i = 0; s[i] != '\0'; i++) {
        s[i] = (char)toupper((unsigned char)s[i]);
    }
}

static int bos_mu(const char *s) {
    if (!s || s[0] == '\0' || strcmp(s, "-") == 0) return 1;
    for (int i = 0; s[i] != '\0'; i++) {
        if (!isspace((unsigned char)s[i])) return 0;
    }
    return 1;
}

static void bugun_tarih(char *hedef, int boyut) {
    time_t t = time(NULL);
    struct tm *tm_info = localtime(&t);
    strftime(hedef, (size_t)boyut, "%Y-%m-%d", tm_info);
}

void ariza_ekle(void) {
    static Ariza arizalar[MAX_FAULTS];
    static Oda odalar[MAX_ROOMS];
    int sayi = load_faults(arizalar, MAX_FAULTS);
    int oda_sayi = load_rooms(odalar, MAX_ROOMS);

    if (sayi >= MAX_FAULTS) {
        printf("Ariza kayit limiti dolu.\n");
        return;
    }

    Ariza yeni;
    generate_next_id("ARZ", sayi, yeni.id);

    satir_al("Ariza Bildirilen Oda No: ", yeni.oda_no, sizeof(yeni.oda_no));
    buyuk_yap(yeni.oda_no);

    int oda_var = 0;
    for (int i = 0; i < oda_sayi; i++) {
        if (strcmp(odalar[i].oda_no, yeni.oda_no) == 0) {
            oda_var = 1;
            break;
        }
    }
    if (!oda_var) {
        printf("Belirtilen oda sistemde kayitli degil.\n");
        return;
    }

    satir_al("Ariza Aciklamasi: ", yeni.aciklama, sizeof(yeni.aciklama));
    if (bos_mu(yeni.aciklama)) {
        printf("Aciklama bos birakilamaz.\n");
        return;
    }

    char secim[16];
    satir_al("Oncelik (1: ACIL, 2: NORMAL): ", secim, sizeof(secim));
    if (atoi(secim) == 1) {
        strcpy(yeni.oncelik, ONCELIK_ACIL);
    } else {
        strcpy(yeni.oncelik, ONCELIK_NORMAL);
    }

    strcpy(yeni.durum, ARIZA_ACIK);
    bugun_tarih(yeni.tarih, sizeof(yeni.tarih));
    strcpy(yeni.cozum_notu, "-");

    arizalar[sayi] = yeni;
    sayi++;

    if (save_faults(arizalar, sayi)) {
        printf("Ariza kaydi olusturuldu. ID: %s\n", yeni.id);
    } else {
        printf("Dosyaya yazma hatasi.\n");
    }
}

void arizalari_listele(void) {
    static Ariza arizalar[MAX_FAULTS];
    int sayi = load_faults(arizalar, MAX_FAULTS);

    printf("\n--- ARIZA LISTESI (ACIL ONCELIKLI) ---\n");
    if (sayi == 0) {
        printf("Kayitli ariza yok.\n");
        return;
    }

    for (int oncelik_tur = 0; oncelik_tur < 2; oncelik_tur++) {
        const char *hedef_oncelik = (oncelik_tur == 0) ? ONCELIK_ACIL : ONCELIK_NORMAL;
        for (int i = 0; i < sayi; i++) {
            if (strcmp(arizalar[i].oncelik, hedef_oncelik) == 0) {
                printf("ID: %s | Oda: %s | Oncelik: %s | Durum: %s | Tarih: %s\n",
                       arizalar[i].id, arizalar[i].oda_no, arizalar[i].oncelik,
                       arizalar[i].durum, arizalar[i].tarih);
                printf("   Aciklama: %s | Cozum Notu: %s\n",
                       arizalar[i].aciklama, arizalar[i].cozum_notu);
            }
        }
    }
}

void ariza_durum_guncelle(void) {
    static Ariza arizalar[MAX_FAULTS];
    int sayi = load_faults(arizalar, MAX_FAULTS);

    char aranan[10];
    satir_al("Guncellenecek Ariza ID (Orn: ARZ01): ", aranan, sizeof(aranan));
    buyuk_yap(aranan);

    for (int i = 0; i < sayi; i++) {
        if (strcmp(arizalar[i].id, aranan) == 0) {
            if (strcmp(arizalar[i].durum, ARIZA_COZULDU) == 0) {
                printf("Bu ariza zaten COZULDU olarak kapatilmis, tekrar degistirilemez.\n");
                return;
            }

            char secim[16];
            satir_al("Yeni Durum (1: ISLEMDE, 2: COZULDU): ", secim, sizeof(secim));
            int s = atoi(secim);

            if (s == 1) {
                strcpy(arizalar[i].durum, ARIZA_ISLEMDE);
            } else if (s == 2) {
                char not_buf[150];
                satir_al("Cozum Notu (Zorunlu): ", not_buf, sizeof(not_buf));
                if (bos_mu(not_buf)) {
                    printf("Cozum notu girilmeden ariza kapatilamaz!\n");
                    return;
                }
                strcpy(arizalar[i].durum, ARIZA_COZULDU);
                strcpy(arizalar[i].cozum_notu, not_buf);
            } else {
                printf("Gecersiz secim.\n");
                return;
            }

            if (save_faults(arizalar, sayi)) {
                printf("Ariza durumu guncellendi.\n");
            }
            return;
        }
    }
    printf("Ariza kaydi bulunamadi.\n");
}

void ozet_rapor_goster(void) {
    static Oda odalar[MAX_ROOMS];
    static Ogrenci ogrenciler[MAX_STUDENTS];
    static Ariza arizalar[MAX_FAULTS];
    static Izin izinler[MAX_LEAVES];

    int oda_sayi = load_rooms(odalar, MAX_ROOMS);
    int ogr_sayi = load_students(ogrenciler, MAX_STUDENTS);
    int arz_sayi = load_faults(arizalar, MAX_FAULTS);
    int izn_sayi = load_leaves(izinler, MAX_LEAVES);

    char bugun[12];
    bugun_tarih(bugun, sizeof(bugun));

    int toplam_kapasite = 0, dolu_yatak = 0;
    for (int i = 0; i < oda_sayi; i++) {
        toplam_kapasite += odalar[i].kapasite;
        dolu_yatak += odalar[i].mevcut_kisi;
    }

    int yurtta = 0, izinde = 0;
    for (int i = 0; i < ogr_sayi; i++) {
        if (strcmp(ogrenciler[i].durum, OGR_YURTTA) == 0) yurtta++;
        else if (strcmp(ogrenciler[i].durum, OGR_IZINDE) == 0) izinde++;
    }

    int acik_ariza = 0, acik_acil = 0, islemde_ariza = 0, cozulen_ariza = 0;
    for (int i = 0; i < arz_sayi; i++) {
        if (strcmp(arizalar[i].durum, ARIZA_ACIK) == 0) {
            acik_ariza++;
            if (strcmp(arizalar[i].oncelik, ONCELIK_ACIL) == 0) acik_acil++;
        } else if (strcmp(arizalar[i].durum, ARIZA_ISLEMDE) == 0) {
            islemde_ariza++;
        } else if (strcmp(arizalar[i].durum, ARIZA_COZULDU) == 0) {
            cozulen_ariza++;
        }
    }

    int bekleyen_izin = 0, aktif_izin = 0, geciken_izin = 0;
    for (int i = 0; i < izn_sayi; i++) {
        if (strcmp(izinler[i].durum, IZIN_BEKLEMEDE) == 0) bekleyen_izin++;
        else if (strcmp(izinler[i].durum, IZIN_ONAYLANDI) == 0) aktif_izin++;
        else if (strcmp(izinler[i].durum, IZIN_GECIKTI) == 0) geciken_izin++;
    }

    printf("\n=========================================\n");
    printf("   YURT GUNLUK OZET RAPORU (%s)\n", bugun);
    printf("=========================================\n");
    printf("Toplam Oda      : %d | Kapasite: %d/%d\n", oda_sayi, dolu_yatak, toplam_kapasite);
    printf("Toplam Ogrenci  : %d (Yurtta: %d, Izinde: %d)\n", ogr_sayi, yurtta, izinde);
    printf("Arizalar        : Toplam %d (Acik: %d [%d ACIL], Islemde: %d, Cozuldu: %d)\n",
           arz_sayi, acik_ariza, acik_acil, islemde_ariza, cozulen_ariza);
    printf("Izinler         : Toplam %d (Bekleyen: %d, Aktif: %d, Geciken: %d)\n",
           izn_sayi, bekleyen_izin, aktif_izin, geciken_izin);
    printf("=========================================\n");
}
