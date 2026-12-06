#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "storage.h"
#include "ogrenci_izin.h"
#include "ariza_rapor.h"

static int secim_al(void) {
    char buf[32];
    if (!fgets(buf, sizeof(buf), stdin)) return 0;      

    if (strchr(buf, '\n') == NULL) {                   
        int c;
        while ((c = getchar()) != '\n' && c != EOF) { }
        return -1;
    }

    char *son;
    long deger = strtol(buf, &son, 10);
    if (son == buf) return -1;                          
    while (*son == ' ' || *son == '\t' || *son == '\r' || *son == '\n') son++;
    if (*son != '\0') return -1;                        
    return (int)deger;
}

static void oda_ogrenci_menusu(void) {
    int secim;
    do {
        printf("\n--- ODA VE OGRENCI ISLEMLERI ---\n");
        printf("1. Yeni Oda Ekle\n");
        printf("2. Odalari Listele\n");
        printf("3. Yeni Ogrenci Kaydet\n");
        printf("4. Ogrencileri Listele\n");
        printf("5. Ogrenci Oda Transferi\n");
        printf("0. Ana Menuye Don\n");
        printf("Seciminiz: ");
        secim = secim_al();

        switch (secim) {
            case 1: oda_ekle(); break;
            case 2: odalari_listele(); break;
            case 3: ogrenci_ekle(); break;
            case 4: ogrencileri_listele(); break;
            case 5: ogrenci_transfer(); break;
            case 0: break;
            default: printf("Gecersiz secim!\n");
        }
    } while (secim != 0);
}

static void izin_menusu(void) {
    int secim;
    do {
        printf("\n--- IZIN ISLEMLERI ---\n");
        printf("1. Yeni Izin Talebi Olustur\n");
        printf("2. Izinleri Listele\n");
        printf("3. Izin Onayla\n");
        printf("4. Ogrenci Yurda Donus Kaydi\n");
        printf("0. Ana Menuye Don\n");
        printf("Seciminiz: ");
        secim = secim_al();

        switch (secim) {
            case 1: izin_olustur(); break;
            case 2: izinleri_listele(); break;
            case 3: izin_onayla(); break;
            case 4: ogrenci_donus_yap(); break;
            case 0: break;
            default: printf("Gecersiz secim!\n");
        }
    } while (secim != 0);
}

static void ariza_menusu(void) {
    int secim;
    do {
        printf("\n--- ARIZA TAKIP ISLEMLERI ---\n");
        printf("1. Yeni Ariza Bildirimi Olustur\n");
        printf("2. Arizalari Listele\n");
        printf("3. Ariza Durumu Guncelle\n");
        printf("0. Ana Menuye Don\n");
        printf("Seciminiz: ");
        secim = secim_al();

        switch (secim) {
            case 1: ariza_ekle(); break;
            case 2: arizalari_listele(); break;
            case 3: ariza_durum_guncelle(); break;
            case 0: break;
            default: printf("Gecersiz secim!\n");
        }
    } while (secim != 0);
}

int main(void) {
    init_storage();
    geciken_izinleri_guncelle();

    int secim;
    do {
        printf("\n=========================================\n");
        printf("      KYK YURT OTOMASYON SISTEMI\n");
        printf("=========================================\n");
        printf("1. Oda ve Ogrenci Islemleri\n");
        printf("2. Izin Islemleri\n");
        printf("3. Ariza Takip Islemleri\n");
        printf("4. Yurt Ozet Raporu Goster\n");
        printf("0. Cikis\n");
        printf("Seciminiz: ");
        secim = secim_al();

        switch (secim) {
            case 1: oda_ogrenci_menusu(); break;
            case 2: izin_menusu(); break;
            case 3: ariza_menusu(); break;
            case 4: ozet_rapor_goster(); break;
            case 0: printf("Programdan cikiliyor...\n"); break;
            default: printf("Gecersiz secim!\n");
        }
    } while (secim != 0);

    return 0;
}
