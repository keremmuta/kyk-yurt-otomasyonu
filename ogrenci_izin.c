#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "models.h"
#include "storage.h"
#include "utils.h"
#include "ogrenci_izin.h"

/* =========================================================================
   ORTAK VERI VE YARDIMCILAR
   Her islem baslarken dosyalar yuklenir ve durumlar senkronlanir.
   ========================================================================= */

static Oda     g_odalar[MAX_ROOMS];
static Ogrenci g_ogr[MAX_STUDENTS];
static Izin    g_izn[MAX_LEAVES];
static int g_oda_n, g_ogr_n, g_izn_n;

static int oda_bul(const char *no) {
    for (int i = 0; i < g_oda_n; i++) {
        if (strcmp(g_odalar[i].oda_no, no) == 0) return i;
    }
    return -1;
}

static int ogr_bul(const char *id) {
    for (int i = 0; i < g_ogr_n; i++) {
        if (strcmp(g_ogr[i].id, id) == 0) return i;
    }
    return -1;
}

static int izn_bul(const char *id) {
    for (int i = 0; i < g_izn_n; i++) {
        if (strcmp(g_izn[i].id, id) == 0) return i;
    }
    return -1;
}

static int ogr_aktif(int i) {
    return strcmp(g_ogr[i].durum, OGR_AYRILDI) != 0;
}

/* BEKLEMEDE / ONAYLANDI / GECIKTI: henuz sonuclanmamis izin */
static int izin_acik_mi(const Izin *z) {
    return strcmp(z->durum, IZIN_BEKLEMEDE) == 0 ||
           strcmp(z->durum, IZIN_ONAYLANDI) == 0 ||
           strcmp(z->durum, IZIN_GECIKTI)   == 0;
}

static int izin_gun(const char *tarih, long *gun) {
    return tarih_ayristir(tarih, NULL, gun);
}

/* Arama icin harf katlama: ASCII buyuk harfe cevirir; UTF-8 Turkce harfleri
   (i, I, s, g, c, o, u ve buyukleri) ASCII karsiligina indirger. Boylece
   "ali" ile "ALI" ve "Ali" birbirini bulur, "sener" ile "SENER" eslesir. */
static void katla(const char *src, char *dst, size_t boyut) {
    size_t n = 0;
    while (*src != '\0' && n + 1 < boyut) {
        unsigned char c = (unsigned char)src[0];
        unsigned char d = (unsigned char)src[1];
        char out = 0;
        int adim = 1;
        if (c == 0xC4 && (d == 0xB1 || d == 0xB0)) { out = 'I'; adim = 2; }
        else if (c == 0xC4 && (d == 0x9F || d == 0x9E)) { out = 'G'; adim = 2; }
        else if (c == 0xC5 && (d == 0x9F || d == 0x9E)) { out = 'S'; adim = 2; }
        else if (c == 0xC3 && (d == 0xA7 || d == 0x87)) { out = 'C'; adim = 2; }
        else if (c == 0xC3 && (d == 0xB6 || d == 0x96)) { out = 'O'; adim = 2; }
        else if (c == 0xC3 && (d == 0xBC || d == 0x9C)) { out = 'U'; adim = 2; }
        else out = (char)toupper(c);
        dst[n++] = out;
        src += adim;
    }
    dst[n] = '\0';
}

static int icerir_mi(const char *saman, const char *igne) {
    char s[256], i[256];
    katla(saman, s, sizeof(s));
    katla(igne, i, sizeof(i));
    if (i[0] == '\0') return 0;
    return strstr(s, i) != NULL;
}

static void yukle(void) {
    g_oda_n = load_rooms(g_odalar, MAX_ROOMS);
    g_ogr_n = load_students(g_ogr, MAX_STUDENTS);
    g_izn_n = load_leaves(g_izn, MAX_LEAVES);
}

/* Oda dolulugunu ogrencilerden hesaplar (tek dogru kaynak ogrenci listesi). */
static int odalari_hesapla(void) {
    int degisti = 0;
    for (int i = 0; i < g_oda_n; i++) {
        int say = 0;
        for (int j = 0; j < g_ogr_n; j++) {
            if (ogr_aktif(j) && strcmp(g_ogr[j].oda_no, g_odalar[i].oda_no) == 0) say++;
        }
        const char *durum = (say >= g_odalar[i].kapasite) ? ODA_DOLU : ODA_MUSAIT;
        if (g_odalar[i].mevcut_kisi != say || strcmp(g_odalar[i].durum, durum) != 0) {
            g_odalar[i].mevcut_kisi = say;
            strcpy(g_odalar[i].durum, durum);
            degisti = 1;
        }
    }
    return degisti;
}

