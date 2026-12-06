#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include "models.h"
#include "storage.h"
#include "ogrenci_izin.h"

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

static int tarih_gun_cevir(const char *tarih, long *gun) {
    int y, m, d;
    char ekstra;
    if (sscanf(tarih, "%4d-%2d-%2d%c", &y, &m, &d, &ekstra) != 3) return 0;
    if (y < 1900 || m < 1 || m > 12 || d < 1 || d > 31) return 0;

    struct tm deger = {0};
    deger.tm_year = y - 1900;
    deger.tm_mon = m - 1;
    deger.tm_mday = d;
    deger.tm_isdst = -1;

    time_t damga = mktime(&deger);
    if (damga == (time_t)-1 ||
        deger.tm_year != y - 1900 ||
        deger.tm_mon != m - 1 ||
        deger.tm_mday != d) return 0;

    *gun = (long)(damga / 86400);
    return 1;
}

static long bugun_gun(void) {
    time_t simdi = time(NULL);
    struct tm *yerel = localtime(&simdi);
    if (!yerel) return -1;
    struct tm bugun = *yerel;
    bugun.tm_hour = 0;
    bugun.tm_min = 0;
    bugun.tm_sec = 0;
    bugun.tm_isdst = -1;
    return (long)(mktime(&bugun) / 86400);
}

static void bugun_str(char *hedef, int boyut) {
    time_t t = time(NULL);
    struct tm *tm_info = localtime(&t);
    strftime(hedef, (size_t)boyut, "%Y-%m-%d", tm_info);
}

static void oda_durum_guncelle(Oda *oda) {
    if (oda->mevcut_kisi >= oda->kapasite) {
        strcpy(oda->durum, ODA_DOLU);
    } else {
        strcpy(oda->durum, ODA_MUSAIT);
    }
}

void odalari_listele(void) {
    static Oda odalar[MAX_ROOMS];
    int sayi = load_rooms(odalar, MAX_ROOMS);

    printf("\n--- ODA LISTESI ---\n");
    if (sayi == 0) {
        printf("Kayitli oda yok.\n");
        return;
    }
    for (int i = 0; i < sayi; i++) {
        printf("Oda: %s | Kapasite: %d | Doluluk: %d | Durum: %s\n",
               odalar[i].oda_no, odalar[i].kapasite,
               odalar[i].mevcut_kisi, odalar[i].durum);
    }
}

void oda_ekle(void) {
    static Oda odalar[MAX_ROOMS];
    int sayi = load_rooms(odalar, MAX_ROOMS);

    if (sayi >= MAX_ROOMS) {
        printf("Oda kapasite limiti dolu.\n");
        return;
    }

    Oda yeni;
    satir_al("Oda numarasi: ", yeni.oda_no, sizeof(yeni.oda_no));
    buyuk_yap(yeni.oda_no);
    if (bos_mu(yeni.oda_no)) {
        printf("Oda numarasi bos olamaz.\n");
        return;
    }

    for (int i = 0; i < sayi; i++) {
        if (strcmp(odalar[i].oda_no, yeni.oda_no) == 0) {
            printf("Bu oda numarasi zaten kayitli.\n");
            return;
        }
    }

    char kap_str[16];
    satir_al("Kapasite: ", kap_str, sizeof(kap_str));
    yeni.kapasite = atoi(kap_str);
    if (yeni.kapasite <= 0) {
        printf("Gecersiz kapasite.\n");
        return;
    }

    yeni.mevcut_kisi = 0;
    strcpy(yeni.durum, ODA_MUSAIT);

    odalar[sayi] = yeni;
    sayi++;

    if (save_rooms(odalar, sayi)) {
        printf("Oda basariyla eklendi: %s\n", yeni.oda_no);
    } else {
        printf("Dosyaya yazma hatasi.\n");
    }
}

void ogrencileri_listele(void) {
    static Ogrenci ogrenciler[MAX_STUDENTS];
    int sayi = load_students(ogrenciler, MAX_STUDENTS);

    printf("\n--- OGRENCI LISTESI ---\n");
    if (sayi == 0) {
        printf("Kayitli ogrenci yok.\n");
        return;
    }
    for (int i = 0; i < sayi; i++) {
        printf("ID: %s | Ad Soyad: %s | TC: %s | Tel: %s | Oda: %s | Durum: %s\n",
               ogrenciler[i].id, ogrenciler[i].ad_soyad,
               ogrenciler[i].tc_no, ogrenciler[i].telefon,
               ogrenciler[i].oda_no, ogrenciler[i].durum);
    }
}

