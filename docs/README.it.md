# TagTinker per LilyGo T-Embed CC1101

[English](../README.md) | [Français](README.fr.md) | [Español](README.es.md) | **Italiano** | [Português](README.pt.md) | [Deutsch](README.de.md)

Port di [TagTinker](https://github.com/i12bp8/TagTinker) (Flipper Zero, GPL-3.0) sul
**LilyGo T-Embed CC1101** (ESP32-S3). Invia immagini BMP a tag elettronici da scaffale (ESL) a
infrarossi **di tua proprietà**. Protocollo: ricerche di [furrtek](https://www.furrtek.org/?a=esl).

> **Uso**: solo sui tuoi tag. Non modificare quelli di un negozio e non interferire con
> l'infrastruttura di terzi. Su molti tag, togliere la batteria cancella la programmazione: il tag
> diventa inutilizzabile.

Il CC1101 (radio sub-GHz) **non** viene usato: TagTinker funziona a infrarossi, tramite il LED IR
della scheda (GPIO 2).

## Ottenere il .bin (senza installare nulla)

1. Crea un repository GitHub (gratuito) e carica **tutto il contenuto** di questa cartella, compresa
   la cartella nascosta `.github`.
2. Scheda **Actions** → workflow *Build firmware* → attendi la fine (da 3 a 6 min la prima volta).
3. Apri l'esecuzione → **Artifacts** → `tagtinker-tembed` → due file:
   - `TagTinker-T-Embed-V<versione>.bin`: **quello da copiare sulla scheda SD** per il tuo Launcher.
   - `TagTinker-T-Embed-V<versione>-Full.bin`: immagine completa da scrivere all'indirizzo `0x0`
     (esptool / strumento web), solo se vuoi sostituire il firmware.

Alternativa locale: installa PlatformIO ed esegui `pio run -e t-embed-cc1101`; il binario si trova in
`.pio/build/t-embed-cc1101/TagTinker-T-Embed-V<versione>.bin`. Vedi «Sviluppo» più sotto.

## Utilizzo

1. Prepara un'immagine con lo strumento web di TagTinker: <https://i12bp8.github.io/TagTinker/>
   (scegli il profilo del tuo tag e scarica il BMP).
2. Copia il BMP in `/tagtinker/dropped/` sulla scheda SD (FAT32, SanDisk ≤ 32 GB consigliata da
   LilyGo; la cartella viene creata al primo accesso).
3. Sul T-Embed:
   - **Gestione tag**: salvare fino a 5 profili, scegliere il profilo attivo, aggiungere un codice a
     barre (1 lettera + 16 cifre), rinominare o eliminare un profilo. I profili restano nella
     memoria NVS.
   - **Invia immagine BMP** → scegli il file → scegli il Tag (saltato se ne hai uno solo) → pagina (0-7) → clic per inviare.
   - **Crea contenuto → QR code**: un elenco con *Nuovo QR code*, un codice dimostrativo (porta a
     questo progetto) e fino a 8 codici salvati. Scrivi un testo o un link con la tastiera (fino a
     100 caratteri; il tasto in basso a destra alterna maiuscole e minuscole), controlla
     l'anteprima, poi clicca per le azioni: invia, salva, modifica il testo, elimina. Quando invii
     scegli il Tag e la pagina; il codice è disegnato in nero su bianco, il più grande possibile
     per quel tag, con almeno 2 pixel per modulo. Un testo troppo lungo per il tag viene rifiutato.
   - **Impostazioni → Opzioni LED**:
     - *Colore*: 9 colori + «Personalizzato» (Rosso/Verde/Blu a passi di 5). **Anteprima dal
       vivo**: i LED cambiano mentre scorri l'elenco; pressione lunga = annulla e ripristina.
     - *Luminosità*: 0–100 % (0 % = LED spenti, anche durante l'invio).
     - *Opzioni effetto*: profilo (fisso, arcobaleno animato, impulso, cometa, scanner, respiro, con
       anteprima dal vivo) e velocità 1–10.
     - *Caricamento LED*: animazione durante l'invio di un'immagine: LED spenti, **lampeggio**
       mentre il tag si risveglia, **barra** che si accende LED dopo LED durante i dati e **3
       impulsi** alla fine. Colore regolabile (verde di default), disattivabile, con
       *Anteprima animazione* per vederla senza inviare nulla.
     Le impostazioni restano nella memoria NVS. GPIO15 resta attivo perché alimenta anche il CC1101
     e l'amplificatore audio.
   - Posiziona il LED IR **molto vicino** alla finestra IR del tag. Il pulsante annulla l'invio.

Comandi: **ruotare** = scegliere / cambiare un valore, **clic** = confermare, **pressione lunga** =
indietro.

## Cosa è portato / non portato

| Portato | Non portato |
|---|---|
| 5 profili con nome, rilevamento dei tag (tabella originale) | Tag a segmenti (nessuna immagine) |
| Invio di BMP mono e con colore d'accento rosso/giallo (BMP a 1 bit o 2 piani) | SmartTag Color 2.6 (tipo 1626) |
| Compressione auto / grezza / RLE, ripetizione dei frame | Broadcast (agisce su tutti i tag a portata) |
| Ridimensionamento automatico dell'immagine alla dimensione del tag | Rendering del testo, scansione NFC, plugin Wi-Fi |

## Verifiche fatte (su PC) e limiti

Fatto: i frame prodotti (ping, parametri, dati, aggiornamento, CRC) sono stati confrontati byte per
byte con il codice originale del Flipper su 6 048 combinazioni (immagini mono / 2 piani, varie
dimensioni, orientamenti del BMP, 3 modi di compressione, 6 modelli, 2 pagine), con decodifica di
impulsi RMT simulati. Il codice C++ compila senza avvisi contro simulacri delle API
Arduino/RMT/SD/TFT.

**Non verificato su hardware reale**: compilazione completa con PlatformIO, display, encoder, SD e,
soprattutto, l'emissione IR reale.

## Se non funziona

- **Schermo spostato / colori invertiti**: in `platformio.ini`, rimuovi `-DTFT_INVERSION_ON=1` o
  `-DCGRAM_OFFSET=1`. L'orientamento si regola in *Impostazioni*.
- **Encoder al contrario**: *Impostazioni → Avanzate → Verso della rotella*. Se salta più scatti,
  cambia `LatchMode::TWO03` in `FOUR3` in `input.cpp`.
- **Il tag non reagisce**:
  1. *Impostazioni → Impostazioni invio → Test LED IR (fotocamera)*: riprendi il LED con uno smartphone, deve
     risultare acceso. (Il test dimostra che il LED si accende, non che la modulazione sia fedele.)
  2. Alcuni T-Embed CC1101 Plus hanno un'emissione IR difettosa (vedi la issue n. 64 del
     repository LilyGo). Prova l'esempio `infrared_send_test` di LilyGo.
  3. **Punto debole noto**: i tag ESL si aspettano una portante di circa **1,25 MHz**. Il LED del
     T-Embed è pensato per telecomandi a 38 kHz; il suo stadio di pilotaggio può essere troppo
     lento o debole a quella frequenza e la portata è corta. Appoggia il LED al tag, oppure valuta
     un LED IR esterno veloce (GPIO libero da modificare in `board_pins.h`).
- **Errore «Immagine troppo pesante»**: in modalità grezza, un'immagine a 2 piani 800x480 supera i
  65 535 byte del campo «dimensione» del protocollo. Usa la compressione auto o RLE. (Il codice
  originale tronca in silenzio questo valore; questo port rifiuta invece di inviare un frame
  corrotto.)

## Lingue e font

Sei lingue: **inglese** (predefinita), **francese, spagnolo, italiano, portoghese, tedesco**
(Impostazioni → Lingua). L'interfaccia usa i font a pixel **Spleen** (8x16 per il corpo, 6x12 per i
piè di pagina): accenti Latin-1 completi (é è ê ë à â ç î ï ô ù û ü ñ ã õ ä ö ß ¿ ¡…). I caratteri
fuori da Latin-1 (`œ`, `’`, `€`, `…`) non si possono visualizzare: i testi li evitano e un test
rifiuta qualsiasi carattere assente dal font. La parola **«Tag»** indica le etichette elettroniche
in tutte le lingue.

Per rivedere o correggere le traduzioni: apri `docs/translations.csv` in un foglio di calcolo (una
riga per testo, una colonna per lingua, con il limite di larghezza), poi riporta le correzioni in
`src/strings.def` (vedi `docs/ARCHITECTURE.md`). `tools/export_translations.py` rigenera il CSV.

## Anteprima di mockup PNG (Modalità Dev)

> **Modalità Dev**: questo strumento e il test dei font compaiono in **Impostazioni → Avanzate**
> solo dopo aver attivato la Modalità Dev. L'accesso è nascosto (un codice speciale digitato
> nell'editor dei codici a barre invece di creare un profilo) e si disattiva dallo stesso menu
> Avanzate.

Per provare mockup dell'interfaccia alla dimensione reale dello schermo:

1. Crea PNG di **320 × 170 pixel** (8 bit per canale o meno, non interlacciati; la trasparenza viene
   composta su sfondo nero; i colori sono mostrati in 65 536 colori).
2. Copiali in **`/tagtinker/mockups/`** sulla scheda SD (cartella creata automaticamente).
3. **Impostazioni → Avanzate → Anteprima mockup PNG** e scegli un'immagine.

Nel visualizzatore: **rotella** = immagine successiva / precedente (ordine alfabetico), **clic** =
ricarica il file (utile se l'hai appena sostituito), **pressione lunga** = esci. Nulla viene
aggiunto sopra l'immagine: nessun testo, indicatore batteria nascosto. Un'immagine più piccola
viene centrata.

`docs/mockups/` contiene un **modello** (zone dell'interfaccia, griglia da 10 px) e due **esempi**
disegnati con i font e i colori reali. `python3 tools/make_mockup_samples.py` li rigenera.

**Impostazioni → Avanzate → Test dei caratteri** mostra tutti i caratteri dei due font e testi di esempio
nella lingua corrente, per verificare il rendering sul dispositivo.

## File di configurazione

`/tagtinkerconfig.conf`, **nella radice della scheda SD**, è gestito automaticamente:

- **Creato** al primo avvio con la scheda SD (impostazioni, lingua, profili).
- **Riletto a ogni avvio**: se lo hai modificato (per esempio su un PC), i tuoi valori vengono
  applicati. Nessuna azione nei menu.
- **Sempre aggiornato**: ogni modifica fatta nei menu viene riscritta nel file.
- **Aggiornato dalle nuove versioni**: se una versione aggiunge impostazioni, il file viene
  riscritto con le nuove chiavi, **mantenendo i tuoi valori**. Un file scritto da una versione più
  recente non viene mai sovrascritto da una più vecchia (utile con il Launcher).
- Senza scheda SD non cambia nulla: le impostazioni restano nella memoria interna (NVS).

Testo leggibile, una riga `chiave=valore`, `#` per un commento. Le chiavi sono **nomi**
(`led_color=green`), non numeri: il file resta valido da una versione all'altra. Una chiave
sconosciuta o un valore non valido viene ignorato. L'elenco dei profili viene sostituito solo se il
file contiene almeno un profilo valido. Esempio completo:
[tagtinkerconfig.example.conf](tagtinkerconfig.example.conf).

Valori: numeri 0-255 / 0-100 / 1-10 a seconda della chiave; colori `red green blue cyan magenta
yellow white orange purple custom`; effetti `static rainbow pulse comet scanner breathing`;
`keyboard=azerty|qwerty`; `compression=auto|raw|rle`; `language=en|fr|es|it|pt|de`.

## Note hardware

Gli 8 LED WS2812 integrati sono pilotati su GPIO14. La loro alimentazione condivisa GPIO15 resta
attiva per proteggere il CC1101 e l'amplificatore audio; una luminosità dello 0 % spegne i pixel
senza togliere questa alimentazione. FastLED usa il canale RMT 0; il trasmettitore IR usa il canale
RMT 1. Le temporizzazioni e i dati del protocollo IR non sono modificati.

L'indicatore di batteria nell'intestazione legge il misuratore BQ27220 e il caricatore BQ25896 via
I2C (sola lettura). Se i chip non rispondono, non viene mostrato nulla.

## Versionamento

Il firmware segue un versionamento progressivo: `V1.0`, `V1.1`, `V1.2`, ecc. Una correzione o
modifica mirata senza nuove funzioni incrementa la patch, per esempio `V1.2.1`.

**La versione si cambia in un solo punto**: `custom_version` in `platformio.ini`. Viene ripresa
automaticamente dal codice (menu principale), dal nome del binario e dal workflow GitHub. Storico:
vedi [CHANGELOG.md](../CHANGELOG.md) (in inglese).

## Sviluppo (VS Code + PlatformIO)

1. Installa [VS Code](https://code.visualstudio.com/) e l'estensione **PlatformIO IDE** (proposta
   automaticamente all'apertura della cartella). Apri questa cartella.
2. Compilare: pulsante ✔ della barra PlatformIO, oppure `pio run -e t-embed-cc1101`.
   Caricare: `pio run -e t-embed-cc1101 -t upload`.
3. **Prima di ogni commit**, esegui i controlli su PC (nessun hardware, pochi secondi):

   ```
   tools/host_tests/run.sh        # test: protocollo, traduzioni, profili, BMP, tastiera, LED, batteria
   tools/stubs/check_syntax.sh    # compilazione a vuoto di tutti i file del firmware
   ```

   Girano anche nel workflow GitHub, prima della compilazione del firmware.
4. Organizzazione del codice e regole per aggiungere una schermata, una lingua o un'impostazione:
   vedi [ARCHITECTURE.md](ARCHITECTURE.md) (in inglese). I commit seguono Conventional Commits.

## Licenza e crediti

GPL-3.0 (vedi `LICENSE`). Codice del protocollo (`src/tagtinker_proto.*`) ripreso da TagTinker
(i12bp8). Ricerca sul protocollo: furrtek. Piedinatura: repository ufficiale LilyGo
T-Embed-CC1101. Font: Spleen (BSD-2-Clause), decoder PNG: PNGdec (Apache-2.0). Dettagli in
`THIRD_PARTY.md`.
