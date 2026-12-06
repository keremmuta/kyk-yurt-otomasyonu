#ifndef MODELS_H
#define MODELS_H

// --- DOSYA YOLLARI ---
#define FILE_ROOMS    "data/rooms.txt"
#define FILE_STUDENTS "data/students.txt"
#define FILE_FAULTS   "data/faults.txt"
#define FILE_LEAVES   "data/leaves.txt"

// --- KAPASITE LIMITLERI ---
#define MAX_ROOMS    100
#define MAX_STUDENTS 500
#define MAX_FAULTS   500
#define MAX_LEAVES   500
#define MAX_KAPASITE 20      // bir odanin alabilecegi en fazla yatak sayisi

// --- DURUM SABITLERI ---
#define ODA_MUSAIT "MUSAIT"
#define ODA_DOLU   "DOLU"

#define OGR_YURTTA  "YURTTA"
#define OGR_IZINDE  "IZINDE"
#define OGR_AYRILDI "AYRILDI"

#define ONCELIK_ACIL   "ACIL"
#define ONCELIK_NORMAL "NORMAL"

#define ARIZA_ACIK     "ACIK"
#define ARIZA_ISLEMDE  "ISLEMDE"
#define ARIZA_COZULDU  "COZULDU"

#define IZIN_BEKLEMEDE  "BEKLEMEDE"
#define IZIN_ONAYLANDI  "ONAYLANDI"
#define IZIN_GECIKTI    "GECIKTI"
#define IZIN_DONDU      "DONDU"
#define IZIN_REDDEDILDI "REDDEDILDI"
#define IZIN_IPTAL      "IPTAL"

// --- STRUCT TANIMLARI ---
typedef struct {
    char oda_no[10];
    int kapasite;
    int mevcut_kisi;
    char durum[15];
} Oda;

typedef struct {
    char id[10];
    char ad_soyad[50];
    char tc_no[12];
    char telefon[15];
    char oda_no[10];
    char durum[15];
} Ogrenci;

typedef struct {
    char id[10];
    char oda_no[10];
    char aciklama[150];
    char oncelik[15];
    char durum[15];
    char tarih[12];
    char cozum_notu[150];
} Ariza;

typedef struct {
    char id[10];
    char ogrenci_id[10];
    char baslangic[12];
    char bitis[12];
    char donus_tarihi[12];
    char durum[15];
} Izin;

#endif