/* - Suresi gecen ONAYLANDI izinler GECIKTI olur.
   - Ogrenci, izni BASLADIYSA ve donmediyse IZINDE; aksi halde YURTTA.
   - Oda dolulugu ogrencilerden yeniden hesaplanir.
   Degisen dosyalar kaydedilir. */
static void senkronla(void) {
    /* Bozuk satir nedeniyle yarim okunan bir dosya varsa sayimlar/durumlar eksik
       veriyle hesaplanir; bagimli dosyalari bozmamak icin hic dokunma. */
    if (dosya_bozuk_mu()) return;

    long bugun = bugun_gun();
    int izn_deg = 0, ogr_deg = 0;

    if (bugun >= 0) {
        for (int i = 0; i < g_izn_n; i++) {
            long bit;
            if (strcmp(g_izn[i].durum, IZIN_ONAYLANDI) == 0 &&
                izin_gun(g_izn[i].bitis, &bit) && bugun > bit) {
                strcpy(g_izn[i].durum, IZIN_GECIKTI);
                izn_deg = 1;
            }
        }

        for (int j = 0; j < g_ogr_n; j++) {
            if (!ogr_aktif(j)) continue;
            int izinde = 0;
            for (int i = 0; i < g_izn_n; i++) {
                if (strcmp(g_izn[i].ogrenci_id, g_ogr[j].id) != 0) continue;
                long bas;
                if (strcmp(g_izn[i].durum, IZIN_GECIKTI) == 0) {
                    izinde = 1;
                } else if (strcmp(g_izn[i].durum, IZIN_ONAYLANDI) == 0 &&
                           izin_gun(g_izn[i].baslangic, &bas) && bas <= bugun) {
                    izinde = 1;
                }
            }
            const char *hedef = izinde ? OGR_IZINDE : OGR_YURTTA;
            if (strcmp(g_ogr[j].durum, hedef) != 0) {
                strcpy(g_ogr[j].durum, hedef);
                ogr_deg = 1;
            }
        }
    }

    int oda_deg = odalari_hesapla();

    if (izn_deg) save_leaves(g_izn, g_izn_n);
    if (ogr_deg) save_students(g_ogr, g_ogr_n);
    if (oda_deg) save_rooms(g_odalar, g_oda_n);
}

static void yukle_ve_senkronla(void) {
    yukle();
    senkronla();
}

void durumlari_senkronla(void) {
    yukle_ve_senkronla();
}

/* Veri degistiren islemlerden once: oda/ogrenci/izin dosyalarindan biri bozuksa
   hicbir dosyaya yazilmaz (kismi guncelleme ile tutarsizlik olusmasin). */
static int yazma_izni(void) {
    if (dosya_bozuk_mu()) {
        printf("Veri dosyalarinda bozukluk var; veri degistiren islemler durduruldu. "
               "Dosyayi elle duzeltin.\n");
        return 0;
    }
    return 1;
}

/* =========================================================================
   ODA ISLEMLERI
   ========================================================================= */

void odalari_listele(void) {
    yukle_ve_senkronla();

    printf("\n--- ODA LISTESI ---\n");
    if (g_oda_n == 0) {
        printf("Kayitli oda yok.\n");
        return;
    }
    for (int i = 0; i < g_oda_n; i++) {
        printf("Oda: %s | Kapasite: %d | Doluluk: %d | Durum: %s\n",
               g_odalar[i].oda_no, g_odalar[i].kapasite,
               g_odalar[i].mevcut_kisi, g_odalar[i].durum);
    }
}