void ogrenci_ekle(void) {
    static Ogrenci ogrenciler[MAX_STUDENTS];
    static Oda odalar[MAX_ROOMS];
    int ogr_sayi = load_students(ogrenciler, MAX_STUDENTS);
    int oda_sayi = load_rooms(odalar, MAX_ROOMS);

    if (ogr_sayi >= MAX_STUDENTS) {
        printf("Ogrenci kayit limiti dolu.\n");
        return;
    }

    Ogrenci yeni;
    generate_next_id("OGR", ogr_sayi, yeni.id);

    satir_al("Ad Soyad: ", yeni.ad_soyad, sizeof(yeni.ad_soyad));
    if (bos_mu(yeni.ad_soyad)) {
        printf("Ad soyad bos olamaz.\n");
        return;
    }

    satir_al("TC Kimlik No: ", yeni.tc_no, sizeof(yeni.tc_no));
    satir_al("Telefon: ", yeni.telefon, sizeof(yeni.telefon));
    satir_al("Yerlestirilecek Oda No: ", yeni.oda_no, sizeof(yeni.oda_no));
    buyuk_yap(yeni.oda_no);

    int oda_idx = -1;
    for (int i = 0; i < oda_sayi; i++) {
        if (strcmp(odalar[i].oda_no, yeni.oda_no) == 0) {
            oda_idx = i;
            break;
        }
    }

    if (oda_idx == -1) {
        printf("Belirtilen oda bulunamadi.\n");
        return;
    }
    if (odalar[oda_idx].mevcut_kisi >= odalar[oda_idx].kapasite) {
        printf("Secilen oda dolu.\n");
        return;
    }

    strcpy(yeni.durum, OGR_YURTTA);
    ogrenciler[ogr_sayi] = yeni;
    ogr_sayi++;

    odalar[oda_idx].mevcut_kisi++;
    oda_durum_guncelle(&odalar[oda_idx]);

    if (save_students(ogrenciler, ogr_sayi) && save_rooms(odalar, oda_sayi)) {
        printf("Ogrenci kaydedildi. ID: %s\n", yeni.id);
    } else {
        printf("Dosya kayit hatasi.\n");
    }
}

void ogrenci_transfer(void) {
    static Ogrenci ogrenciler[MAX_STUDENTS];
    static Oda odalar[MAX_ROOMS];
    int ogr_sayi = load_students(ogrenciler, MAX_STUDENTS);
    int oda_sayi = load_rooms(odalar, MAX_ROOMS);

    char ogr_id[10], hedef_oda[10];
    satir_al("Transfer edilecek Ogrenci ID (Orn: OGR01): ", ogr_id, sizeof(ogr_id));
    buyuk_yap(ogr_id);

    int ogr_idx = -1;
    for (int i = 0; i < ogr_sayi; i++) {
        if (strcmp(ogrenciler[i].id, ogr_id) == 0) {
            ogr_idx = i;
            break;
        }
    }
    if (ogr_idx == -1) {
        printf("Ogrenci bulunamadi.\n");
        return;
    }

    satir_al("Yeni Oda No: ", hedef_oda, sizeof(hedef_oda));
    buyuk_yap(hedef_oda);

    if (strcmp(ogrenciler[ogr_idx].oda_no, hedef_oda) == 0) {
        printf("Ogrenci zaten bu odada kaliyor.\n");
        return;
    }

    int yeni_oda_idx = -1;
    int eski_oda_idx = -1;
    for (int i = 0; i < oda_sayi; i++) {
        if (strcmp(odalar[i].oda_no, hedef_oda) == 0) yeni_oda_idx = i;
        if (strcmp(odalar[i].oda_no, ogrenciler[ogr_idx].oda_no) == 0) eski_oda_idx = i;
    }

    if (yeni_oda_idx == -1) {
        printf("Hedef oda bulunamadi.\n");
        return;
    }
    if (odalar[yeni_oda_idx].mevcut_kisi >= odalar[yeni_oda_idx].kapasite) {
        printf("Hedef oda dolu, transfer yapilamadi.\n");
        return;
    }

    if (eski_oda_idx != -1 && odalar[eski_oda_idx].mevcut_kisi > 0) {
        odalar[eski_oda_idx].mevcut_kisi--;
        oda_durum_guncelle(&odalar[eski_oda_idx]);
    }

    odalar[yeni_oda_idx].mevcut_kisi++;
    oda_durum_guncelle(&odalar[yeni_oda_idx]);
    strcpy(ogrenciler[ogr_idx].oda_no, hedef_oda);

    if (save_students(ogrenciler, ogr_sayi) && save_rooms(odalar, oda_sayi)) {
        printf("Transfer tamamlandi: %s -> %s odasina alindi.\n",
               ogrenciler[ogr_idx].ad_soyad, hedef_oda);
    } else {
        printf("Dosya kayit hatasi.\n");
    }
}

