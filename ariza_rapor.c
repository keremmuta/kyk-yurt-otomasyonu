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
    if (fgets(hedef, boyut, stdin) != NULL) {
        size_t u = strlen(hedef);
        while (u > 0 && (hedef[u - 1] == '\n' || hedef[u - 1] == '\r')) {
            hedef[--u] = '\0';
        }
    } else {
        hedef[0] = '\0';
    }
}

static void buyuk_yap(char *s) {
    for (int i = 0; s[i] != '\0'; i++) {
        s[i] = (char)toupper((unsigned char)s[i]);
    }
}

static int bos_mu(const char *s) {
    if (!s || s[0] == '\0' || strcmp(s, "-") == 0) {
        return 1;
    }
    for (int i = 0; s[i] != '\0'; i++) {
        if (!isspace((unsigned char)s[i])) {
            return 0;
        }
    }
    return 1;
}

static void bugun_tarih(char *hedef, int boyut) {
    time_t t = time(NULL);
    struct tm *tm_info = localtime(&t);
    strftime(hedef, (size_t)boyut, "%Y-%m-%d", tm_info);
}

void ariza_ekle(void) {
    Ariza liste[MAX_FAULTS];
    int sayi = load_faults(liste, MAX_FAULTS);
    if (sayi >= MAX_FAULTS) {
        printf("Ariza kayit limiti dolu.\n");
        return;
    }

    Ariza yeni;
    generate_next_id("ARZ", sayi, yeni.id);

    satir_al("Oda no: ", yeni.oda_no, sizeof(yeni.oda_no));
    buyuk_yap(yeni.oda_no);
    if (bos_mu(yeni.oda_no)) {
        printf("Oda numarasi bos olamaz.\n");
        return;
    }

    satir_al("Ariza aciklamasi: ", yeni.aciklama, sizeof(yeni.aciklama));
    if (bos_mu(yeni.aciklama)) {
        printf("Aciklama bos olamaz.\n");
        return;
    }

    satir_al("Oncelik (ACIL / NORMAL): ", yeni.oncelik, sizeof(yeni.oncelik));
    buyuk_yap(yeni.oncelik);
    if (strcmp(yeni.oncelik, ONCELIK_ACIL) != 0 && strcmp(yeni.oncelik, ONCELIK_NORMAL) != 0) {
        strcpy(yeni.oncelik, ONCELIK_NORMAL);
    }

    strcpy(yeni.durum, ARIZA_ACIK);
    bugun_tarih(yeni.tarih, sizeof(yeni.tarih));
    strcpy(yeni.cozum_notu, "-");

    liste[sayi] = yeni;
    sayi++;

    if (save_faults(liste, sayi)) {
        printf("Ariza kaydedildi. ID: %s\n", yeni.id);
    } else {
        printf("Dosyaya yazma hatasi.\n");
    }
}

void arizalari_listele(void) {
    Ariza liste[MAX_FAULTS];
    int sayi = load_faults(liste, MAX_FAULTS);

    if (sayi == 0) {
        printf("Kayitli ariza bulunmuyor.\n");
        return;
    }

    printf("\n--- ARIZA LISTESI ---\n");
    for (int i = 0; i < sayi; i++) {
        if (strcmp(liste[i].oncelik, ONCELIK_ACIL) == 0) {
            printf("ID: %s | Oda: %s | Oncelik: %s | Durum: %s | Tarih: %s\n",
                   liste[i].id, liste[i].oda_no, liste[i].oncelik, liste[i].durum, liste[i].tarih);
            printf("  Aciklama: %s\n", liste[i].aciklama);
            printf("  Cozum Notu: %s\n", liste[i].cozum_notu);
        }
    }

    for (int i = 0; i < sayi; i++) {
        if (strcmp(liste[i].oncelik, ONCELIK_ACIL) != 0) {
            printf("ID: %s | Oda: %s | Oncelik: %s | Durum: %s | Tarih: %s\n",
                   liste[i].id, liste[i].oda_no, liste[i].oncelik, liste[i].durum, liste[i].tarih);
            printf("  Aciklama: %s\n", liste[i].aciklama);
            printf("  Cozum Notu: %s\n", liste[i].cozum_notu);
        }
    }
}

