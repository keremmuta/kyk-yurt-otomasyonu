#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "models.h"
#include "storage.h"
#include "utils.h"
#include "ogrenci_izin.h"
#include "ariza_rapor.h"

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
    memset(&yeni, 0, sizeof(yeni));
    generate_next_id("ARZ", arizalar[0].id, sizeof(arizalar[0]), sayi, yeni.id);

    char oda[16];
    if (!satir_al("Ariza Bildirilen Oda No: ", oda, sizeof(oda))) return;
    buyuk_yap(oda);

    int oda_var = 0;
    for (int i = 0; i < oda_sayi; i++) {
        if (strcmp(odalar[i].oda_no, oda) == 0) {
            oda_var = 1;
            break;
        }
    }
    if (!oda_var) {
        printf("Belirtilen oda sistemde kayitli degil.\n");
        return;
    }
    strcpy(yeni.oda_no, oda);

    if (!satir_al("Ariza Aciklamasi: ", yeni.aciklama, sizeof(yeni.aciklama))) return;
    if (bos_mu(yeni.aciklama)) {
        printf("Aciklama bos birakilamaz.\n");
        return;
    }

    char secim[16];
    int s;
    if (!satir_al("Oncelik (1: ACIL, 2: NORMAL): ", secim, sizeof(secim))) return;
    if (!sayi_oku(secim, 1, 2, &s)) {
        printf("Gecersiz oncelik. 1 (ACIL) veya 2 (NORMAL) girin.\n");
        return;
    }
    strcpy(yeni.oncelik, (s == 1) ? ONCELIK_ACIL : ONCELIK_NORMAL);

    strcpy(yeni.durum, ARIZA_ACIK);
    bugun_str(yeni.tarih, sizeof(yeni.tarih));
    strcpy(yeni.cozum_notu, "-");

    arizalar[sayi++] = yeni;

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

    char secim[16], oda_filtre[16] = "";
    int filtre;
    if (!satir_al("Filtre (1: Hepsi, 2: Cozulmemis, 3: Oda no ile) [1]: ", secim, sizeof(secim))) return;
    if (secim[0] == '\0') {
        filtre = 1;
    } else if (!sayi_oku(secim, 1, 3, &filtre)) {
        printf("Gecersiz secim.\n");
        return;
    }
    if (filtre == 3) {
        if (!satir_al("Oda No: ", oda_filtre, sizeof(oda_filtre))) return;
        buyuk_yap(oda_filtre);
    }

    int gosterilen = 0;
    /* Sira: ACIL, NORMAL, sonra (elle bozulmus) taninmayan oncelikli kayitlar */
    for (int oncelik_tur = 0; oncelik_tur < 3; oncelik_tur++) {
        for (int i = 0; i < sayi; i++) {
            int acil   = strcmp(arizalar[i].oncelik, ONCELIK_ACIL) == 0;
            int normal = strcmp(arizalar[i].oncelik, ONCELIK_NORMAL) == 0;
            if (oncelik_tur == 0 && !acil) continue;
            if (oncelik_tur == 1 && !normal) continue;
            if (oncelik_tur == 2 && (acil || normal)) continue;
            if (filtre == 2 && strcmp(arizalar[i].durum, ARIZA_COZULDU) == 0) continue;
            if (filtre == 3 && strcmp(arizalar[i].oda_no, oda_filtre) != 0) continue;

            printf("ID: %s | Oda: %s | Oncelik: %s | Durum: %s | Tarih: %s\n",
                   arizalar[i].id, arizalar[i].oda_no, arizalar[i].oncelik,
                   arizalar[i].durum, arizalar[i].tarih);
            printf("   Aciklama: %s | Cozum Notu: %s\n",
                   arizalar[i].aciklama, arizalar[i].cozum_notu);
            gosterilen++;
        }
    }
    if (gosterilen == 0) printf("Eslesen ariza yok.\n");
}