void izin_olustur(void) {
    static Izin izinler[MAX_LEAVES];
    static Ogrenci ogrenciler[MAX_STUDENTS];
    int izn_sayi = load_leaves(izinler, MAX_LEAVES);
    int ogr_sayi = load_students(ogrenciler, MAX_STUDENTS);

    if (izn_sayi >= MAX_LEAVES) {
        printf("Izin kayit limiti dolu.\n");
        return;
    }

    Izin yeni;
    generate_next_id("IZN", izn_sayi, yeni.id);

    satir_al("Ogrenci ID (Orn: OGR01): ", yeni.ogrenci_id, sizeof(yeni.ogrenci_id));
    buyuk_yap(yeni.ogrenci_id);

    int ogr_idx = -1;
    for (int i = 0; i < ogr_sayi; i++) {
        if (strcmp(ogrenciler[i].id, yeni.ogrenci_id) == 0) {
            ogr_idx = i;
            break;
        }
    }
    if (ogr_idx == -1) {
        printf("Ogrenci bulunamadi.\n");
        return;
    }

    satir_al("Baslangic Tarihi (YYYY-AA-GG): ", yeni.baslangic, sizeof(yeni.baslangic));
    satir_al("Bitis Tarihi (YYYY-AA-GG): ", yeni.bitis, sizeof(yeni.bitis));

    long bas_gun, bit_gun;
    if (!tarih_gun_cevir(yeni.baslangic, &bas_gun) ||
        !tarih_gun_cevir(yeni.bitis, &bit_gun) ||
        bit_gun < bas_gun) {
        printf("Gecersiz tarih araligi.\n");
        return;
    }

    for (int i = 0; i < izn_sayi; i++) {
        if (strcmp(izinler[i].ogrenci_id, yeni.ogrenci_id) != 0 ||
            strcmp(izinler[i].durum, IZIN_DONDU) == 0) {
            continue;
        }
        long eski_bas, eski_bit;
        if (tarih_gun_cevir(izinler[i].baslangic, &eski_bas) &&
            tarih_gun_cevir(izinler[i].bitis, &eski_bit) &&
            bas_gun <= eski_bit && bit_gun >= eski_bas) {
            printf("Bu tarihlerde ogrencinin zaten aktif bir izni var.\n");
            return;
        }
    }

    strcpy(yeni.donus_tarihi, "-");
    strcpy(yeni.durum, IZIN_BEKLEMEDE);

    izinler[izn_sayi] = yeni;
    izn_sayi++;

    if (save_leaves(izinler, izn_sayi)) {
        printf("Izin talebi olusturuldu. ID: %s\n", yeni.id);
    } else {
        printf("Dosyaya yazma hatasi.\n");
    }
}

void izinleri_listele(void) {
    static Izin izinler[MAX_LEAVES];
    int sayi = load_leaves(izinler, MAX_LEAVES);

    printf("\n--- IZIN LISTESI ---\n");
    if (sayi == 0) {
        printf("Izin kaydi yok.\n");
        return;
    }
    for (int i = 0; i < sayi; i++) {
        printf("Izin ID: %s | Ogrenci: %s | %s -> %s | Donus: %s | Durum: %s\n",
               izinler[i].id, izinler[i].ogrenci_id,
               izinler[i].baslangic, izinler[i].bitis,
               izinler[i].donus_tarihi, izinler[i].durum);
    }
}