void oda_ekle(void) {
    yukle_ve_senkronla();
    if (!yazma_izni()) return;

    if (g_oda_n >= MAX_ROOMS) {
        printf("Oda kapasite limiti dolu.\n");
        return;
    }

    Oda yeni;
    memset(&yeni, 0, sizeof(yeni));

    char oda_no[16];
    if (!satir_al("Oda numarasi: ", oda_no, sizeof(oda_no))) return;
    buyuk_yap(oda_no);
    if (!oda_no_gecerli_mi(oda_no)) {
        printf("Gecersiz oda numarasi (harf, rakam ve '-' ; en fazla 9 karakter).\n");
        return;
    }
    if (oda_bul(oda_no) != -1) {
        printf("Bu oda numarasi zaten kayitli.\n");
        return;
    }
    strcpy(yeni.oda_no, oda_no);

    char soru[48], kap_str[16];
    snprintf(soru, sizeof(soru), "Kapasite (1-%d): ", MAX_KAPASITE);
    if (!satir_al(soru, kap_str, sizeof(kap_str))) return;
    if (!sayi_oku(kap_str, 1, MAX_KAPASITE, &yeni.kapasite)) {
        printf("Gecersiz kapasite (1-%d arasi tam sayi girin).\n", MAX_KAPASITE);
        return;
    }

    yeni.mevcut_kisi = 0;
    strcpy(yeni.durum, ODA_MUSAIT);

    g_odalar[g_oda_n++] = yeni;

    if (save_rooms(g_odalar, g_oda_n)) {
        printf("Oda basariyla eklendi: %s\n", yeni.oda_no);
    } else {
        printf("Dosyaya yazma hatasi.\n");
    }
}

void oda_kapasite_guncelle(void) {
    yukle_ve_senkronla();
    if (!yazma_izni()) return;

    char no[16];
    if (!satir_al("Kapasitesi degisecek Oda No: ", no, sizeof(no))) return;
    buyuk_yap(no);

    int idx = oda_bul(no);
    if (idx == -1) {
        printf("Oda bulunamadi.\n");
        return;
    }

    char soru[64], kap_str[16];
    int kap;
    snprintf(soru, sizeof(soru), "Yeni kapasite (1-%d): ", MAX_KAPASITE);
    if (!satir_al(soru, kap_str, sizeof(kap_str))) return;
    if (!sayi_oku(kap_str, 1, MAX_KAPASITE, &kap)) {
        printf("Gecersiz kapasite (1-%d arasi tam sayi girin).\n", MAX_KAPASITE);
        return;
    }
    if (kap < g_odalar[idx].mevcut_kisi) {
        printf("Odada %d ogrenci var; kapasite bunun altina dusurulemez.\n",
               g_odalar[idx].mevcut_kisi);
        return;
    }

    g_odalar[idx].kapasite = kap;
    odalari_hesapla();

    if (save_rooms(g_odalar, g_oda_n)) {
        printf("Oda %s kapasitesi %d olarak guncellendi.\n", g_odalar[idx].oda_no, kap);
    } else {
        printf("Dosyaya yazma hatasi.\n");
    }
}

void oda_sil(void) {
    yukle_ve_senkronla();
    if (!yazma_izni()) return;

    char no[16], onay[8];
    if (!satir_al("Silinecek Oda No: ", no, sizeof(no))) return;
    buyuk_yap(no);

    int idx = oda_bul(no);
    if (idx == -1) {
        printf("Oda bulunamadi.\n");
        return;
    }
    if (g_odalar[idx].mevcut_kisi > 0) {
        printf("Odada %d ogrenci var; once transfer veya yurttan ayrilis yapin.\n",
               g_odalar[idx].mevcut_kisi);
        return;
    }

    if (!satir_al("Oda silinsin mi? (E/H): ", onay, sizeof(onay))) return;
    buyuk_yap(onay);
    if (strcmp(onay, "E") != 0) {
        printf("Islem iptal edildi.\n");
        return;
    }

    for (int i = idx; i < g_oda_n - 1; i++) g_odalar[i] = g_odalar[i + 1];
    g_oda_n--;

    if (save_rooms(g_odalar, g_oda_n)) {
        printf("Oda silindi: %s\n", no);
    } else {
        printf("Dosyaya yazma hatasi.\n");
    }
}

/* =========================================================================
   OGRENCI ISLEMLERI
   ========================================================================= */

static void ogrenci_yazdir(const Ogrenci *o) {
    printf("ID: %s | Ad Soyad: %s | TC: %s | Tel: %s | Oda: %s | Durum: %s\n",
           o->id, o->ad_soyad, o->tc_no, o->telefon, o->oda_no, o->durum);
}

void ogrencileri_listele(void) {
    yukle_ve_senkronla();

    printf("\n--- OGRENCI LISTESI ---\n");
    if (g_ogr_n == 0) {
        printf("Kayitli ogrenci yok.\n");
        return;
    }
    for (int i = 0; i < g_ogr_n; i++) ogrenci_yazdir(&g_ogr[i]);
}

