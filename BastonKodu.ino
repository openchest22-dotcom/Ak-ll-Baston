// --- PİN TANIMLAMALARI ---
// 1. Sensör (Örneğin aşağıyı tarayan)
const int trigPin1 = 2;
const int echoPin1 = 3;

// 2. Sensör (Örneğin yukarıyı tarayan)
const int trigPin4 = 4;
const int echoPin5 = 5;

// Diğer Bileşenler
const int tiltPin = 6;
const int buzzerPin = 7;

// --- ZAMANLAMA VE DURUM DEĞİŞKENLERİ ---
unsigned long oncekiZaman = 0;
bool buzzerDurumu = false;

// Tilt sensörünün normal (dik) durumdaki okuması. 
// Sensörün yönüne göre düşme anında bu LOW veya HIGH olabilir.
// Eğer baston düşünce alarm çalmıyor, dikken çalıyorsa buradaki LOW'u HIGH yap.
const int DUSME_DURUMU = LOW; 

void setup() {
  // Pin modlarını ayarlayalım
  pinMode(trigPin1, OUTPUT);
  pinMode(echoPin1, INPUT);
  
  pinMode(trigPin4, OUTPUT);
  pinMode(echoPin5, INPUT);
  
  // INPUT_PULLUP kullanarak dışarıdan direnç bağlama derdinden kurtuluyoruz.
  pinMode(tiltPin, INPUT_PULLUP); 
  
  pinMode(buzzerPin, OUTPUT);
  
  Serial.begin(9600); // Bilgisayardan test etmek istersen diye
}

void loop() {
  // 1. ÖNCE DÜŞME DURUMUNU KONTROL ET (En önemli şey bu!)
  int mevcutTilt = digitalRead(tiltPin);

  if (mevcutTilt == DUSME_DURUMU) {
    // Kullanıcı düştü! Mesafe falan umrumuzda değil, bas bas bağır!
    tone(buzzerPin, 2000); // 2000Hz yüksek ince bir ses
    // Düşme durumu bitene kadar burada kalır, başka işlem yapmaz
    return; 
  }

  // 2. DÜŞME YOKSA MESAFELERİ ÖLÇ (Normal Kullanım)
  long mesafe1 = mesafeOlc(trigPin1, echoPin1);
  long mesafe2 = mesafeOlc(trigPin4, echoPin5);

  // Sensörler bazen hata verip 0 okuyabilir, onları filtreleyelim
  if (mesafe1 == 0 || mesafe1 > 400) mesafe1 = 999;
  if (mesafe2 == 0 || mesafe2 > 400) mesafe2 = 999;

  // Güvenlik için iki sensörden Gelen EN YAKIN mesafeyi dikkate alıyoruz
  long enYakinMesafe = min(mesafe1, mesafe2);

  // 3. MESAFEYE GÖRE BUZZER TEPKİSİ VER
  if (enYakinMesafe <= 20) {
    // Çok tehlikeli bölge: Kesintisiz ses
    tone(buzzerPin, 1000); 
  } 
  else if (enYakinMesafe > 20 && enYakinMesafe <= 150) {
    // Uyarı bölgesi: Mesafeye göre hızlanan bip bip sesi
    
    // Mesafeyi (20 ile 150 arası) bekleme süresine (50ms ile 800ms arası) çeviriyoruz.
    // Yaklaştıkça sayı küçülecek ve bip sesleri hızlanacak.
    int beklemeSuresi = map(enYakinMesafe, 20, 150, 50, 800);
    
    unsigned long suAn = millis();
    
    // Eğer belirlenen süre geçtiyse buzzer'ın durumunu değiştir
    if (suAn - oncekiZaman >= beklemeSuresi) {
      oncekiZaman = suAn; // Zamanı güncelle
      
      if (buzzerDurumu) {
        noTone(buzzerPin); // Sus
        buzzerDurumu = false;
      } else {
        tone(buzzerPin, 1000, 50); // Sadece 50 milisaniye "bip" et
        buzzerDurumu = true;
      }
    }
  } 
  else {
    // Güvenli bölge (>150cm veya 999 hata kodu): Ses yok
    noTone(buzzerPin);
    buzzerDurumu = false;
  }
}

// Mesafe ölçümü yapan özel fonksiyonumuz (Ortalama Filtresi Eklendi!)
long mesafeOlc(int trig, int echo) {
  long toplamMesafe = 0;
  int gecerliOlcumSayisi = 0;

  // 3 defa peş peşe ölçüm yapıp ortalamasını alıyoruz
  for (int i = 0; i < 3; i++) {
    digitalWrite(trig, LOW);
    delayMicroseconds(2);
    digitalWrite(trig, HIGH);
    delayMicroseconds(10);
    digitalWrite(trig, LOW);
    
    long sure = pulseIn(echo, HIGH, 30000); // 30ms timeout ekledik ki sistem takılmasın
    long mesafeCm = sure / 58.2;

    // Eğer sensör saçmalayıp 0 veya çok uçuk bir değer döndürmediyse ortalamaya kat
    if (mesafeCm > 0 && mesafeCm <= 400) {
      toplamMesafe += mesafeCm;
      gecerliOlcumSayisi++;
    }
    
    delay(10); // Sinyallerin birbirine girmemesi için ölçümler arası çok ufak bir mola
  }

  // Eğer geçerli hiçbir ölçüm yapılamadıysa 0 döndür (loop içindeki filtre bunu 999 yapıp susturur)
  if (gecerliOlcumSayisi == 0) return 0;

  // Toplamı geçerli ölçüm sayısına bölerek net ortalamayı al
  return toplamMesafe / gecerliOlcumSayisi;
}
