#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include "utils.h"

/* =========================================================================
   METIN YARDIMCILARI
   ========================================================================= */

void kirp(char *s) {
    size_t len = strlen(s);
    size_t bas = 0;
    while (s[bas] != '\0' && isspace((unsigned char)s[bas])) bas++;
    if (bas > 0) memmove(s, s + bas, len - bas + 1);
    len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1])) s[--len] = '\0';
}

void buyuk_yap(char *s) {
    for (int i = 0; s[i] != '\0'; i++) {
        s[i] = (char)toupper((unsigned char)s[i]);
    }
}

int bos_mu(const char *s) {
    if (!s || s[0] == '\0' || strcmp(s, "-") == 0) return 1;
    for (int i = 0; s[i] != '\0'; i++) {
        if (!isspace((unsigned char)s[i])) return 0;
    }
    return 1;
}

int sayi_oku(const char *s, int min, int max, int *sonuc) {
    if (!s || s[0] == '\0') return 0;
    size_t n = strlen(s);
    if (n > 9) return 0;
    long v = 0;
    for (size_t i = 0; i < n; i++) {
        if (!isdigit((unsigned char)s[i])) return 0;
        v = v * 10 + (s[i] - '0');
    }
    if (v < min || v > max) return 0;
    *sonuc = (int)v;
    return 1;
}

/* =========================================================================
   KONSOL GIRDISI
   ========================================================================= */

int satir_al(const char *soru, char *hedef, int boyut) {
    printf("%s", soru);
    fflush(stdout);

    if (fgets(hedef, boyut, stdin) == NULL) {
        hedef[0] = '\0';
        return 1;
    }

    size_t u = strlen(hedef);
    int uzun = 0;

    if (u > 0 && hedef[u - 1] == '\n') {
        hedef[--u] = '\0';
    } else {
        /* Satir sonu gorulmedi: ya tampon tam doldu ya da girdi uzun. */
        int c = getchar();
        if (c == '\r') {
            int d = getchar();
            if (d == '\n' || d == EOF) c = '\n';
            else ungetc(d, stdin);
        }
        if (c != '\n' && c != EOF) {
            uzun = 1;
            while (c != '\n' && c != EOF) c = getchar();
        }
    }

    if (u > 0 && hedef[u - 1] == '\r') hedef[--u] = '\0';

    for (char *p = hedef; *p != '\0'; p++) {
        if (*p == '|' || *p == '\t') *p = ' ';
    }
    kirp(hedef);

    if (uzun) {
        printf("Girdi cok uzun (en fazla %d karakter).\n", boyut - 1);
        hedef[0] = '\0';
        return 0;
    }
    return 1;
}

int secim_al(void) {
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

/* =========================================================================
   DOGRULAMA
   ========================================================================= */

int tc_gecerli_mi(const char *tc) {
    if (!tc || strlen(tc) != 11) return 0;
    for (int i = 0; i < 11; i++) {
        if (!isdigit((unsigned char)tc[i])) return 0;
    }
    if (tc[0] == '0') return 0;

#if TC_ALGORITMA_KONTROL
    int d[11];
    for (int i = 0; i < 11; i++) d[i] = tc[i] - '0';
    int tek  = d[0] + d[2] + d[4] + d[6] + d[8];
    int cift = d[1] + d[3] + d[5] + d[7];
    int d10  = (((tek * 7 - cift) % 10) + 10) % 10;
    if (d10 != d[9]) return 0;
    int toplam = 0;
    for (int i = 0; i < 10; i++) toplam += d[i];
    if (toplam % 10 != d[10]) return 0;
#endif
    return 1;
}

int telefon_duzenle(const char *girdi, char *cikti, size_t boyut) {
    char d[32];
    int n = 0;

    for (const char *p = girdi; *p != '\0'; p++) {
        if (isdigit((unsigned char)*p)) {
            if (n >= 20) return 0;
            d[n++] = *p;
        } else if (*p == '+' && p == girdi) {
            continue;
        } else if (*p == ' ' || *p == '-' || *p == '(' || *p == ')') {
            continue;
        } else {
            return 0;
        }
    }
    d[n] = '\0';

    char norm[40];
    if (n == 10 && d[0] != '0') {
        snprintf(norm, sizeof(norm), "0%s", d);
    } else if (n == 11 && d[0] == '0') {
        snprintf(norm, sizeof(norm), "%s", d);
    } else if (n == 12 && strncmp(d, "90", 2) == 0 && d[2] != '0') {
        snprintf(norm, sizeof(norm), "0%s", d + 2);
    } else {
        return 0;
    }

    if (strlen(norm) + 1 > boyut) return 0;
    strcpy(cikti, norm);
    return 1;
}

int oda_no_gecerli_mi(const char *s) {
    size_t n = strlen(s);
    if (n == 0 || n > 9) return 0;
    int harf_rakam = 0;
    for (size_t i = 0; i < n; i++) {
        unsigned char c = (unsigned char)s[i];
        if (isalnum(c)) harf_rakam = 1;
        else if (c != '-') return 0;
    }
    return harf_rakam;
}

/* =========================================================================
   TARIH (mktime kullanmaz: saat dilimi / yaz saati etkisi yok)
   ========================================================================= */

static int ay_gun_sayisi(int y, int m) {
    static const int gunler[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (m == 2 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0)) return 29;
    return gunler[m - 1];
}

/* Gregoryen takvim tarihi -> 1970-01-01'den beri gun sayisi */
static long gun_hesapla(int y, int m, int d) {
    y -= (m <= 2);
    long era = (y >= 0 ? y : y - 399) / 400;
    long yoe = y - era * 400;
    long doy = (153L * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

int tarih_ayristir(const char *tarih, char *normal, long *gun) {
    int y = 0, m = 0, d = 0, n;
    const char *p = tarih;

    for (n = 0; isdigit((unsigned char)*p) && n < 5; p++, n++) y = y * 10 + (*p - '0');
    if (n != 4 || *p != '-') return 0;
    p++;

    for (n = 0; isdigit((unsigned char)*p) && n < 3; p++, n++) m = m * 10 + (*p - '0');
    if (n < 1 || n > 2 || *p != '-') return 0;
    p++;

    for (n = 0; isdigit((unsigned char)*p) && n < 3; p++, n++) d = d * 10 + (*p - '0');
    if (n < 1 || n > 2 || *p != '\0') return 0;

    if (y < 1900 || m < 1 || m > 12 || d < 1 || d > ay_gun_sayisi(y, m)) return 0;

    if (normal) {
        char tmp[48];
        snprintf(tmp, sizeof(tmp), "%04d-%02d-%02d", y, m, d);
        memcpy(normal, tmp, 11);    /* 10 karakter + '\0' */
    }
    if (gun) *gun = gun_hesapla(y, m, d);
    return 1;
}

long bugun_gun(void) {
    time_t simdi = time(NULL);
    struct tm *yerel = localtime(&simdi);
    if (!yerel) return -1;
    return gun_hesapla(yerel->tm_year + 1900, yerel->tm_mon + 1, yerel->tm_mday);
}

void bugun_str(char *hedef, size_t boyut) {
    time_t t = time(NULL);
    struct tm *tm_info = localtime(&t);
    if (!tm_info || strftime(hedef, boyut, "%Y-%m-%d", tm_info) == 0) {
        snprintf(hedef, boyut, "0000-00-00");
    }
}
