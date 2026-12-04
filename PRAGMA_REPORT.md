# Pragma HLS — ascon-sha3-hybrid-hls

Questo documento raccoglie le direttive `#pragma HLS` applicate al codice nel tempo: quelle iniziali, quelle di oggi e il motivo di ogni cambio. Le modifiche alla logica del codice sono in `OTTIMIZZAZIONI_LOGICHE.md`; il dettaglio di ogni passo è nella voce del `LOGBOOK.md` indicata.

Fonti: `LOGBOOK.md` (LOG-003 … LOG-017), i report in `docs/reports/` (analisi delle pragma iniziali: `report_pragma_HLS_hash.md`, `pragma-analysis.docx`, `HLS_Pragma_Report.docx`; esperimenti E0…E12 e NE0: `ASCON-SHA_PERFORMANCE.docx`) e i commenti `[WAS]` / `[OPT]` / `[EXPLORED]` nel codice.

---

## 1. Legenda

| Pragma | Effetto |
|---|---|
| `INLINE` | Fonde la funzione nel chiamante: niente gerarchia, lo scheduler ottimizza attraverso il confine di funzione. |
| `INLINE off` | La funzione resta un blocco RTL separato: un'istanza sola, riusata da tutte le call-site. |
| `PIPELINE II=N` | Una nuova iterazione del loop parte ogni N cicli. Srotola completamente i loop annidati. |
| `UNROLL` | Copie parallele del corpo del loop: più area, più parallelismo. |
| `ARRAY_PARTITION complete` | L'array diventa registri separati, accessibili tutti nello stesso ciclo. |
| `LOOP_TRIPCOUNT` | Numero di iterazioni da usare nei report per i loop con limite noto solo a runtime. Non cambia l'hardware. |
| `INTERFACE` | Protocollo delle porte del top: `axis` (AXI4-Stream), `s_axilite` (registri AXI4-Lite), `ap_ctrl_hs` / `ap_ctrl_none` (controllo). |
| `ALLOCATION` | Limita il numero di istanze di una funzione o di un operatore. |

**Tre regole di interazione** che spiegano quasi tutte le scelte del progetto:
1. **`PIPELINE` su un loop srotola i loop interni.**
2. **Il parallelismo richiede porte di memoria:** senza `ARRAY_PARTITION` le copie parallele si contendono le porte della RAM e l'II reale peggiora. `ARRAY_PARTITION` da sola però non srotola nulla: toglie il limite delle porte, l'unroll lo fanno `UNROLL` o `PIPELINE` sul loop padre (correzione annotata `[FIX comment]` nel codice, LOG-006).
3. **Un loop con limite noto solo a runtime non si può srotolare**, si può solo mettere in pipeline. Nell'Hybrid il numero di round (12 o 24) e di righe del χ (5 o 25) dipende da `mode`.

---

## 2. Pragma iniziali (dopo la ristrutturazione LOG-001)

La prima versione HLS del codice aveva già un set di pragma, analizzato nei report di `docs/reports/`. La tesi di quell'analisi: quasi tutte le differenze tra le tre varianti si spiegano con **due cause**:
- la `union` sullo stato in `hash.h` rende `st` non partizionabile, quindi lo stato sta in una RAM e la strategia è necessariamente *area-first*;
- nell'Hybrid i limiti dei loop dei round e del χ dipendono da `mode`, quindi quei loop non si possono srotolare.

**Caratteristiche del set iniziale**
- Funzioni foglia (`theta`, `rho_pi`, `chi`, `iota`, `diffusion`) con `INLINE`; permutazione `keccakf_asconp12` con `INLINE off`.
- Loop interni a 5 iterazioni con `PIPELINE II=1` invece di `UNROLL`, per risparmiare area.
- Standalone: partizionamento di `bc[5]`, `PIPELINE` su `rounds_loop` e su `top_chi` attivi (limiti costanti).
- Hybrid: le stesse pragma **commentate**, perché i limiti dipendono da `mode`.
- `absorbing_loop` senza pragma: la chiamata alla permutazione al suo interno farebbe esplodere le risorse.
- `ARRAY_PARTITION` sullo stato commentata per via della `union`.

**Problemi trovati dall'analisi**

