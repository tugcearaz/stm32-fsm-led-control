# STM32 FSM LED Control

STM32F103C8T6 (Blue Pill) üzerinde sonlu durum makinesi (FSM) ile çalışan LED kontrol uygulaması. LED'in kaç kez yanıp söneceği butonla ayarlanır ve bu ayar Flash belleğe kaydedildiği için güç kesilse de korunur.

## Nasıl çalışır?

- LED, `LED_ON`, `LED_OFF` ve `WAIT` durumlarından oluşan bir FSM ile yönetilir. Durum geçişleri TIM2 kesmesi (interrupt) içinde yapılır.
- Her döngüde LED belirlenen sayıda (4–7) yanıp söner, ardından bekleme durumuna geçer.
- PA0'daki butona her basışta yanıp sönme sayısı bir artar (7'den sonra 4'e döner). Yükselen kenar algılama ve debounce uygulanır.
- Güncel değer Flash belleğin son sayfasına (`0x0800FC00`) yazılır. Açılışta okunur, geçersizse varsayılan değer (4) kullanılır.
- Güç verilirken buton 3 saniye basılı tutulursa ayar fabrika değerine döner.

## Kullanılanlar

STM32 HAL, GPIO, TIM2 interrupt, Flash sayfa silme ve yazma, `volatile` değişkenler

## Teknolojiler

C, STM32CubeIDE, STM32 HAL