void ogrenci_ara(void) {
    yukle_ve_senkronla();

    char aranan[64];
    if (!satir_al("Aranacak ifade (ID, ad soyad veya TC): ", aranan, sizeof(aranan))) return;
    if (bos_mu(aranan)) {
        printf("Arama ifadesi bos olamaz.\n");
        return;
    }

    int bulunan = 0;
    printf("\n--- ARAMA SONUCLARI ---\n");
    for (int i = 0; i < g_ogr_n; i++) {
        if (icerir_mi(g_ogr[i].id, aranan) ||
            icerir_mi(g_ogr[i].ad_soyad, aranan) ||
            icerir_mi(g_ogr[i].tc_no, aranan)) {
            ogrenci_yazdir(&g_ogr[i]);
            bulunan++;
        }
    }
    if (bulunan == 0) printf("Eslesen ogrenci bulunamadi.\n");
}

void ogrenci_ekle(void) {
    yukle_ve_senkronla();
    if (!yazma_izni()) return;

    if (g_ogr_n >= MAX_STUDENTS) {
        printf("Ogrenci kayit limiti dolu.\n");
        return;
    }

    Ogrenci yeni;
    memset(&yeni, 0, sizeof(yeni));
    generate_next_id("OGR", g_ogr[0].id, sizeof(g_ogr[0]), g_ogr_n, yeni.id);

    if (!satir_al("Ad Soyad: ", yeni.ad_soyad, sizeof(yeni.ad_soyad))) return;
    if (bos_mu(yeni.ad_soyad)) {
        printf("Ad soyad bos olamaz.\n");
        return;
    }

    if (!satir_al("TC Kimlik No (11 hane): ", yeni.tc_no, sizeof(yeni.tc_no))) return;
    if (!tc_gecerli_mi(yeni.tc_no)) {
        printf("Gecersiz TC kimlik no (11 haneli, sadece rakam, 0 ile baslamaz).\n");
        return;
    }
    for (int i = 0; i < g_ogr_n; i++) {
        if (ogr_aktif(i) && strcmp(g_ogr[i].tc_no, yeni.tc_no) == 0) {
            printf("Bu TC kimlik no ile kayitli ogrenci zaten var (%s).\n", g_ogr[i].id);
            return;
        }
    }

    char tel[40];
    if (!satir_al("Telefon (ornek 05551112233): ", tel, sizeof(tel))) return;
    if (!telefon_duzenle(tel, yeni.telefon, sizeof(yeni.telefon))) {
        printf("Gecersiz telefon numarasi.\n");
        return;
    }

    char oda[16];
    if (!satir_al("Yerlestirilecek Oda No: ", oda, sizeof(oda))) return;
    buyuk_yap(oda);

    int oda_idx = oda_bul(oda);
    if (oda_idx == -1) {
        printf("Belirtilen oda bulunamadi.\n");
        return;
    }
    if (g_odalar[oda_idx].mevcut_kisi >= g_odalar[oda_idx].kapasite) {
        printf("Secilen oda dolu.\n");
        return;
    }
    strcpy(yeni.oda_no, oda);
    strcpy(yeni.durum, OGR_YURTTA);

    g_ogr[g_ogr_n++] = yeni;
    odalari_hesapla();

    if (save_students(g_ogr, g_ogr_n) && save_rooms(g_odalar, g_oda_n)) {
        printf("Ogrenci kaydedildi. ID: %s\n", yeni.id);
    } else {
        printf("Dosya kayit hatasi.\n");
    }
}

