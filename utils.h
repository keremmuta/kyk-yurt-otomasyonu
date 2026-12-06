#ifndef UTILS_H
#define UTILS_H

#include <stddef.h>


#define TC_ALGORITMA_KONTROL 0

/* --- KONSOL GIRDISI --- */

int  satir_al(const char *soru, char *hedef, int boyut);

int  secim_al(void);

/* --- METIN YARDIMCILARI --- */
void buyuk_yap(char *s);
void kirp(char *s);
int  bos_mu(const char *s);                       
int  sayi_oku(const char *s, int min, int max, int *sonuc);   

/* --- DOGRULAMA --- */
int  tc_gecerli_mi(const char *tc);                                /* 11 hane */
int  telefon_duzenle(const char *girdi, char *cikti, size_t boyut); /* 05XXXXXXXXX */
int  oda_no_gecerli_mi(const char *s);                             /* harf/rakam/'-' */

/* --- TARIH --- */
/* "YYYY-A-G" veya "YYYY-AA-GG" kabul eder. normal (en az 12 bayt) ve gun
   NULL olabilir. Takvim gecerliligini (artik yil dahil) kontrol eder. */
int  tarih_ayristir(const char *tarih, char *normal, long *gun);
long bugun_gun(void);                              /* 1970'ten beri gun sayisi, hata: -1 */
void bugun_str(char *hedef, size_t boyut);         /* YYYY-MM-DD */

#endif