void izin_onayla(void) {
    static Izin izinler[MAX_LEAVES];
    static Ogrenci ogrenciler[MAX_STUDENTS];
    int izn_sayi = load_leaves(izinler, MAX_LEAVES);
    int ogr_sayi = load_students(ogrenciler, MAX_STUDENTS);

    char aranan[10];
    satir_al("Onaylanacak Izin ID: ", aranan, sizeof(aranan));
    buyuk_yap(aranan);

    for (int i = 0; i < izn_sayi; i++) {
        if (strcmp(izinler[i].id, aranan) == 0) {
            if (strcmp(izinler[i].durum, IZIN_BEKLEMEDE) != 0) {
                printf("Sadece BEKLEMEDE olan izinler onaylanabilir.\n");
                return;
            }
            for (int j = 0; j < ogr_sayi; j++) {
                if (strcmp(ogrenciler[j].id, izinler[i].ogrenci_id) == 0) {
                    if (strcmp(ogrenciler[j].durum, OGR_YURTTA) != 0) {
                        printf("Ogrenci su an yurtta gorunmuyor.\n");
                        return;
                    }
                    strcpy(izinler[i].durum, IZIN_ONAYLANDI);
                    strcpy(ogrenciler[j].durum, OGR_IZINDE);
                    if (save_leaves(izinler, izn_sayi) && save_students(ogrenciler, ogr_sayi)) {
                        printf("Izin onaylandi.\n");
                    }
                    return;
                }
            }
            printf("Ilgili ogrenci bulunamadi.\n");
            return;
        }
    }
    printf("Izin kaydi bulunamadi.\n");
}

void geciken_izinleri_guncelle(void) {
    static Izin izinler[MAX_LEAVES];
    static Ogrenci ogrenciler[MAX_STUDENTS];
    int izn_sayi = load_leaves(izinler, MAX_LEAVES);
    int ogr_sayi = load_students(ogrenciler, MAX_STUDENTS);
    long bugun = bugun_gun();
    if (bugun < 0) return;

    int degisti = 0;
    int geciken_sayisi = 0;

    for (int i = 0; i < izn_sayi; i++) {
        long bitis_gun;
        if (strcmp(izinler[i].durum, IZIN_ONAYLANDI) == 0 &&
            tarih_gun_cevir(izinler[i].bitis, &bitis_gun) &&
            bugun > bitis_gun) {
            strcpy(izinler[i].durum, IZIN_GECIKTI);
            degisti = 1;
        }
        if (strcmp(izinler[i].durum, IZIN_GECIKTI) == 0) {
            if (geciken_sayisi == 0) {
                printf("\n[UYARI] Izinden donus tarihi gecen ogrenciler:\n");
            }
            const char *ad = "Bilinmiyor";
            for (int j = 0; j < ogr_sayi; j++) {
                if (strcmp(ogrenciler[j].id, izinler[i].ogrenci_id) == 0) {
                    ad = ogrenciler[j].ad_soyad;
                    break;
                }
            }
            printf("  -> %s (%s) - Izin ID: %s | Planlanan Donus: %s\n",
                   izinler[i].ogrenci_id, ad, izinler[i].id, izinler[i].bitis);
            geciken_sayisi++;
        }
    }
    if (degisti) {
        save_leaves(izinler, izn_sayi);
    }
}

void ogrenci_donus_yap(void) {
    static Izin izinler[MAX_LEAVES];
    static Ogrenci ogrenciler[MAX_STUDENTS];
    int izn_sayi = load_leaves(izinler, MAX_LEAVES);
    int ogr_sayi = load_students(ogrenciler, MAX_STUDENTS);

    char aranan[10];
    satir_al("Donus yapilacak Izin ID: ", aranan, sizeof(aranan));
    buyuk_yap(aranan);

    for (int i = 0; i < izn_sayi; i++) {
        if (strcmp(izinler[i].id, aranan) == 0) {
            if (strcmp(izinler[i].durum, IZIN_ONAYLANDI) != 0 &&
                strcmp(izinler[i].durum, IZIN_GECIKTI) != 0) {
                printf("Bu izin donus islemi icin uygun degil.\n");
                return;
            }
            for (int j = 0; j < ogr_sayi; j++) {
                if (strcmp(ogrenciler[j].id, izinler[i].ogrenci_id) == 0) {
                    strcpy(izinler[i].durum, IZIN_DONDU);
                    bugun_str(izinler[i].donus_tarihi, sizeof(izinler[i].donus_tarihi));
                    strcpy(ogrenciler[j].durum, OGR_YURTTA);
                    if (save_leaves(izinler, izn_sayi) && save_students(ogrenciler, ogr_sayi)) {
                        printf("Ogrenci donusu kaydedildi.\n");
                    }
                    return;
                }
            }
        }
    }
    printf("Izin kaydi bulunamadi.\n");
}