| Problema | Dove | Correzione (LOG-003) |
|---|---|---|
| Nessuna `INTERFACE` sul top `hash_top` | tutte | aggiunta, poi commentata (§4) |
| Nessun `LOOP_TRIPCOUNT`: latenze "?" nei report | loop a limite runtime | aggiunto su `rounds_loop`, `top_chi`, `absorbing_loop`, `output_loop` |
| `bc[5]` non partizionato nell'Hybrid: secondo collo di bottiglia dopo lo stato | `theta`, `chi`, `diffusion` | `ARRAY_PARTITION complete` riattivata |
| `PIPELINE` annidate ridondanti | `theta_D` / `theta_D_loop` | `PIPELINE` solo sul loop interno |
| Pragma diverse tra varianti a parità di loop | `squeezing_*`, `output_loop` | uniformate a `PIPELINE II=1` |
| Unica istanza del core solo "sperata" | `keccakf_asconp12` | proposta `ALLOCATION`, poi risultata ridondante (§3) |

---

## 3. LOG-003 — Pass pragma-only (area-first)

Prima ottimizzazione senza toccare la logica, stesse scelte nelle tre varianti dove applicabili. Obiettivo: area minima, `II=1` solo dove l'accesso allo stato lo consente. È la configurazione della baseline misurata in `OTTIMIZZAZIONI_LOGICHE.md`.

| Dove | Pragma | Motivo |
|---|---|---|
| `keccakf_asconp12` | `INLINE off` | Una sola istanza della permutazione, condivisa da init, absorb e final |
| `hash`, `hash_init/update/final` | `INLINE` | Tutte le call-site della permutazione nello stesso scope del top |
| `theta`, `rho_pi`, `chi`, `iota`, `diffusion` | `INLINE` | Una sola copia di ogni passo nel datapath, nessun overhead di chiamata |
| `bc[5]` e tabelle di costanti | `ARRAY_PARTITION complete` | Registri invece di ROM/RAM: porte libere |
| `theta_D_loop`, `bc_cp_chi`, `chi_nlin`, `bc_cp_diff`, `init_loop`, `output_loop`, `squeezing_*` | `PIPELINE II=1` | Al massimo 1–2 accessi allo stato per iterazione |
| `theta_C`, `rho_pi_loop` | `PIPELINE` (II libero) | Più di 2 accessi allo stato per iterazione |
| `rounds_loop`, `top_chi`, `absorbing_loop`, `output_loop` | `LOOP_TRIPCOUNT` | Limiti per i report di latenza |

- **`rounds_loop`:** nessuna `PIPELINE` nell'Hybrid (limite runtime) e nello SHA-3 standalone (troppa area, esperimento E5 in §5); mantenuta in Ascon, dove un round lavora su sole 5 word (esperimento NE0).
- **`ALLOCATION instances=1` non usata:** i report post-route mostrano una sola istanza `grp_keccakf_asconp12_1` in tutte le varianti, quindi `INLINE off` basta (LOG-005).
- **Nota successiva (LOG-013):** per la memoria della `union` HLS 2025.1 aveva già scelto una RAM replicata con più porte di lettura (`RAM_1WNR`), e `theta_C` e `rho_pi_loop` arrivavano già a II = 1. I commenti nel codice che parlano di II = 1 "non raggiungibile per la RAM a 2 porte" non descrivono il comportamento reale: il costo stava nelle BRAM replicate.

---

## 4. Pragma di interfaccia

| Fase | Pragma su `hash_top` | Motivo |
|---|---|---|
| LOG-003 / LOG-004 | `INTERFACE axis` sugli array `in` / `md`, `s_axilite` sugli scalari → **commentate** | `axis` su array dava digest sbagliati in co-simulazione (semantica FIFO contro accesso ad array a lunghezza variabile). L'IP restava con porte `ap_memory` / `ap_none` e controllo `ap_ctrl_hs`, non collegabile allo Zynq. |
| B-03 (LOG-014) | `INTERFACE axis` su `hls::stream` `in` / `out`; `s_axilite` su `inlen`, `mdlen`, `mode`, `return` | Con gli stream veri (`hls::stream<ap_axiu<64,0,0,0>>`) `axis` è corretto. Controllo `ap_ctrl_hs` via AXI4-Lite. |
| B-04 (LOG-015), versione `ib` | `INTERFACE axis` su `in` / `out`, `ap_ctrl_none` su `return` | Parametri nel primo beat dello stream: nessun registro, IP free-running. La co-simulazione funziona perché tutte le porte sono stream (UG1399). |