void ogrenci_transfer(void) {
    yukle_ve_senkronla();
    if (!yazma_izni()) return;

    char ogr_id[16], hedef_oda[16];
    if (!satir_al("Transfer edilecek Ogrenci ID (Orn: OGR01): ", ogr_id, sizeof(ogr_id))) return;
    buyuk_yap(ogr_id);

    int ogr_idx = ogr_bul(ogr_id);
    if (ogr_idx == -1) {
        printf("Ogrenci bulunamadi.\n");
        return;
    }
    if (!ogr_aktif(ogr_idx)) {
        printf("Bu ogrenci yurttan ayrilmis, transfer yapilamaz.\n");
        return;
    }

    if (!satir_al("Yeni Oda No: ", hedef_oda, sizeof(hedef_oda))) return;
    buyuk_yap(hedef_oda);

    if (strcmp(g_ogr[ogr_idx].oda_no, hedef_oda) == 0) {
        printf("Ogrenci zaten bu odada kaliyor.\n");
        return;
    }

    int yeni_idx = oda_bul(hedef_oda);
    if (yeni_idx == -1) {
        printf("Hedef oda bulunamadi.\n");
        return;
    }
    if (g_odalar[yeni_idx].mevcut_kisi >= g_odalar[yeni_idx].kapasite) {
        printf("Hedef oda dolu, transfer yapilamadi.\n");
        return;
    }

    strcpy(g_ogr[ogr_idx].oda_no, hedef_oda);
    odalari_hesapla();

    if (save_students(g_ogr, g_ogr_n) && save_rooms(g_odalar, g_oda_n)) {
        printf("Transfer tamamlandi: %s -> %s odasina alindi.\n",
               g_ogr[ogr_idx].ad_soyad, hedef_oda);
    } else {
        printf("Dosya kayit hatasi.\n");
    }
}

void ogrenci_cikis(void) {
    yukle_ve_senkronla();
    if (!yazma_izni()) return;

    char ogr_id[16], onay[8];
    if (!satir_al("Yurttan ayrilacak Ogrenci ID (Orn: OGR01): ", ogr_id, sizeof(ogr_id))) return;
    buyuk_yap(ogr_id);

    int idx = ogr_bul(ogr_id);
    if (idx == -1) {
        printf("Ogrenci bulunamadi.\n");
        return;
    }
    if (!ogr_aktif(idx)) {
        printf("Bu ogrenci zaten yurttan ayrilmis.\n");
        return;
    }

    for (int i = 0; i < g_izn_n; i++) {
        if (strcmp(g_izn[i].ogrenci_id, ogr_id) == 0 && izin_acik_mi(&g_izn[i])) {
            printf("Ogrencinin sonuclanmamis izni var (%s, %s). Once izni iptal edin veya donus kaydi yapin.\n",
                   g_izn[i].id, g_izn[i].durum);
            return;
        }
    }

    if (!satir_al("Ogrenci yurttan ayrilsin mi? (E/H): ", onay, sizeof(onay))) return;
    buyuk_yap(onay);
    if (strcmp(onay, "E") != 0) {
        printf("Islem iptal edildi.\n");
        return;
    }

    /* Kayit silinmez (gecmis izinler bu ID'ye bagli); durum AYRILDI olur, oda bosalir. */
    strcpy(g_ogr[idx].durum, OGR_AYRILDI);
    strcpy(g_ogr[idx].oda_no, "-");
    odalari_hesapla();

    if (save_students(g_ogr, g_ogr_n) && save_rooms(g_odalar, g_oda_n)) {
        printf("%s yurttan ayrildi, oda bosaltildi.\n", g_ogr[idx].ad_soyad);
    } else {
        printf("Dosya kayit hatasi.\n");
    }
}

/* =========================================================================
   IZIN ISLEMLERI
   ========================================================================= */

