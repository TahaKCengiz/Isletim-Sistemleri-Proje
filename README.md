# İşletim Sistemleri – Üretici-Tüketici Projesi

Sakarya Üniversitesi, Bilgisayar Mühendisliği – 2026–2027 Güz Dönemi

## Projenin Amacı

Bu proje, C dili ve POSIX Threads (pthread) kullanılarak
geliştirilen çok iş parçacıklı bir üretici-tüketici simülasyonudur.

Üreticiler sınırlı kapasiteli tamponlara veri ekler, tüketiciler
ise bu verileri alır ve gerektiğinde başka bir tampona aktarır.
Mutex ve koşul değişkenleri ile senkronizasyon sağlanır.

İzleyici iş parçacığı kilitlenmeleri (deadlock), bloke olan
iş parçacıklarını ve kaynak çekişmesini takip eder.

## Derleme ve Çalıştırma

Linux veya WSL ortamında GCC ve Make kurulu olmalıdır.

```bash
git clone https://github.com/TahaKCengiz/Isletim-Sistemleri-Proje.git
cd Isletim-Sistemleri-Proje
make
```

Derleme sonucunda `producer_consumer` adlı çalıştırılabilir
dosya oluşur.

Deneyler aşağıdaki komutlarla ayrı ayrı çalıştırılır:

```bash
./producer_consumer configs/deney1.txt
./producer_consumer configs/deney2.txt
./producer_consumer configs/deney3.txt
./producer_consumer configs/deney4.txt
./producer_consumer configs/deney5.txt
```

## Deneyler

Her deney 60 saniye sürer.

| Deney | Üretici | Tüketici | Tampon | Amaç |
|---|---|---|---|---|
| 1 – Düşük yük | 2 (10 ms) | 2 (10 ms) | A[6] | Düşük iş yükünde sistem davranışını incelemek. |
| 2 – Yüksek yük | 10 (10 ms) | 10 (10 ms) | A[20] | Yüksek eşzamanlılık altında performansı ölçmek. |
| 3 – Kilitlenme | 4 (10 ms) | 5 (10 ms) | A[5], B[5] | Yapay deadlock oluşturmak ve tespit etmek. |
| 4 – Darboğaz | 4 (50 ms) | 10 (10 ms) | A[5] | Yavaş üretim nedeniyle tüketicilerin bekleme durumlarını incelemek. |
| 5 – Döngüsel bağımlılık | 2 (100 ms) | 10 (10 ms) | A[5], B[5] | Tamponlar arasındaki döngüsel veri akışını incelemek. |

## Yapılandırma

`configs/` klasöründeki dosyalardan aşağıdaki parametreler
değiştirilebilir:

- Tampon kapasiteleri
- Üretici ve tüketici sayıları
- Üretici-tüketici bağlantıları
- Üretim ve tüketim aralıkları
- Programın çalışma süresi

## Program Çıktıları

Program, işlemleri terminale ve `log.txt` dosyasına kaydeder.
Deney sonunda aşağıdaki performans metrikleri raporlanır:

- Toplam üretilen ve tüketilen veri sayısı
- Verim (Throughput)
- Ortalama bekleme süresi
- İş parçacıklarının bloke olma süreleri
- Kaynak çekişmesi
- Kilitlenme sayısı ve sıklığı

Her çalıştırmada `log.txt` yeniden oluşturulur.

Önceki deneylere ait kayıtlar `deney1_sonuc.txt` –
`deney5_sonuc.txt` dosyalarında bulunmaktadır.
