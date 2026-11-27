# Divisorio a listelli motorizzati – ESPHome

Componente ESPHome `divisorio`: motore delle animazioni (onda, onda viaggiante, benvenuto), vista 3D sul web e driver del bus servo Feetech SCS (SCS0009) per la Waveshare Bus Servo Driver HAT (A).

## Installazione (una volta sola)
1. In ESPHome Builder crea un nuovo dispositivo e incolla il contenuto di [`esempi/divisorio.yaml`](esempi/divisorio.yaml). È l'unico file locale.
2. Nei *Secrets* di ESPHome servono `wifi_ssid`, `wifi_password`, `api_key`, `ota_password`.
3. Se prima avevi copiato il componente a mano, cancella la cartella `/config/esphome/components/divisorio`: non serve più.

## Aggiornamenti
Il componente e le entità arrivano da questo repository a ogni compilazione (`refresh: 0s`): per aggiornare basta **Installa**. Non serve copiare file né pulire la build.

| File | Contenuto |
|---|---|
| `components/divisorio/` | componente C++ + pagina 3D |
| `packages/divisorio-hw.yaml` | bus servo, entità di Home Assistant e di messa in servizio |
| `packages/divisorio-sim.yaml` | solo simulazione (nessun servo) |
| `esempi/divisorio.yaml` | il YAML locale da usare in ESPHome |

## Uso
- Vista 3D: `http://divisorio.local/divisorio`. Interfaccia ESPHome: `http://divisorio.local/`.
- Entità: *Modalità*, *Velocità onda*, *Ampiezza onda*, *Angolo manuale*, *Effetto benvenuto*, *Benvenuto*, *Stop listelli*, *Servo liberi*, più le entità di messa in servizio (categoria *Configurazione*).
- La pagina 3D carica Three.js da cdn.jsdelivr.net: il browser deve avere accesso a internet.

# Hardware: `packages/divisorio-hw.yaml`

Stesso componente, con `simulate: false` e il bus servo Feetech SCS (SCS0009) sulla UART della Waveshare Bus Servo Driver HAT (A).

## Prima di accendere
1. Senza servo: alimenta la scheda a 24 V e trova col tester quale pin del connettore servo è a 24 V. **Sfilalo** dal cavetto verso il bus: passano solo GND e DATA.
2. Buck 24 → 6 V: misura a vuoto, deve dare 6,0 V.
3. Servo: +6 V dal buck, GND in comune con buck e scheda, DATA dalla scheda. Per il primo servo usa un fusibile da 1–2 A.
4. Deviatore UART della scheda su **ESP32**.

## Flash
Il primo flash via USB (porta USB-C della scheda), i successivi via OTA.

## Messa in servizio (entità in HA o pagina web `http://divisorio.local/`)
1. **Scansione bus** → *Servo trovati* deve mostrare `1`. Pin dal datasheet: deviatore SW1 su ESP32 → GPIO19 = TX bus, GPIO18 = RX bus. Se resta "nessuno": **Scansione completa (tutti i baud)** e guarda nel log i "byte ricevuti dal bus".
2. **Assegnazione automatica ID** (consigliata): metti da parte il servo che deve restare ID 1, imposta *Prossimo ID* = 2 e attiva l'interruttore *Assegnazione automatica ID*. Collega i servo nuovi uno alla volta: ognuno riceve il prossimo ID, le protezioni e fa un movimento di conferma (0 → 30° → 0). Etichettalo e collega il successivo (puoi anche lasciare collegati quelli già fatti). *Ultimo ID assegnato* mostra il numero da scrivere sull'etichetta.
   In alternativa, a mano: **un servo alla volta sul bus**: *ID attuale* = 1, *ID nuovo* = 2 → **Cambia ID** → etichetta il servo → scollega → prossimo servo (ID nuovo = 3 …). Il servo con ID 1 va lasciato per ultimo.
3. Con tutti collegati: **Scansione bus**, poi **Applica protezioni** (coppia max 30%, sgancio al 50% per 0,2 s, coppia residua 0). **Spegni e riaccendi i servo** per applicare la coppia max.
4. Prova: *Modalità* = Manuale, *Angolo manuale* 0 → 90. *Servo diagnostica* = ID da osservare: angolo, carico, tensione, temperatura e stato in tempo reale.
5. Test gatti: frena un listello (o la squadretta) con le dita. Il servo deve mollare, *Listelli bloccati* va a 1 e nel log compare "OSTACOLO". Dopo 30 s riprova da solo.
6. **Servo liberi** = coppia off a tutti (i listelli si girano a mano). Per ripartire, cambia modalità.

## Taratura
- `degrees_per_step`: Manuale a 0° e poi a 90°, misura col goniometro l'angolo reale. Nuovo valore = 0,293 × 90 / angolo misurato.
- `zero_position`: da montato, posizione del servo con listello chiuso. Con *Servo liberi* chiudi il listello a mano: *Servo diag angolo* + 0 = valore attuale; zero_position = 358 + angolo letto / 0,293.
- `invert: true` se il listello gira al contrario.

## Note tecniche
- Registri SC: coppia max = **16** (EPROM, ‰), protezioni 37/38/39/19. Il **48 è il blocco EPROM**, non il torque limit come sugli ST/STS.
- Bus a 1 Mbps, sync write a 50 Hz a tutti i servo, lettura a rotazione di un servo per ciclo: ogni listello viene controllato circa 2 volte al secondo.
- All'accensione il firmware legge la posizione reale di ogni servo e riparte da lì: nessuno scatto.
