# 🛟 AquaSOS — samonadmuchująca się boja ratunkowa

Autonomiczna boja ratunkowa zrzucana z drona albo rzucana ręcznie. Po uderzeniu o wodę sama się nadmuchuje (nabój CO₂), miga LED-em i podaje swoją pozycję na brzeg.

**Firmware:** Zephyr RTOS (nRF Connect SDK v2.7.0) · **MCU:** Wio-WM1110 (nRF52840 + Semtech LR1110) · **PCB:** Altium Designer  
Projekt grupowy realizowany na WETI Politechniki Gdańskiej z firmą **AREX** (Gdynia).

---

## ⚙️ Jak to działa

```mermaid
flowchart LR
    A["🚁 Dron / 🙋 ratownik"] -->|zrzut / rzut| B["Spadanie"]
    B --> C["💥 Uderzenie o wodę<br/>(akcelerometr > ~2g)"]
    C --> D["Servo zwalnia<br/>nabój CO₂"]
    D --> E["🛟 Boja nadmuchana"]
    E --> F["💡 LED miga 1×/s"]
    E --> G["📡 Pozycja przez LoRa<br/>(w trakcie prac)"]
```

## 🔁 Maszyna stanów

```mermaid
stateDiagram-v2
    [*] --> STANDBY
    STANDBY: STANDBY<br/>System OFF ~7.6 µA
    ARMED: ARMED<br/>odczyt akcelerometru co 50 ms
    INFLATING: INFLATING<br/>servo → 90°, CO₂
    DEPLOYED: DEPLOYED<br/>LED + nadawanie pozycji

    STANDBY --> ARMED: brak magnesu Hall > 2 s<br/>lub przycisk 3 s
    STANDBY --> STANDBY: fałszywy alarm
    ARMED --> INFLATING: uderzenie > ~2g
    INFLATING --> DEPLOYED: automatycznie
```

Wybudzenie z **System OFF** to pełny restart układu — firmware na starcie sprawdza `RESETREAS` i decyduje, czy przejść do `ARMED`, czy wrócić do uśpienia.

| Sygnał buzzera | Znaczenie |
|---|---|
| 1 × krótki | start OK (STANDBY) |
| 2 × średni | system uzbrojony (ARMED) |
| 3 × długi | inflacja wykonana |

## 🧩 Sprzęt

```mermaid
flowchart TB
    BAT["🔋 Li-ion (XT60)"] --> PWR["Buck TPS565208 + LDO<br/>3.3 V"]
    USB["USB-C"] --> PWR
    PWR --> MCU

    subgraph MCU["Wio-WM1110"]
        NRF["nRF52840<br/>Cortex-M4"] <-->|SPI| LR["LR1110<br/>LoRa + GNSS"]
    end

    HALL["Czujnik Halla"] -->|P0.08| NRF
    BTN["Przycisk S1"] -->|P0.18| NRF
    ACC["LIS3DHTR<br/>akcelerometr"] <-->|I²C P0.13/P0.14| NRF
    NRF -->|PWM P0.11| SERVO["Servo DS3225<br/>→ nabój CO₂"]
    NRF -->|P0.12 + 2N7002| BUZ["Buzzer"]
    NRF -->|P0.19| LED["LED ratunkowy"]
    SWD["J3 SWD"] -.-> NRF
```

<details>
<summary>📌 Pełne mapowanie pinów</summary>

| nRF52840 | Funkcja | Element |
|---|---|---|
| P0.12 | Buzzer (OUT) | CMI-1295 + 2N7002 |
| P0.18 | Przycisk (IN, active low) | S1 |
| P0.08 | Czujnik Halla (IN) | złącze J5 |
| P0.29 | Przerwanie akcelerometru (IN) | LIS3DHTR |
| P0.11 | Servo PWM 50 Hz (OUT) | DS3225, złącze J7 |
| P0.19 | LED (OUT) | APT1608SGC |
| P0.13 / P0.14 | I²C SCL / SDA | LIS3DHTR @ 0x19 |
| P0.06 | Power ENABLE (OUT) | regulator 3.3 V |
| P0.04 | Power CT (IN) | pomiar prądu |

</details>

## 📁 Struktura repozytorium

```
AquaSOS/
├── firmware/
│   ├── src/
│   │   ├── main.c        # inicjalizacja + maszyna stanów
│   │   ├── sensors.c/h   # Hall, przycisk, LIS3DHTR (I²C)
│   │   ├── servo.c/h     # PWM: 500 µs = uzbrojone, 2500 µs = zwolnione
│   │   ├── buzzer.c/h    # sygnały dźwiękowe
│   │   ├── led.c/h       # miganie 100 ms ON / 900 ms OFF
│   │   └── comms.c/h     # GNSS + LoRa (stub)
│   ├── boards/nrf52840dk_nrf52840.overlay   # piny płytki AquaSOS
│   ├── prj.conf
│   └── CMakeLists.txt
├── Hardware/             # projekt PCB w Altium (schematy, PCB, BOM)
└── notes.txt             # szczegółowa dokumentacja firmware (PL)
```

## 🚀 Build i wgrywanie

```bash
# nRF Connect SDK v2.7.0
west build -b nrf52840dk_nrf52840 firmware
west flash            # albo:
nrfjprog --family NRF52 --program build/zephyr/zephyr.hex --chiperase --verify
```

Programowanie przez **J-Link** podpięty do złącza **J3** (3.3 V, GND, SWDIO, SWDCLK). Logi `printk` można podglądać w J-Link RTT Viewer.

> SDK 2.7.0 nie ma definicji płytki Wio-WM1110, dlatego bazą jest `nrf52840dk_nrf52840`, a overlay nadpisuje tylko piny specyficzne dla AquaSOS.

## 🛠️ Stan projektu

- [x] Maszyna stanów i deep sleep (System OFF) z wybudzeniem przez Halla / przycisk
- [x] Sterowanie servo, buzzerem i LED
- [x] Odczyt akcelerometru LIS3DHTR i wykrywanie uderzenia
- [x] Projekt PCB płytki AquaSOS
- [ ] GNSS + LoRa na LR1110 (`comms.c` zwraca na razie stałą pozycję)
- [ ] Kalibracja progu uderzenia i czasu potwierdzenia Halla na prawdziwym sprzęcie
- [ ] Watchdog, rzadsze nadawanie po długim czasie w wodzie

---

📚 Szczegóły (decyzje projektowe, PWM serwa, opis rejestrów, flashowanie): [`notes.txt`](notes.txt)
