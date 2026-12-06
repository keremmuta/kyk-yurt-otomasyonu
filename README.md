# KYK Yurt Otomasyonu

Yazilim Insaasi dersi projesi: KYK ogrenci yurdu yonetim, ariza ve izin otomasyon sistemi.
C dili (struct), konsol arayuzu (CLI), veriler sadece `.txt` dosyalarinda tutulur.

## Derleme ve calistirma

Proje klasorunde:

    gcc -std=c11 -Wall -Wextra -o kyk main.c storage.c ogrenci_izin.c ariza_rapor.c
    ./kyk            (Windows: kyk.exe)

Programi her zaman proje klasorunden calistirin. `data/` klasoru ve `.txt` dosyalari
ilk calistirmada otomatik olusturulur.

## Dosyalar

| Dosya | Gorev |
|---|---|
| `models.h` | Ortak struct'lar (Oda, Ogrenci, Ariza, Izin), sabitler ve durum metinleri |
| `storage.h/.c` | TXT dosya okuma/yazma (`load_*`, `save_*`), `init_storage`, `generate_next_id` |
| `ogrenci_izin.h/.c` | Oda, ogrenci yerlestirme/transfer, izin islemleri, geciken izin uyarisi |
| `ariza_rapor.h/.c` | Ariza takibi ve gunluk ozet raporu |
| `main.c` | Ana menu |

## Veri dosyalari (`data/`)

Her satir bir kayit, alanlar `|` ile ayrilir. Bos alan `-` olarak yazilir.

    rooms.txt    : oda_no|kapasite|mevcut_kisi|durum              (MUSAIT / DOLU)
    students.txt : id|ad_soyad|tc_no|telefon|oda_no|durum         (YURTTA / IZINDE)
    faults.txt   : id|oda_no|aciklama|oncelik|durum|tarih|cozum_notu
                   oncelik: ACIL / NORMAL    durum: ACIK / ISLEMDE / COZULDU
    leaves.txt   : id|ogrenci_id|baslangic|bitis|donus_tarihi|durum
                   durum: BEKLEMEDE / ONAYLANDI / GECIKTI / DONDU

ID bicimi: `OGR01`, `ARZ01`, `IZN01`. Tarih bicimi: `YYYY-MM-DD`.

## Ozellikler

- Oda kapasite kontrolu ile ogrenci yerlestirme ve oda transferi
- ACIL / NORMAL oncelikli ariza takibi, cozum notu zorunlu kapatma
- Tarih cakismasini onleyen izin sistemi, acilista geciken donus uyarisi
- Gunluk yurt doluluk, ariza ve izin ozet raporu
