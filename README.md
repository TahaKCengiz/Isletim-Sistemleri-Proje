# İşletim Sistemleri – Üretici-Tüketici Projesi

Sakarya Üniversitesi, Bilgisayar Mühendisliği – 2026–2027 Güz Dönemi

## Projenin Amacı

Bu proje, C dili ve POSIX Threads (pthread) kullanılarak geliştirilen çok iş parçacıklı bir üretici-tüketici simülasyonudur. Üreticiler sınırlı kapasiteli tamponlara veri ekler, tüketiciler ise bu verileri alır ve gerektiğinde başka bir tampona aktarır. Mutex ve koşul değişkenleri ile senkronizasyon sağlanır. İzleyici iş parçacığı kilitlenmeleri (deadlock), bloke olan iş parçacıklarını ve kaynak çekişmesini takip eder.

## Derleme ve Çalıştırma

Proje Windows ortamında MinGW (GCC) ve `mingw32-make` kullanılarak derlenmiştir. MinGW araçlarının PATH ortam değişkenine eklenmiş olması gerekir. PowerShell üzerinden proje klasöründe aşağıdaki komutlar çalıştırılır:

```powershell
git clone https://github.com/TahaKCengiz/Isletim-Sistemleri-Proje.git
cd Isletim-Sistemleri-Proje
mingw32-make
```

Derleme sonucunda `producer_consumer.exe` adlı çalıştırılabilir dosya oluşur. Deneyler aşağıdaki komutlarla ayrı ayrı çalıştırılır:

```powershell
.\producer_consumer.exe configs/deney1.txt
.\producer_consumer.exe configs/deney2.txt
.\producer_consumer.exe configs/deney3.txt
.\producer_consumer.exe configs/deney4.txt
.\producer_consumer.exe configs/deney5.txt
```

## Deneyler

Her deney 60 saniye sürer.

| Deney | Üretici | Tüketici | Tampon | Amaç |
|---|---|---|---|---|
| 1 – Düşük yük | 2 (10 ms) | 2 (10 ms) | A[6] | Düşük iş yükünde sistem davranışını incelemek. |
| 2 – Yüksek yük | 10 (10 ms) | 10 (10 ms) | A[20] | Yüksek eşzamanlılık altında performansı ölçmek. |
| 3 – Kilitlenme | 4 (10 ms) | 5 (10 ms) | A[5], B[5] | Zıt kilit alma sıralarıyla yapay deadlock oluşturmak ve tespit etmek. |
| 4 – Darboğaz | 4 (50 ms) | 10 (10 ms) | A[5] | Yavaş üretim nedeniyle tüketicilerin bekleme durumlarını incelemek. |
| 5 – Döngüsel bağımlılık | 2 (100 ms) | 10 (10 ms) | A[5], B[5] | Tamponlar arasındaki döngüsel veri akışını incelemek. |

## Yapılandırma ve Çıktılar

`configs/` klasöründeki dosyalardan tampon kapasiteleri, üretici-tüketici bağlantıları, işlem aralıkları (ms) ve çalışma süresi (saniye) değiştirilebilir.

Program, üretim ve tüketim işlemlerini, beklemeleri ve kilitlenmeleri terminale ve `log.txt` dosyasına yazar. Deney sonunda verim (throughput), ortalama bekleme süresi, bloke olma süreleri ve kilitlenme sayısı/sıklığı raporlanır.

Her çalıştırmada `log.txt` yeniden oluşturulur. Önceki deneylere ait kayıtlar depodaki `deney1_sonuc.txt` – `deney5_sonuc.txt` dosyalarında bulunur.