Con B-03 anche i `LOOP_TRIPCOUNT` passano da byte a beat: `absorbing_loop` [WAS] `max=256` byte → [OPT] `max=32` beat (stessi 256 byte); `output_loop` 4–8 beat.

---

## 5. Esplorazioni scartate (LOG-006, esperimenti E0…E12)

Pragma provate sulle versioni di esplorazione e scartate. I valori sono **stime di C Synthesis** a 10 ns: i trend sono indicativi, i numeri non sono confrontabili con i valori post-route.

| Esperimento | Pragma | Effetto (stima) | Esito |
|---|---|---|---|
| Ascon E1–E2 | copia locale `stl[25]` dello stato, partizionata, con copie srotolate | permutazione in 7 cicli, 28.1k LUT contro 4.7k | scartata: la rimozione della `union` (B-01) è la via a basso costo d'area |
| Ascon E1 | `PIPELINE` su `absorbing_loop` | dipendenza su `st`, II = 12 non rispettato | rimossa |
| Ascon E9 | senza `INLINE off` su `keccakf_asconp12` | una permutazione per call-site: 4.7k → 9.5k LUT | `INLINE off` mantenuta |
| Ascon E10–E12 | `UNROLL` su `squeezing_1..4` | `hash_final` con una seconda permutazione: 4.7k → 6.6k LUT | mantenuta `PIPELINE II=1` |
| SHA-3 E2 | `PIPELINE` su `top_chi` invece che sui loop interni | 5.0k LUT / 6 BRAM / 2641 cicli contro 4.2k LUT / 18 BRAM / 3865 cicli | solo loop interni (area-first) |
| SHA-3 E5 + `rounds_loop` | `PIPELINE II=1` su `rounds_loop` | permutazione 2641 → 53 cicli, 3.1k → 8.9k LUT (circa 17× in throughput/area) | scartata per l'obiettivo area-first |

L'ultima riga anticipava la direzione poi presa con B-13: quando la metrica diventa throughput/area, srotolare il round conviene.

---

## 6. Pragma e modifiche logiche fino a b04

- **B-01 (LOG-013), rimozione della `union`.** Nessuna pragma nuova: la `ARRAY_PARTITION` sullo stato, ora possibile, resta commentata per misurare B-01 da solo. Al primo run HLS ha partizionato lo stato da solo (`cyclic factor=3`, dedotto dalla `PIPELINE` di `theta_C`): con indici di word calcolati a runtime servono resto e divisione per 3 a ogni accesso (`urem` da 35 cicli e 4 DSP negli helper a byte). Risultato sull'Hybrid: 5300 LUT, 4 DSP, 139.2 MHz e 10338 cicli per blocco su SHA3-256, contro 3183 LUT, 0 DSP, 150.3 MHz e 3650 cicli senza. Da allora il flusso usa `AUTO_PARTITION=off` (`config_array_partition -throughput_driven off`) e ogni partizionamento è una pragma esplicita.
- **B-03 e B-04:** pragma di interfaccia e `LOOP_TRIPCOUNT` in beat (§4). Il resto del set di LOG-003 resta invariato.

---

## 7. B-13 — Set di pragma del core a un round per ciclo (Hybrid, LOG-017)

Con B-13 l'intero sponge è una FSM in **un solo loop** (`fsm_loop`): un'iterazione è un ciclo di clock. Il set di pragma si riduce e cambia ruolo: non serve più a limitare l'area di un datapath sequenziale, ma a ottenere un round combinatorio in un ciclo.

