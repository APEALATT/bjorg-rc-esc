# Bjørg: RC-styring av to børstede ESC-er med Arduino

Arduino-kode som leser gass og styring fra en RC-mottaker og styrer to børstede ESC-er (Hobbywing QuicRun 1060). Styringen skjer med fartsforskjell mellom venstre og høyre motor (differensialtrekk). Prosjektet er en del av Bjørg, en autonom vann-bøyle med vannjet, og dette er testoppsettet for fremdriften.

> **Status:** Testfase. Ingenting er montert i båten ennå.

## ⚠️ Sikkerhet først

Dette er en krets med høye strømmer fra et LiPo-batteri. Under første test brant to jumper wires (0,5 mm) opp, fordi de ble brukt til motorstrøm. Ta derfor med deg dette:

- **Aldri bruk jumper wires til effekt.** De tåler 1–3 A. Bruk minst **2,5 mm² (14 AWG)** ledning fra batteri til ESC-er.
- **Sett inn en sikring** (bilsikring, ca. 15 A) i plusslederen rett etter batteriet.
- **ESC-ene har ingen reversbeskyttelse.** Sjekk polariteten før du kobler til.
- **Test uten pumpe først**, med én ESC om gangen, og mål gjerne strømmen.
- Hold LiPo-batteriet unna brennbart materiale, og kontroller det for oppsvulming etter uhell.
- Bruk på eget ansvar. Koden og beskrivelsen leveres som de er, uten garanti.

## Komponenter

| Del | Beskrivelse |
|---|---|
| Mikrokontroller | Arduino (Uno-kompatibel) |
| ESC | 2× Hobbywing QuicRun WP-1060 (børstet, 60 A) |
| Motorer | 2× RS-550S-18V (Liang Ye) |
| Batteri | 3S LiPo 1300 mAh, 35C, Deans-kontakt |
| Mottaker | RC-mottaker med minst 2 kanaler |
| Sikring | Bilsikring ca. 15 A med holder |
| Diode | 1N4007 eller 1N5819 (til Vin) |

## Kretsoppsett

```
Batteri + ─ sikring ─┬─ ESC 1 +
                     ├─ ESC 2 +
                     └─ diode (stripen mot Arduino) ─ Arduino Vin
Batteri − ───────────┬─ ESC 1 −
                     ├─ ESC 2 −
                     ├─ Arduino GND
                     └─ Mottaker −
```

| Fra | Til |
|---|---|
| Mottaker, gasskanal | Arduino **A0** |
| Mottaker, styrekanal | Arduino **A1** |
| Arduino pinne **6** | Signalledning, venstre ESC |
| Arduino pinne **5** | Signalledning, høyre ESC |
| Arduino 5V | Mottaker + |
| Felles GND | Batteri, begge ESC-er, Arduino og mottaker |

Viktig å huske:

- **ESC-enes røde BEC-ledning kobles ikke til noe.** Bare signal og jord fra hver ESC går til Arduino.
- Arduino mates fra batteriet via en diode (reversbeskyttelse) til **Vin**, aldri til 5V-pinnen.
- De tykke ledningene brukes bare til ESC-ene. Arduino og mottaker trekker lite strøm, og får en tynn avgrening etter sikringen.
- Koble fra USB når batteriet er tilkoblet.

## Slik fungerer koden

1. **Oppstart:** Arduino sender 1500 µs (nøytral) til begge ESC-er i 4 sekunder, mens ESC-ene kalibrerer og piper.
2. **Lesing:** `pulseIn` måler pulsbredden fra mottakeren (A0 og A1).
3. **Sikkerhet:** Uteblir signalet, stoppes begge motorer.
4. **Beregning:** Gassen (1500–1660 µs) gjøres om til fart (0–1), og styringen gjøres om til sving (−1 til 1) rundt hvileverdien.
5. **Fordeling:** Svinger du til en side, bremses motoren på den siden.
6. **Utgang:** Pulser mellom 1500 µs (stopp) og 2000 µs (full fart) sendes til ESC-ene med `Servo`-biblioteket.

### Verdier du må tilpasse

| Konstant | Standard | Betydning |
|---|---|---|
| `STYRE_SENTER` | 1440 µs | Hvileverdi på styrekanalen. Mål din egen i Serial Monitor. |
| `STYRE_DODSONE` | 30 µs | Området rundt senter som ignoreres. |
| Gass maks | 1660 µs | Pulsbredden ved full gass. Mål din egen sender. |
| Gass-dødsone | 1550 µs | Gass under dette regnes som stopp. |

## Første oppstart

1. Slå på senderen, og la gasspaken stå i nøytral.
2. Last opp sketchen (`Bjorg/Bjorg.ino`) og åpne Serial Monitor på 9600 baud.
3. Koble til batteriet (med sikring). Vent på pipene: ett pip per celle (3 pip = 3S) og så ett langt pip.
4. Kontroller i Serial Monitor at `V` og `H` er 1500 i hvile.
5. Gi litt gass, og test styringen til begge sider. Går en motor feil vei, bytter du de to motorledningene på den ESC-en.

## Feilsøking

| Symptom | Mulig årsak |
|---|---|
| Ingen pip fra ESC | Signal eller felles GND mangler, eller ESC mangler strøm. |
| `gass: 0` og `styre: 0` | Mottakeren gir ikke signal på A0/A1. |
| Motor kryper i nøytral | Gassens dødsone er for liten, eller senderen har trim. |
| Arduino resetter | Svak forsyning eller dårlig skjøt på pluss. |
| Svinger feil vei | Bytt pinne 5 og 6 eller snu kanalen på senderen. |

## Lisens

MIT. Se [LICENSE](LICENSE).
