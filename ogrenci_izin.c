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