| Dove | Pragma | Motivo |
|---|---|---|
| `fsm_loop` (`hash_sponge`) | `PIPELINE II=1` | Un'iterazione per ciclo; srotola tutti i loop interni (lane del round, righe del χ, XOR del blocco). Raggiunto II = 1 con profondità 3. |
| `fsm_loop` | `LOOP_TRIPCOUNT min=13 max=512` | Numero di iterazioni noto solo a runtime, per i report. |
| `round_keccak_ascon`, `rotl64`, `hash_sponge` | `INLINE` | Tutto dentro `fsm_loop`, così la `PIPELINE` srotola i loop del round. |
| `st[25]`, `buf[18]` e array locali del round (`b`, `c`, `d`, `a`, `y`, `blk`) | `ARRAY_PARTITION complete` | Stato (1600 bit) e buffer di rate (1152 bit) in registri: ogni lane accessibile nello stesso ciclo. |
| `PI_DST`, `RHO_ROT`, `KECCAK_RC`, `ASCON_RC`, `ASCON_INIT` | `ARRAY_PARTITION complete` | Costanti: rotazioni e spostamenti diventano fili, le costanti di round logica fissa. |
| `init_loop` | `UNROLL` | Inizializzazione dello stato in un ciclo, fuori da `fsm_loop`. |
| `hash_top` | `INTERFACE` come in §4 | Interfacce invariate rispetto a b04. |

**Pragma tolte e perché**
- `INLINE off` e `ALLOCATION` su `keccakf_asconp12`: la funzione non esiste più, e `round_keccak_ascon` ha un solo call-site dentro `fsm_loop`, quindi il datapath è unico per costruzione.
- `PIPELINE` sui singoli loop interni e `LOOP_TRIPCOUNT` di `rounds_loop` e `top_chi`: quei loop non esistono più come loop in hardware.
- Nessuna `DATAFLOW` e nessun costrutto speciale: solo `INTERFACE`, `ARRAY_PARTITION`, `PIPELINE`, `INLINE`, `UNROLL` e `LOOP_TRIPCOUNT`.

**Stime di C Synthesis.** Per questa logica larga la csynth stima circa 3.6 volte le LUT post-route (circa 20 000 contro 5495 di S2; in b04 il rapporto era 1.9). Le stime HLS non vanno usate come area.

---

## 8. Pragma attuali per variante

Hybrid al design `b13-s2`; SHA-3 e Ascon standalone al design `b04` (la loro conversione all'architettura B-13 è B-17).

| | Hybrid (`b13-s2`) | SHA-3 (`b04`) | Ascon (`b04`) |
|---|---|---|---|
| Permutazione | un round `INLINE` dentro `fsm_loop` con `PIPELINE II=1` | `keccakf_asconp12` `INLINE off`; `rounds_loop` senza `PIPELINE` | `keccakf_asconp12` `INLINE off`; `rounds_loop` con `PIPELINE II=1` |
| Passi del round | srotolati dalla `PIPELINE` | foglie `INLINE`; loop interni `PIPELINE` (II = 1 o libero) | foglie `INLINE`; loop interni `PIPELINE II=1` |
| Stato | `ARRAY_PARTITION complete` (registri) | non partizionato (LUTRAM da B-01) | non partizionato (4 RAMB18) |
| `bc[5]` e costanti | `ARRAY_PARTITION complete` | `ARRAY_PARTITION complete` | `ARRAY_PARTITION complete` |
| Sponge | un solo `fsm_loop` | `init_loop` `PIPELINE II=1`; `absorbing_loop` solo `LOOP_TRIPCOUNT`; `output_loop` `PIPELINE II=1` | `init_loop` `PIPELINE II=1`; `absorbing_loop` solo `LOOP_TRIPCOUNT` |
| Interfaccia | `axis` + `ap_ctrl_none` (`ib`) oppure `s_axilite` (`lite`) | come Hybrid | come Hybrid (`s_axilite` solo per `inlen` e `return`) |

---

## 9. Cosa si è imparato

- **Una pragma non supera un limite strutturale.** Con la `union` nessuna partizione dello stato era possibile; con i limiti dei loop a runtime nessun unroll. Le pragma hanno cominciato a pagare dopo le modifiche logiche (B-01, poi B-13).
- **`INLINE off` basta per avere un'unica istanza** del core; con un solo call-site, come in B-13, non serve neanche quella.
- **Il partizionamento automatico va disattivato** quando lo stato ha indici calcolati a runtime: il tool sceglie un fattore che costa divisioni a ogni accesso.
- **Le stime di C Synthesis sono pessimistiche** sulle LUT (1.9 volte in b04, 3.6 in B-13): servono per i trend, non per l'area.
- **La metrica decide le pragma.** Con l'obiettivo area-first la `PIPELINE` su `rounds_loop` era scartata; con throughput/area la stessa idea, portata fino a un round per ciclo, è diventata l'architettura B-13.
