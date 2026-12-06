#ifndef OGRENCI_IZIN_H
#define OGRENCI_IZIN_H

/* --- ODA --- */
void oda_ekle(void);
void odalari_listele(void);
void oda_kapasite_guncelle(void);
void oda_sil(void);

/* --- OGRENCI --- */
void ogrenci_ekle(void);
void ogrencileri_listele(void);
void ogrenci_ara(void);
void ogrenci_transfer(void);
void ogrenci_cikis(void);

/* --- IZIN --- */
void izin_olustur(void);
void izinleri_listele(void);
void izin_onayla(void);
void izin_reddet(void);
void izin_iptal(void);
void ogrenci_donus_yap(void);

/* Acilista cagrilir: durumlari gunceller ve geciken ogrencileri uyarir */
void geciken_izinleri_guncelle(void);
/* Sessiz senkronizasyon: izin/ogrenci durumlari ve oda dolulugu tarihe gore guncellenir */
void durumlari_senkronla(void);

#endif