void izin_olustur(void) {
    yukle_ve_senkronla();
    if (!yazma_izni()) return;

    if (g_izn_n >= MAX_LEAVES) {
        printf("Izin kayit limiti dolu.\n");
        return;
    }

    Izin yeni;
    memset(&yeni, 0, sizeof(yeni));
    generate_next_id("IZN", g_izn[0].id, sizeof(g_izn[0]), g_izn_n, yeni.id);

    char ogr_id[16];
    if (!satir_al("Ogrenci ID (Orn: OGR01): ", ogr_id, sizeof(ogr_id))) return;
    buyuk_yap(ogr_id);

    int ogr_idx = ogr_bul(ogr_id);
    if (ogr_idx == -1) {
        printf("Ogrenci bulunamadi.\n");
        return;
    }
    if (!ogr_aktif(ogr_idx)) {
        printf("Bu ogrenci yurttan ayrilmis, izin acilamaz.\n");
        return;
    }
    strcpy(yeni.ogrenci_id, ogr_id);

    char bas_str[32], bit_str[32];
    if (!satir_al("Baslangic Tarihi (YYYY-AA-GG): ", bas_str, sizeof(bas_str))) return;
    if (!satir_al("Bitis Tarihi (YYYY-AA-GG): ", bit_str, sizeof(bit_str))) return;

    long bas_gun, bit_gun;
    if (!tarih_ayristir(bas_str, yeni.baslangic, &bas_gun) ||
        !tarih_ayristir(bit_str, yeni.bitis, &bit_gun)) {
        printf("Gecersiz tarih. Bicim YYYY-AA-GG olmali (ornek: 2026-12-31).\n");
        return;
    }
    if (bit_gun < bas_gun) {
        printf("Bitis tarihi baslangic tarihinden once olamaz.\n");
        return;
    }
    long bugun = bugun_gun();
    if (bugun >= 0 && bas_gun < bugun) {
        printf("Gecmis tarihli izin acilamaz.\n");
        return;
    }

    for (int i = 0; i < g_izn_n; i++) {
        if (strcmp(g_izn[i].ogrenci_id, yeni.ogrenci_id) != 0) continue;

        if (strcmp(g_izn[i].durum, IZIN_GECIKTI) == 0) {
            printf("Ogrencinin gecikmis izni var (%s). Once donus kaydi yapin.\n", g_izn[i].id);
            return;
        }
        if (!izin_acik_mi(&g_izn[i])) continue;   /* DONDU / REDDEDILDI / IPTAL */

        long eski_bas, eski_bit;
        if (izin_gun(g_izn[i].baslangic, &eski_bas) &&
            izin_gun(g_izn[i].bitis, &eski_bit) &&
            bas_gun <= eski_bit && bit_gun >= eski_bas) {
            printf("Bu tarihlerde ogrencinin zaten aktif bir izni var (%s).\n", g_izn[i].id);
            return;
        }
    }

    strcpy(yeni.donus_tarihi, "-");
    strcpy(yeni.durum, IZIN_BEKLEMEDE);

    g_izn[g_izn_n++] = yeni;

    if (save_leaves(g_izn, g_izn_n)) {
        printf("Izin talebi olusturuldu. ID: %s\n", yeni.id);
    } else {
        printf("Dosyaya yazma hatasi.\n");
    }
}

void izinleri_listele(void) {
    yukle_ve_senkronla();

    printf("\n--- IZIN LISTESI ---\n");
    if (g_izn_n == 0) {
        printf("Izin kaydi yok.\n");
        return;
    }
    for (int i = 0; i < g_izn_n; i++) {
        int o = ogr_bul(g_izn[i].ogrenci_id);
        printf("Izin ID: %s | Ogrenci: %s (%s) | %s -> %s | Donus: %s | Durum: %s\n",
               g_izn[i].id, g_izn[i].ogrenci_id,
               (o != -1) ? g_ogr[o].ad_soyad : "?",
               g_izn[i].baslangic, g_izn[i].bitis,
               g_izn[i].donus_tarihi, g_izn[i].durum);
    }
}

/* Izin id'si sorar; bulunursa indeksini, yoksa -1 dondurur. */
static int izin_sec(const char *soru) {
    char id[16];
    if (!satir_al(soru, id, sizeof(id))) return -1;
    buyuk_yap(id);
    int idx = izn_bul(id);
    if (idx == -1) printf("Izin kaydi bulunamadi.\n");
    return idx;
}

void izin_onayla(void) {
    yukle_ve_senkronla();
    if (!yazma_izni()) return;

    int i = izin_sec("Onaylanacak Izin ID: ");
    if (i == -1) return;

    if (strcmp(g_izn[i].durum, IZIN_BEKLEMEDE) != 0) {
        printf("Sadece BEKLEMEDE olan izinler onaylanabilir.\n");
        return;
    }

    int o = ogr_bul(g_izn[i].ogrenci_id);
    if (o == -1 || !ogr_aktif(o)) {
        printf("Ilgili ogrenci yurtta kayitli degil.\n");
        return;
    }

    long bugun = bugun_gun(), bit, bas;
    if (bugun >= 0 && izin_gun(g_izn[i].bitis, &bit) && bit < bugun) {
        printf("Izin suresi gecmis, onaylanamaz. Reddedebilirsiniz.\n");
        return;
    }

    strcpy(g_izn[i].durum, IZIN_ONAYLANDI);
    if (!save_leaves(g_izn, g_izn_n)) {
        printf("Dosya kayit hatasi.\n");
        return;
    }
    senkronla();   /* ogrenci durumu: izin basladiysa IZINDE, baslamadiysa YURTTA kalir */

    printf("Izin onaylandi.\n");
    if (strcmp(g_ogr[o].durum, OGR_IZINDE) == 0) {
        printf("Ogrenci su an izinde.\n");
    } else if (izin_gun(g_izn[i].baslangic, &bas)) {
        printf("Ogrenci %s tarihinde izne cikmis sayilacak.\n", g_izn[i].baslangic);
    }
}