void ariza_durum_guncelle(void) {
    Ariza liste[MAX_FAULTS];
    int sayi = load_faults(liste, MAX_FAULTS);
    if (sayi == 0) {
        printf("Guncellenecek ariza yok.\n");
        return;
    }

    char aranan[10];
    satir_al("Ariza ID girin: ", aranan, sizeof(aranan));
    buyuk_yap(aranan);

    int idx = -1;
    for (int i = 0; i < sayi; i++) {
        if (strcmp(liste[i].id, aranan) == 0) {
            idx = i;
            break;
        }
    }

    if (idx == -1) {
        printf("Ariza bulunamadi.\n");
        return;
    }

    char yeni_durum[15];
    satir_al("Yeni durum (ACIK / ISLEMDE / COZULDU): ", yeni_durum, sizeof(yeni_durum));
    buyuk_yap(yeni_durum);

    if (strcmp(yeni_durum, ARIZA_ACIK) != 0 &&
        strcmp(yeni_durum, ARIZA_ISLEMDE) != 0 &&
        strcmp(yeni_durum, ARIZA_COZULDU) != 0) {
        printf("Gecersiz durum.\n");
        return;
    }

    if (strcmp(yeni_durum, ARIZA_COZULDU) == 0) {
        char not_buf[150];
        satir_al("Cozum notu girin: ", not_buf, sizeof(not_buf));
        if (bos_mu(not_buf)) {
            printf("Cozum notu yazilmadan ariza kapatilamaz.\n");
            return;
        }
        strcpy(liste[idx].cozum_notu, not_buf);
    }

    strcpy(liste[idx].durum, yeni_durum);
    if (save_faults(liste, sayi)) {
        printf("Durum guncellendi.\n");
    } else {
        printf("Kaydetme hatasi.\n");
    }
}

void ozet_rapor_goster(void) {
    Oda odalar[MAX_ROOMS];
    Ogrenci ogrenciler[MAX_STUDENTS];
    Ariza arizalar[MAX_FAULTS];
    Izin izinler[MAX_LEAVES];

    int oda_say = load_rooms(odalar, MAX_ROOMS);
    int ogr_say = load_students(ogrenciler, MAX_STUDENTS);
    int arz_say = load_faults(arizalar, MAX_FAULTS);
    int izn_say = load_leaves(izinler, MAX_LEAVES);

    int toplam_kapasite = 0;
    int toplam_kisi = 0;
    int musait_oda = 0;
    for (int i = 0; i < oda_say; i++) {
        toplam_kapasite += odalar[i].kapasite;
        toplam_kisi += odalar[i].mevcut_kisi;
        if (strcmp(odalar[i].durum, ODA_MUSAIT) == 0) {
            musait_oda++;
        }
    }

    int yurtta_ogr = 0;
    int izinde_ogr = 0;
    for (int i = 0; i < ogr_say; i++) {
        if (strcmp(ogrenciler[i].durum, OGR_IZINDE) == 0) {
            izinde_ogr++;
        } else {
            yurtta_ogr++;
        }
    }

    int acik_arz = 0;
    int acil_arz = 0;
    int cozulmus_arz = 0;
    for (int i = 0; i < arz_say; i++) {
        if (strcmp(arizalar[i].durum, ARIZA_COZULDU) == 0) {
            cozulmus_arz++;
        } else {
            acik_arz++;
            if (strcmp(arizalar[i].oncelik, ONCELIK_ACIL) == 0) {
                acil_arz++;
            }
        }
    }

    int geciken_izin = 0;
    int onayli_izin = 0;
    for (int i = 0; i < izn_say; i++) {
        if (strcmp(izinler[i].durum, IZIN_GECIKTI) == 0) {
            geciken_izin++;
        } else if (strcmp(izinler[i].durum, IZIN_ONAYLANDI) == 0) {
            onayli_izin++;
        }
    }

    printf("\n=== YURT OZET RAPORU ===\n");
    printf("Odalar: %d oda | Doluluk: %d/%d | Musait oda: %d\n",
           oda_say, toplam_kisi, toplam_kapasite, musait_oda);
    printf("Ogrenciler: %d toplam | Yurtta: %d | Izinde: %d\n",
           ogr_say, yurtta_ogr, izinde_ogr);
    printf("Arizalar: %d acik (%d ACIL) | %d cozuldu\n",
           acik_arz, acil_arz, cozulmus_arz);
    printf("Izinler: %d onayli | %d gecikti\n",
           onayli_izin, geciken_izin);
}
