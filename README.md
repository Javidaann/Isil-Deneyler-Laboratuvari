# Is-l-Deneyler-Laboratuvar-
Bu projede, bir malzeme mühendisinin laboratuvarda sekiz farklı malzeme (alüminyum, bakır, demir, gümüş, altın, kurşun, titanyum ve cam) üzerinde dokuz ısıl deney yapmasını taklit eden, yalnızca C dilinde yazılmış ve yalnızca metin çıktısı üreten konsol tabanlı bir simülasyon geliştirilmiştir.


# Isıl Deneyler Laboratuvarı – C Konsol Simülasyonu


Bir malzeme mühendisinin laboratuvarda **8 malzeme** (Alüminyum, Bakır, Demir, Gümüş, Altın, Kurşun, Titanyum, Cam) üzerinde **9 ısıl deney** yapmasını taklit eden, yalnızca **C** ile yazılmış, yalnızca metin çıktısı üreten konsol programıdır.

## Deneyler
1. Isı Miktarı (Q = m·c·ΔT)
2. Sıcaklık Değişimi (ΔT = Q / (m·c))
3. Kütle Ölçümü (m = ρ·V)
4. Isı Sığası (C = ρ·V·c)
5. Boyca Uzama (ΔL = L0·α·ΔT)
6. Hacimce Genleşme (ΔV = V0·3α·ΔT)
7. Isı İletimi (P = k·A·(T1−T2)/d)
8. Isıtıcı Süresi (t = m·c·ΔT / P)
9. Isıl Denge / Kalorimetre

Her deney sekiz malzeme için ayrı hesaplanır; sonunda en yüksek ve en düşük sonucu veren malzeme yazdırılır. Menüde `0` ile çıkışta oturum özeti gösterilir.


## Teknik özellikler
- `struct` yok; malzeme verileri aynı indisli paralel `double` dizilerinde.
- Dizi erişimi yalnızca pointer aritmetiğiyle (`*(p + i)`).
- Her deneyde 8 elemanlı sonuç dizisi `calloc` ile ayrılır, `NULL` kontrolü yapılır, `free` ile serbest bırakılır.
- En yüksek/en düşük malzeme tek ortak fonksiyonla (`enBuyukEnKucuk`) bulunur; eşitlikte küçük indis.
- Negatif kütle/uzunluk/alan/hacim/kalınlık/güç ternary (`?:`) ile mutlak değere çevrilir.
- Sıfıra bölme durumlarında ve menü dışı seçimde uyarı verilip yeniden istenir.
- Küçük değerler otomatik alt birimde gösterilir (mJ, g, µm, mm³ …).

## Örnek çıktı (m = 1 kg, ΔT = 10 °C)
```
========== DENEY TUTANAĞI ==========
Mühendis : Ad Soyad
Sicil No : 12345
Deney 1 : Isı Miktarı (m = 1.00 kg, ΔT = 10.00 °C)
------------------------------------
Alüminyum  : Q = 9000.00 J  (cisim ısı aldı)
Bakır      : Q = 3850.00 J  (cisim ısı aldı)
...
------------------------------------
En yüksek : Alüminyum (9000.00 J)
En düşük  : Kurşun (1280.00 J)
```
