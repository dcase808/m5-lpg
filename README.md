# M5 FuelTrim — Logger korekt paliwowych OBD-II (Dodge Journey 3.6 ERB V6 + STAG 300-6 QMAX PLUS)

Program na **M5Stack Cardputer-Adv** (Stamp-S3A / ESP32-S3) z modułem **M5Stack CAN Unit (CA-IS3050G, U085)** do:
- odczytu korekt paliwowych **Bank 1 (cyl. 1-3-5)** i **Bank 2 (cyl. 2-4-6)**, sond O2 (`0x14`/`0x18`), podciśnienia **MAP**, kąta wyprzedzenia zapłonu (`0x0E`), napięcia PCM (`0x42`) oraz **odczytu i kasowania błędów DTC (Mode 03/07/04)** przez gniazdo OBD-II,
- podglądu na żywo na ekranie Cardputera oraz przez **otwarte WiFi na telefonie (bez haseł i logowania)** — czy mieszanka jest **BOGATO**, **OK** czy **UBOGO**, wraz z asymetrią `B1 − B2` i ochroną sond O2 pod pełnym obciążeniem,
- zapisu pełnych logów jazdy do pliku **CSV** (karta microSD lub automatycznie pamięć wewnętrzna flash LittleFS) i pobierania ich z telefonu,
- budowy czystej **mapy 3D `RPM × MAP [bar]`** (osobno dla **LPG B1/B2**, **PB B1/B2**, dwóch map różnicy **`LPG − PB (Bank 1)`** i **`LPG − PB (Bank 2)`** oraz porównywania dwóch osobnych plików `PB.csv` vs `LPG.csv`) wprost pod **AC STAG 300-6 QMAX PLUS** — z twardym odrzucaniem **Open Loop (+ 1,5 s wyciszenia)**, **hamowania silnikiem (DFCO)**, **zimnego silnika (< 80°C)** i **stanów przejściowych**.

---

## 1. Podłączenie sprzętu

### Krok A: Cardputer-Adv ↔ M5Stack CAN Unit (CA-IS3050G)
Podłącz oryginalnym przewodem **Grove (HY2.0-4P)** bezpośrednio do bocznego portu Grove w Cardputer-Adv:

| Przewód Grove | Cardputer-Adv | M5Stack CAN Unit (CA-IS3050G) |
|---|---|---|
| Czarny | `GND` | `GND` |
| Czerwony | `5V` | `5V` |
| Żółty | `GPIO 2` (`G2`) | `CAN_TX` (wyjście TWAI z ESP32) |
| Biały | `GPIO 1` (`G1`) | `CAN_RX` (wejście TWAI do ESP32) |

*(Gdybyś używał nietypowego/skrosowanego kabla, piny TX/RX można zamienić jednym klawiszem `S` na klawiaturze lub w zakładce Ustawienia WWW).*

### Krok B: M5Stack CAN Unit (złącze śrubowe HT3.96) ↔ Gniazdo OBD-II w Dodge Journey

| Zacisk CAN Unit | Pin gniazda OBD-II (J1962) | Sygnał w Dodge Journey 3.6 ERB |
|---|---|---|
| **H** (`CAN_H`) | **Pin 6** | CAN-C High (500 kbps, 11-bit) |
| **L** (`CAN_L`) | **Pin 14** | CAN-C Low (500 kbps, 11-bit) |
| **G** (`GND`) | **Pin 4 lub 5** | Masa sygnałowa (izolowana po stronie CA-IS3050G) |

> **Ważne:** Magistrala CAN-C w samochodzie ma już fabryczne terminatory 120 Ω (rezystancja między pinem 6 i 14 przy wyłączonym zapłonie wynosi ~60 Ω). **Nie dokładaj** zewnętrznego rezystora 120 Ω między H i L.
> Cardputer-Adv zasila się z własnej baterii lub z ładowarki USB-C (nie podłączaj +12V z pinu 16 OBD-II bezpośrednio do M5Stack!).

---

## 2. Wgranie programu (gotowy `.bin` z GitHub lub PlatformIO)