void ariza_durum_guncelle(void) {
    static Ariza arizalar[MAX_FAULTS];
    int sayi = load_faults(arizalar, MAX_FAULTS);

    char aranan[16];
    if (!satir_al("Guncellenecek Ariza ID (Orn: ARZ01): ", aranan, sizeof(aranan))) return;
    buyuk_yap(aranan);

    for (int i = 0; i < sayi; i++) {
        if (strcmp(arizalar[i].id, aranan) != 0) continue;

        if (strcmp(arizalar[i].durum, ARIZA_COZULDU) == 0) {
            printf("Bu ariza zaten COZULDU olarak kapatilmis, tekrar degistirilemez.\n");
            return;
        }

        char secim[16];
        int s;
        if (!satir_al("Yeni Durum (1: ISLEMDE, 2: COZULDU): ", secim, sizeof(secim))) return;
        if (!sayi_oku(secim, 1, 2, &s)) {
            printf("Gecersiz secim.\n");
            return;
        }

        if (s == 1) {
            if (strcmp(arizalar[i].durum, ARIZA_ISLEMDE) == 0) {
                printf("Ariza zaten ISLEMDE.\n");
                return;
            }
            strcpy(arizalar[i].durum, ARIZA_ISLEMDE);
        } else {
            char not_buf[150];
            if (!satir_al("Cozum Notu (Zorunlu): ", not_buf, sizeof(not_buf))) return;
            if (bos_mu(not_buf)) {
                printf("Cozum notu girilmeden ariza kapatilamaz!\n");
                return;
            }
            strcpy(arizalar[i].durum, ARIZA_COZULDU);
            strcpy(arizalar[i].cozum_notu, not_buf);
        }

        if (save_faults(arizalar, sayi)) {
            printf("Ariza durumu guncellendi.\n");
        } else {
            printf("Dosya kayit hatasi.\n");
        }
        return;
    }
    printf("Ariza kaydi bulunamadi.\n");
}

void ozet_rapor_goster(void) {
    static Oda odalar[MAX_ROOMS];
    static Ogrenci ogrenciler[MAX_STUDENTS];
    static Ariza arizalar[MAX_FAULTS];
    static Izin izinler[MAX_LEAVES];

    durumlari_senkronla();   /* rapor tarihe gore guncel durumlarla uretilsin */

    int oda_sayi = load_rooms(odalar, MAX_ROOMS);
    int ogr_sayi = load_students(ogrenciler, MAX_STUDENTS);
    int arz_sayi = load_faults(arizalar, MAX_FAULTS);
    int izn_sayi = load_leaves(izinler, MAX_LEAVES);

    char bugun[12];
    bugun_str(bugun, sizeof(bugun));

    int toplam_kapasite = 0, dolu_yatak = 0;
    for (int i = 0; i < oda_sayi; i++) {
        toplam_kapasite += odalar[i].kapasite;
        dolu_yatak += odalar[i].mevcut_kisi;
    }

    int yurtta = 0, izinde = 0, ayrilan = 0;
    for (int i = 0; i < ogr_sayi; i++) {
        if (strcmp(ogrenciler[i].durum, OGR_YURTTA) == 0) yurtta++;
        else if (strcmp(ogrenciler[i].durum, OGR_IZINDE) == 0) izinde++;
        else if (strcmp(ogrenciler[i].durum, OGR_AYRILDI) == 0) ayrilan++;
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

    int bekleyen_izin = 0, onayli_izin = 0, geciken_izin = 0;
    for (int i = 0; i < izn_sayi; i++) {
        if (strcmp(izinler[i].durum, IZIN_BEKLEMEDE) == 0) bekleyen_izin++;
        else if (strcmp(izinler[i].durum, IZIN_ONAYLANDI) == 0) onayli_izin++;
        else if (strcmp(izinler[i].durum, IZIN_GECIKTI) == 0) geciken_izin++;
    }

    printf("\n=========================================\n");
    printf("   YURT GUNLUK OZET RAPORU (%s)\n", bugun);
    printf("=========================================\n");
    printf("Toplam Oda      : %d | Doluluk: %d/%d\n", oda_sayi, dolu_yatak, toplam_kapasite);
    printf("Ogrenci         : %d yurtta kayitli (Yurtta: %d, Izinde: %d) | Ayrilan: %d\n",
           yurtta + izinde, yurtta, izinde, ayrilan);
    printf("Arizalar        : Toplam %d (Acik: %d [%d ACIL], Islemde: %d, Cozuldu: %d)\n",
           arz_sayi, acik_ariza, acik_acil, islemde_ariza, cozulen_ariza);
    printf("Izinler         : Toplam %d (Bekleyen: %d, Onayli: %d, Geciken: %d)\n",
           izn_sayi, bekleyen_izin, onayli_izin, geciken_izin);
    printf("=========================================\n");
}
