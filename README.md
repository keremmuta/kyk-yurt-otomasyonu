# KYK Yurt Otomasyonu

Yazilim Insaasi dersi projesi: KYK ogrenci yurdu yonetim, ariza ve izin otomasyon sistemi.
C dili (struct), konsol arayuzu (CLI), veriler sadece `.txt` dosyalarinda tutulur.

## Derleme ve calistirma

Proje klasorunde:

    gcc -std=c11 -Wall -Wextra -o kyk main.c storage.c utils.c ogrenci_izin.c ariza_rapor.c
    ./kyk            (Windows: kyk.exe)

veya `make` (derler), `make run` (derler ve calistirir), `make clean`.

Programi her zaman proje klasorunden calistirin. `data/` klasoru ve `.txt` dosyalari
ilk calistirmada otomatik olusturulur.

## Dosyalar

| Dosya | Gorev |
|---|---|
| `models.h` | Ortak struct'lar (Oda, Ogrenci, Ariza, Izin), sabitler ve durum metinleri |
| `utils.h/.c` | Girdi okuma, dogrulama (TC, telefon, oda no, tarih), tarih hesabi |
| `storage.h/.c` | TXT dosya okuma/yazma (`load_*`, `save_*`), `init_storage`, `generate_next_id` |
| `ogrenci_izin.h/.c` | Oda, ogrenci, izin islemleri ve durum senkronizasyonu |
| `ariza_rapor.h/.c` | Ariza takibi ve gunluk ozet raporu |
| `main.c` | Ana menu |

## Veri dosyalari (`data/`)

Her satir bir kayit, alanlar `|` ile ayrilir. Bos alan `-` olarak yazilir.

    rooms.txt    : oda_no|kapasite|mevcut_kisi|durum              (MUSAIT / DOLU)
    students.txt : id|ad_soyad|tc_no|telefon|oda_no|durum         (YURTTA / IZINDE / AYRILDI)
    faults.txt   : id|oda_no|aciklama|oncelik|durum|tarih|cozum_notu
                   oncelik: ACIL / NORMAL    durum: ACIK / ISLEMDE / COZULDU
    leaves.txt   : id|ogrenci_id|baslangic|bitis|donus_tarihi|durum
                   durum: BEKLEMEDE / ONAYLANDI / GECIKTI / DONDU / REDDEDILDI / IPTAL

ID bicimi: `OGR01`, `ARZ01`, `IZN01` (mevcut en buyuk numaranin bir fazlasi; silinen/ayrilan
kayitlarin ID'si tekrar kullanilmaz). Tarih bicimi: `YYYY-MM-DD`.

## Ozellikler

- Oda ekleme, kapasite guncelleme, bos odayi silme; kapasite kontrolu ile ogrenci yerlestirme ve transfer
- Ogrenci arama (ID / ad soyad / TC) ve yurttan ayrilis (kayit silinmez, durum AYRILDI olur, oda bosalir)
- ACIL / NORMAL oncelikli ariza takibi, cozum notu zorunlu kapatma, durum ve oda filtresi
- Izin sistemi: olusturma, onaylama, reddetme, iptal, donus kaydi; tarih cakismasi onlenir
- Ogrenci durumu izin **baslangic tarihine** gore otomatik IZINDE olur; suresi gecen izin GECIKTI olur
  ve acilista uyari verilir
- Gunluk yurt doluluk, ariza ve izin ozet raporu

## Dogrulama ve veri guvenligi

- TC: 11 hane, sadece rakam, 0 ile baslamaz, ayni TC iki aktif ogrencide olamaz.
  Resmi TC algoritmasini da denetlemek icin `utils.h` icinde `TC_ALGORITMA_KONTROL` degerini 1 yapin.
- Telefon: 05XXXXXXXXX bicimine cevrilir (bosluk, tire, parantez, +90 kabul edilir).
- Tarihler takvime gore dogrulanir (artik yil dahil), `YYYY-MM-DD` olarak kaydedilir; gecmis tarihli izin acilamaz.
- Cok uzun girdi sessizce kesilmez, hata verilir.
- Oda doluluk bilgisi her islemde ogrenci listesinden yeniden hesaplanir (tek dogru kaynak ogrenci kayitlari).
- Dosyalar once gecici dosyaya yazilip yerine konur. Bir `.txt` dosyasinda bozuk satir varsa program
  uyari verir ve o dosyaya yazmayi reddeder; bozuk satirlar sessizce silinmez. Dosyayi elle duzeltip
  yeniden calistirin.
- Oda, ogrenci veya izin dosyalarindan biri bozuksa durum/doluluk senkronizasyonu yapilmaz ve veri
  degistiren butun islemler (ekleme, transfer, izin onayi vb.) durdurulur; boylece yarim okunan veriyle
  baska bir dosya yanlis guncellenmez. Listeleme ve rapor islemleri calismaya devam eder.
- Ogrenci aramasi buyuk/kucuk harf ve Turkce karakterlere duyarsizdir (`sener` ile `SENER`/`Sener` eslesir).
- Ariza listesinde ACIL, NORMAL, sonra (dosya elle bozulduysa) taninmayan oncelikli kayitlar gosterilir.