void izin_reddet(void) {
    yukle_ve_senkronla();
    if (!yazma_izni()) return;

    int i = izin_sec("Reddedilecek Izin ID: ");
    if (i == -1) return;

    if (strcmp(g_izn[i].durum, IZIN_BEKLEMEDE) != 0) {
        printf("Sadece BEKLEMEDE olan izinler reddedilebilir.\n");
        return;
    }

    strcpy(g_izn[i].durum, IZIN_REDDEDILDI);
    if (save_leaves(g_izn, g_izn_n)) {
        printf("Izin reddedildi.\n");
    } else {
        printf("Dosya kayit hatasi.\n");
    }
}

void izin_iptal(void) {
    yukle_ve_senkronla();
    if (!yazma_izni()) return;

    int i = izin_sec("Iptal edilecek Izin ID: ");
    if (i == -1) return;

    int beklemede = strcmp(g_izn[i].durum, IZIN_BEKLEMEDE) == 0;
    int onayli    = strcmp(g_izn[i].durum, IZIN_ONAYLANDI) == 0;
    if (!beklemede && !onayli) {
        printf("Sadece BEKLEMEDE veya henuz baslamamis ONAYLANDI izinler iptal edilebilir.\n");
        return;
    }

    long bugun = bugun_gun(), bas;
    if (onayli && bugun >= 0 && izin_gun(g_izn[i].baslangic, &bas) && bas <= bugun) {
        printf("Izin basladi; iptal yerine ogrenci donus kaydi yapin.\n");
        return;
    }

    strcpy(g_izn[i].durum, IZIN_IPTAL);
    if (!save_leaves(g_izn, g_izn_n)) {
        printf("Dosya kayit hatasi.\n");
        return;
    }
    senkronla();
    printf("Izin iptal edildi.\n");
}

void ogrenci_donus_yap(void) {
    yukle_ve_senkronla();
    if (!yazma_izni()) return;

    int i = izin_sec("Donus yapilacak Izin ID: ");
    if (i == -1) return;

    int onayli = strcmp(g_izn[i].durum, IZIN_ONAYLANDI) == 0;
    int gecikti = strcmp(g_izn[i].durum, IZIN_GECIKTI) == 0;
    if (!onayli && !gecikti) {
        printf("Bu izin donus islemi icin uygun degil (durum: %s).\n", g_izn[i].durum);
        return;
    }

    long bugun = bugun_gun(), bas;
    if (onayli && bugun >= 0 && izin_gun(g_izn[i].baslangic, &bas) && bugun < bas) {
        printf("Izin henuz baslamadi; donus kaydi yerine izni iptal edin.\n");
        return;
    }

    if (ogr_bul(g_izn[i].ogrenci_id) == -1) {
        printf("Ilgili ogrenci kaydi bulunamadi.\n");
        return;
    }

    strcpy(g_izn[i].durum, IZIN_DONDU);
    bugun_str(g_izn[i].donus_tarihi, sizeof(g_izn[i].donus_tarihi));

    if (!save_leaves(g_izn, g_izn_n)) {
        printf("Dosya kayit hatasi.\n");
        return;
    }
    senkronla();
    printf("Ogrenci donusu kaydedildi.\n");
}

void geciken_izinleri_guncelle(void) {
    yukle_ve_senkronla();

    int geciken_sayisi = 0;
    for (int i = 0; i < g_izn_n; i++) {
        if (strcmp(g_izn[i].durum, IZIN_GECIKTI) != 0) continue;

        if (geciken_sayisi == 0) {
            printf("\n[UYARI] Izinden donus tarihi gecen ogrenciler:\n");
        }
        int o = ogr_bul(g_izn[i].ogrenci_id);
        printf("  -> %s (%s) - Izin ID: %s | Planlanan Donus: %s\n",
               g_izn[i].ogrenci_id,
               (o != -1) ? g_ogr[o].ad_soyad : "Bilinmiyor",
               g_izn[i].id, g_izn[i].bitis);
        geciken_sayisi++;
    }
}