### Opcja A: Gotowy plik `.bin` z GitHub Releases (bez kompilacji!)
Po każdym pushu GitHub Actions automatycznie kompiluje firmware i publikuje dwa pliki w zakładce **Releases** (oraz w **Actions → Artifacts**):
- **`m5-lpg-cardputer-adv-full-0x0.bin`** — pełny obraz flash (bootloader + partycje + program). Wgraj od adresu **`0x0`** przez przeglądarkę ([ESP Web Tool](https://esp.huhn.me/)), M5Burner albo `esptool`:
  ```bash
  esptool.py --chip esp32s3 write_flash 0x0 m5-lpg-cardputer-adv-full-0x0.bin
  ```
- **`m5-lpg-cardputer-adv-app.bin`** — sama aplikacja (możesz wrzucić na kartę SD pod **M5Launcher** lub wgrać pod adres `0x10000`).

Aby wprowadzić **M5Stack Cardputer-Adv** w tryb wgrywania (**Download Mode**):
1. Przesuń boczny wyłącznik zasilania na **OFF**.
2. Wciśnij i przytrzymaj przycisk **G0**.
3. Podłącz kabel **USB-C** do komputera i puść przycisk **G0** (ekran pozostanie czarny).

### Opcja B: Własna kompilacja przez PlatformIO
1. Zainstaluj **VS Code** + wtyczkę **PlatformIO IDE** (lub samo `pio` CLI).
2. Otwórz folder tego projektu i wprowadź Cardputer-Adv w Download Mode (jak wyżej).
3. Wgraj firmware:
   ```bash
   pio run -e m5cardputer_adv -t upload
   ```
   *(Jeśli korzystasz z nowszego rdzenia Arduino-ESP32 3.x, w `platformio.ini` jest też gotowy profil `-e m5cardputer_adv_core3`).*

---

## 3. Połączenie z telefonu przez WiFi (bez haseł i logowania)

1. Po uruchomieniu Cardputer-Adv tworzy otwartą sieć WiFi:
   - **SSID:** `M5-FuelTrim` (otwarta, bez hasła)
2. Połącz telefon z tą siecią (jeśli telefon zapyta „Brak internetu — czy pozostać połączonym?”, wybierz **Tak / Zachowaj**).
3. Otwórz przeglądarkę i wejdź na:
   - **`http://192.168.4.1`** (lub `http://fueltrim.local`) — od razu otwiera się ekran korekt na żywo.

Nazwa sieci i adres są zawsze widoczne na **3. ekranie Cardputera** (klawisz `3`).

---

## 4. Jak stroić LPG STAG 300-6 QMAX PLUS na podstawie logów

### Interpretacja korekt (STFT + LTFT = SUMA)
- **Wartość dodatnia (`+8%`, `+15%`) → UBOGO (kolor czerwony/pomarańczowy):** ECU silnika wykrywa za mało paliwa i **dolewa** je wtryskami. W programie **AC STAG** trzeba **podnieść** mnożnik / komórkę mapy 3D o zbliżony procent (np. `+10%`).
- **Wartość ujemna (`-8%`, `-15%`) → BOGATO (kolor niebieski):** ECU wykrywa za dużo paliwa i **ujmuje** czas wtrysku. W **AC STAG** trzeba **obniżyć** mnożnik / komórkę mapy 3D (np. `-8%`).
- **Zakres `-5% .. +5%` → OK (kolor zielony):** mieszanka prawidłowa.
- **Asymetria `B1 − B2` > 5%:** jedna strona V6 (Bank 1: cyl. 1-3-5 lub Bank 2: cyl. 2-4-6) dostaje inną dawkę niż druga — sprawdź w **STAG 300-6 QMAX PLUS** korekcję banków / stan wtryskiwaczy na listwach lub nieszczelność dolotu po jednej stronie.
- **Open Loop pod dużym gazem (`MAP ≥ 0.75 bar`):** korekty STFT stają wtedy w miejscu — program automatycznie patrzy na napięcie sond **O2 B1S1** i **O2 B2S1**:
  - **≥ 0.78 V** → bezpiecznie bogato pod pełnym obciążeniem (`BOGATO (BUT OK)`),
  - **< 0.70 V** pod gazem → **UWAGA UBOGO POD BUTEM!** Koniecznie dolej gazu w górnym zakresie RPM/MAP lub ustaw dotrysk/przełączenie na benzynę w STAG!

### Zalecana procedura jazdy próbnej (PB vs LPG)
1. Rozgrzej silnik 3.6 ERB do temperatury roboczej (**> 80 °C** — zimne próbki są automatycznie odrzucane z mapy 3D).
2. Włącz zapis CSV (auto-startuje sam po wykryciu obrotów lub ręcznie przyciskiem `Start zapisu CSV` / klawiszem `R`). Ręczne zatrzymanie wstrzymuje autozapis do ręcznego startu albo zgaszenia silnika na ponad 15 s. Mapa na żywo zbiera kolejne jazdy (PB i LPG) aż do `Zeruj mape` lub restartu. Możesz włączyć **Tryb Turbo OBD** w Ustawieniach dla szybszego próbkowania korekt i MAP.
3. Zbierz mapę bazową na **`PB`** i jazdę na **`LPG`** (w jednym pliku przełączając `PB` ↔ `LPG` albo w dwóch osobnych plikach).
   - Próbki z **Open Loop (but)** + 1,5 s po powrocie, **hamowania silnikiem (DFCO)** oraz gwałtownych ruchów gazu są automatycznie odfiltrowywane z mapy 3D, a komórki z `< 15` próbkami są wyszarzone.
4. Po zatrzymaniu wejdź w zakładkę **Pliki**:
   - kliknij **Pobierz** (surowy CSV), **Analizuj** (jeden plik) albo **Porównaj PB vs LPG** (dwa osobne pliki),
   - przejrzyj osobne mapy **`LPG − PB (Bank 1)`** i **`LPG − PB (Bank 2)`**, podsumowanie korekcji banków i kliknij **Pobierz raport map STAG (.csv)** (średnikowy plik ze wszystkimi tabelami gotowy pod Excela obok AC STAG Synchro).
5. W zakładce **DTC** możesz w dowolnym momencie odczytać błędy zapisane/oczekujące (Mode 03/07) i je skasować (Mode 04).

---

## 5. Skróty klawiatury na Cardputer-Adv

| Klawisz | Działanie |
|---|---|
| `1`, `2`, `3`, `4` lub `Tab` | Zmiana ekranu (`LIVE` / `WYKRES` / `WIFI & LOG` / `CAN & POMOC`) |
| `F` | Przełączenie znacznika paliwa **`LPG` ↔ `PB`** |
| `R` lub przycisk `G0` | Start / Stop zapisu pliku CSV |
| `D` | Włącz / Wyłącz **Tryb DEMO 3.6 ERB** (symulacja jazdy V6 na biurku bez auta!). Zapis w DEMO tylko ręczny, do osobnych plików `demo_*.csv` |
| `B` | Przełączenie prędkości CAN (`Auto` / `500k` / `250k` / `125k`) |
| `S` | Zamiana pinów CAN TX/RX (`G2/G1` ↔ `G1/G2`) |
| `W` | Włącz / Wyłącz WiFi AP |
| `M` | Włącz / Wyłącz alarm dźwiękowy (buzzer) przy mocnym ubogo |
| `O` | Obrót ekranu o 180° (np. montaż do góry nogami) |

---

## 6. Format zapisywanego pliku CSV

Pliki zapisują się w folderze `/logs/` (najpierw na karcie **microSD**, a przy jej braku automatycznie w wewnętrznej pamięci **LittleFS** ok. 4.8 MB):

```
elapsed_ms,iso_time,fuel_mode,rpm,map_kpa,map_bar,load_pct,speed_kmh,throttle_pct,
stft1_pct,ltft1_pct,total1_pct,stft2_pct,ltft2_pct,total2_pct,bank_diff_pct,
o2_b1s1_v,o2_b2s1_v,mixture_state,fuel_status1,fuel_status2,coolant_c,iat_c,lambda,
timing_deg,ctrl_volt_v
```

---

## 7. Testy jednostkowe (na komputerze)

Logika dekodowania OBD-II, klasyfikacji mieszanki, mapy STAG `RPM × MAP`, eksportu CSV i zabezpieczeń logowania ma własne testy jednostkowe w `test/test_core.cpp`:

```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/obd_protocol.cpp src/fuel_trim.cpp test/test_core.cpp -o test_runner && ./test_runner
```
