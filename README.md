# ascon-sha3-hybrid-hls — Crypto-Agile FPGA Hashing (SHA-3 / Ascon)

Implementazione **crypto-agile** su FPGA di algoritmi di hash crittografici — **SHA-3/Keccak** e **Ascon-Hash** — realizzata in **Vitis HLS** con target **AMD Kria KV260** (Zynq UltraScale+ `xck26`).

> La root di questa repo **coincide con il workspace Vitis Unified (2025.1)** usato in locale: ogni cartella `*-Test/` è un componente HLS apribile direttamente dall'IDE. Il **flusso HLS di riferimento è quello Tcl** (`scripts/hls/`), con risultati in `results/hls/<design>/`. Lo storico delle modifiche al codice è tracciato in [`LOGBOOK.md`](LOGBOOK.md).

Un **acceleratore ibrido** (un unico datapath che calcola entrambi gli algoritmi, selezionabili a runtime) è una scelta giustificata rispetto a due implementazioni *standalone*, misurando il costo dell'astrazione unificata su area, throughput e latenza?

---

## Indice

- [Contesto e motivazione](#contesto-e-motivazione)
- [Perché un'implementazione ibrida](#perché-unimplementazione-ibrida)
- [Struttura del repository](#struttura-del-repository)
- [Le tre varianti e le due basi di codice](#le-tre-varianti-e-le-due-basi-di-codice)
- [API e interfaccia](#api-e-interfaccia)
- [Filosofia di ottimizzazione e metrica](#filosofia-di-ottimizzazione-e-metrica)
- [Il collo di bottiglia della union](#il-collo-di-bottiglia-della-union)
- [Verifica funzionale (KAT)](#verifica-funzionale-kat)
- [Risultati HLS attuali](#risultati-hls-attuali)
- [Come compilare ed eseguire i test](#come-compilare-ed-eseguire-i-test)
- [Workflow Vitis ↔ Git](#workflow-vitis--git)
- [Materiale bibliografico](#materiale-bibliografico)
- [Stato del progetto e roadmap](#stato-del-progetto-e-roadmap)
- [Riferimenti](#riferimenti)

---

## Contesto e motivazione

Il progetto si inserisce in **MYRTUS**, dove un **Security Manager** definisce il livello di sicurezza richiesto e un **Node Manager** decide se eseguire una primitiva di sicurezza in **hardware** o in **software**. I nodi devono quindi offrire le primitive di sicurezza in entrambe le forme, e gli acceleratori possono esistere in più versioni a seconda dei requisiti (latenza / area).

La cornice teorica è la **crypto agility** così come definita da **NIST CSWP 39**: la capacità di sostituire e adattare gli algoritmi crittografici preservando sicurezza e continuità operativa, includendo la selezione a runtime tra algoritmi disponibili. Due punti del documento NIST sono particolarmente rilevanti per questa tesi:

- Le **FPGA** sono l'eccezione tra le piattaforme hardware: la loro natura riconfigurabile consente gradi di crypto-agility che chip e moduli dedicati (es. TPM) non offrono.
- La sfida più grande alla crypto-agility sono i **vincoli hardware**; il **riuso di acceleratori** è un'area di ricerca importante, soprattutto per completare la transizione **Post-Quantum Cryptography (PQC)**.

## Perché un'implementazione ibrida

Argomenti a favore dell'acceleratore ibrido (dal materiale di analisi del progetto):

- **Risparmio di area** condividendo la logica costosa.
- **Protocol agility sullo stesso SoC** (caso dei nodi MYRTUS): un unico acceleratore evita il *context switching* e il deployment separato di più container/acceleratori.
- **Transizione PQC**: alcuni standard NIST usano SHA-3, altri Ascon-Hash; un coprocessore crittografico in fase di transizione necessita di entrambi.
- **Certificazione side-channel**: un solo acceleratore è più semplice da certificare rispetto a due.
- **Core crypto-agile** come proprietà progettata in anticipo.

L'osservazione tecnica centrale che rende l'ibrido conveniente: il layer non lineare **χ (chi)** è l'unico componente *gate-expensive* in entrambe le permutazioni; le altre operazioni (rotazioni, XOR, addizione delle costanti) hanno costo molto basso su FPGA. **Condividere l'unico blocco che costa gate** consente di ottenere un'area quasi ottimale pur supportando due algoritmi.

Contro-argomenti considerati (e in gran parte **smentiti** dai dati raccolti finora): il timore di un throughput inferiore e l'impossibilità di usare i due algoritmi contemporaneamente (non rilevante nel caso d'uso MYRTUS).

## Struttura del repository

```
ascon-sha3-hybrid-hls/            # = workspace Vitis Unified (Vitis-HLS_Components)
├── README.md
├── LOGBOOK.md                    # storico dettagliato delle modifiche al codice
├── TODO.txt                      # attività aperte per area (rimandi al Backlog del LOGBOOK)
├── ARCO_NARRATIVO.txt            # filo conduttore del lavoro: scheletro di tesi e presentazione
├── POSIZIONAMENTO_SOTA.md        # stato dell'arte e posizionamento del nostro acceleratore
├── STATO_ARTE_FPGA.xlsx          # dati completi dello stato dell'arte, con tutte le metriche
├── OTTIMIZZAZIONI_LOGICHE.md     # ottimizzazioni logiche fatte e proposte, con le conseguenze sulle prestazioni
├── PRAGMA_REPORT.md              # pragma HLS iniziali, attuali e scartate, con il motivo di ogni cambio
├── .gitignore  .gitattributes    # esclusi build/cache Vitis; testo normalizzato LF
│
├── Hybrid-Test/                  # componente HLS — variante ibrida (SHA-3 + Ascon, `mode` a runtime)
│   ├── hash.h  hash.cpp  main.cpp #  sorgenti C++ (unica copia, letta da GUI e Tcl) + testbench KAT/robust/throughput
│   ├── hls_config.cfg            #   configurazione HLS per la GUI (allineata al flusso Tcl)
│   ├── vitis-comp.json           #   descrittore del componente per l'IDE
│   └── Hybrid-Test/              #   work_dir della GUI: non versionato (solo ispezione)
├── Sha-Test/                     # componente HLS — SHA-3 standalone (stessa struttura)
├── Ascon-Test/                   # componente HLS — Ascon-Hash standalone (stessa struttura)
│
├── scripts/hls/                  # flusso HLS di riferimento (Tcl + .bat per Windows)
│   ├── design.txt                #   etichetta della versione di design (baseline, b01, …)
│   ├── common.tcl                #   impostazioni condivise (ROOT, DESIGN, CTRL, nomi/VLNV degli IP)
│   ├── run_point.tcl  run_all.bat  sweep_hls.bat   # csim → csynth → cosim → impl OOC, sweep del clock
│   ├── run_cosim.tcl  cosim_all.bat                # cosim di throughput (un run per algoritmo)
│   ├── run_b04.bat               #   B-04: tre varianti per una versione (lite | ib) + collect
│   └── collect.tcl               #   archivia i report e scrive summary.csv
├── scripts/vivado/               # B-04: flusso Vivado 2025.1.1 per la KV260
│   ├── build_bd.tcl              #   progetto → block design → bitstream → .xsa → report → pl.dtsi
│   ├── ps_kv260_preset.tcl       #   preset del PS KV260 (fallback senza board files)
│   ├── run_b04.bat               #   tre varianti per una versione (lite | ib)
│   └── collect_vivado.tcl        #   results/vivado/<design>/summary.csv
├── scripts/run_b04_all.bat  launch_b04.tcl  clean_env.bat   # flusso completo / avvio in background
├── results/hls/<design>/         # risultati versionati, uno per versione di design
│   ├── summary.csv               #   una riga per variante × clock target
│   └── <variante>[-ib]/T_<ns>/   #   csynth, cosim (KAT + cosim/<algo>.rpt), export_syn/impl, cfg
├── results/vivado/<design>/      # B-04: risultati di sistema (KV260), uno per variante × versione
│   ├── summary.csv
│   └── <variante>[-ib]/          #   summary.txt, report post-route, pl.dtsi, hash_bd.tcl
│       └── hw/                   #   .bit, .bit.bin, .bin, .xsa (non versionati, rigenerabili)
├── results/board/<design>/       # B-04: log delle prove su scheda (KV260)
├── sw/kv260/                     # B-04: app di test su scheda (driver uniss_dma), script di caricamento + README
├── build/hls/<design>/  build/vivado/<design>/   # build Tcl e progetti Vivado (non versionati)
│
├── benchmarks/
│   └── software-latency/         # benchmark di latenza SW hybrid vs standalone (x86_64 e aarch64)
│       ├── run_all.sh  bench_common.h  README.txt
│       ├── {hybrid,sha3,ascon}-test/main.c   # main di misura; hash.c compilato dai componenti Vitis
│       └── results/<piattaforma>/            # result.txt + data.tsv (es. x86_64-wsl, x86_64-native, aarch64-native)
│
├── docs/
│   ├── reports/                  # report su pragma HLS ed esplorazione delle prestazioni (E0…E12, NE0)
│   └── presentations/            # slide (latenza software)
│
├── reference/
│   └── original-hybrid-code/     # base di partenza dell'ibrido (Makefile + sorgenti, pre-HLS)
│
└── paper/                        # materiale bibliografico: submodule privato, non scaricato col clone
    ├── Integrating_FPGA-Based_Acceleration_in_Industrial_Motion_Control_System.pdf
    ├── MYRTUS-D3.1-MYRTUSReferenceInfrastructure-v1.pdf
    ├── ascon/                    # paper e standard su Ascon (incl. NIST SP 800-232)
    ├── sha3/                     # paper e standard su SHA-3 (incl. NIST FIPS 202)
    ├── hybrid/                   # core che condividono risorse tra più algoritmi
    ├── hls/                      # implementazioni e metodologia HLS per la crittografia
    ├── benchmarking/             # metodologia di valutazione su FPGA (GMU: SHA-3, NIST LWC)
    └── crypto-agility/           # NIST CSWP 39, sintesi e slide sulla crypto-agility
```

L'integrazione di sistema (B-04, LOG-015) è in `scripts/vivado/`, `results/vivado/` e `sw/kv260/`.

## Le tre varianti e le due basi di codice

**Tre varianti**, una per componente Vitis:

| Componente | Top-level | Descrizione |
|---|---|---|
| **`Hybrid-Test/`** | `hash_top` | Core unificato SHA-3 + Ascon con parametro `mode` a runtime. |
| **`Sha-Test/`** | `hash_top` | Implementazione dedicata SHA-3/Keccak. |
| **`Ascon-Test/`** | `hash_top` | Implementazione dedicata Ascon-Hash. |

Ogni variante è composta da `hash.h`, `hash.cpp`, `main.cpp` e `hls_config.cfg` (C++ dal B-03, LOG-014); le ottimizzazioni logiche fatte e proposte sono in `OTTIMIZZAZIONI_LOGICHE.md`, le pragma in `PRAGMA_REPORT.md`.

**Due basi di codice:**

- `reference/original-hybrid-code/` — la base di partenza (con `Makefile`), non ancora ottimizzata per HLS.
- `*-Test/` — le varianti dopo il **pass di ottimizzazione pragma-only**: ogni pragma è accompagnata da un commento (in inglese) che ne spiega il razionale e i limiti, ad es. perché un loop non raggiunge `II=1`.

La convenzione `mode` nel core unificato è:

```c
// mode == 0  -->  Ascon  (permutazione a 12 round, Chi su 5 word)
// mode  > 0  -->  SHA-3  (permutazione a 24 round, Chi su 25 word)
```

## API e interfaccia

Dal B-03 (LOG-014) il top `hash_top` **è l'IP**: dati su **AXI4-Stream a 64 bit**, parametri e controllo su **AXI4-Lite**. L'API software a puntatori (`hash()`, `hash_update`, `hash_final`) è stata rimossa; resta un solo percorso, quello hardware.

```cpp
typedef ap_axiu<64, 0, 0, 0> axis64_t;              // un beat = una word di stato (TDATA/TKEEP/TSTRB/TLAST)

// stato: solo word (B-01, LOG-013); Ascon-Test usa uint64_t st[5]
typedef struct { uint64_t st[25]; int pt, rsiz, mdlen, mode; } hash_ctx_t;

void keccakf_asconp12(uint64_t st[25], uint8_t mode);                               // permutazione condivisa
int  hash_init   (hash_ctx_t *c, int mdlen, uint8_t mode);
int  hash_absorb (hash_ctx_t *c, hls::stream<axis64_t> &in, int inlen, uint8_t mode,   // 1 = TLAST != inlen
                  bool ended);                                     // B-04: stream già chiuso (TLAST visto)
void hash_squeeze(hash_ctx_t *c, hls::stream<axis64_t> &out, uint8_t mode);

int  hash_top(hls::stream<axis64_t> &in, hls::stream<axis64_t> &out,              // Hybrid-Test
              int inlen, int mdlen, uint8_t mode);
// Sha-Test:   int hash_top(in, out, inlen, mdlen)        Ascon-Test: int hash_top(in, out, inlen)
```

| AXI4-Lite (`s_axi_control`) | Offset | Hybrid | SHA-3 | Ascon |
|---|---|:-:|:-:|:-:|
| `CTRL` (ap_start, ap_done, …) | `0x00` | ✓ | ✓ | ✓ |
| `ap_return` (0 = OK, 1 = TLAST ≠ `inlen`) | `0x10` | ✓ | ✓ | ✓ |
| `inlen` | `0x18` | ✓ | ✓ | ✓ |
| `mdlen` | `0x20` | ✓ | ✓ | – |
| `mode` (0 = Ascon, > 0 = SHA-3) | `0x28` | ✓ | – | – |

**Due versioni di controllo (B-04, LOG-015)**, dallo stesso sorgente; la scelta avviene a compile time:

| | `lite` (default) | `ib` (`-DHASH_INBAND`) |
|---|---|---|
| Top | `int hash_top(in, out, inlen, …)` | `void hash_top(in, out)` |
| Controllo | AXI4-Lite + `ap_ctrl_hs` | nessun AXI4-Lite, `ap_ctrl_none` (free-running) |
| Parametri | registri della tabella sopra | primo beat di `in`: `[31:0]` inlen, `[47:32]` mdlen, `[55:48]` mode |
| Esito | `ap_return` | un beat di stato dopo il digest, con TLAST |
| VLNV | `unica.it:hls:hash_<hybrid\|sha3\|ascon>_lite:1.0` | `unica.it:hls:hash_<…>_ib:1.0` |

La versione `ib` segue l'indicazione dei relatori: il driver `uniss_dma` pilota solo gli AXI DMA, quindi l'IP si configura e si avvia attraverso gli stream, come `VPA_IP`.

**Uso con AXI DMA:** il software scrive `inlen` (e `mdlen`/`mode`), avvia l'IP (`ap_start`), poi il canale S2MM (digest, `ceil(mdlen/8)` beat con TLAST) e il canale MM2S (messaggio, `ceil(inlen/8)` beat, byte 0 in `TDATA[7:0]`). L'IP consuma sempre lo stream fino a TLAST, quindi un DMA programmato male non lo blocca e non sporca il messaggio successivo; il mismatch si legge in `ap_return`. Messaggio vuoto: `inlen = 0` e nessun trasferimento MM2S.

## Filosofia di ottimizzazione e metrica

**Metrica di confronto:** *throughput-to-area ratio*.

**Approccio HLS (area-first):** l'ottimizzazione privilegia l'area, con il throughput come obiettivo secondario. Le scelte principali:

- **Datapath di permutazione unico e condiviso** tramite `#pragma HLS INLINE off` su `keccakf_asconp12`: tutte le call-site (init/update/final) condividono una sola istanza fisica, riusata da entrambi gli algoritmi. Il report post-route conferma un'unica istanza `grp_keccakf_asconp12_1` in tutte e tre le varianti, quindi `ALLOCATION instances=1` non è necessaria (vedi `LOGBOOK.md`, LOG-005).
- **Leaf transform inline** per ridurre l'overhead di chiamata.
- **`bc[5]` e tabelle costanti partizionate completamente**.
- **Loop mantenuti rolled** per risparmiare area; `II=1` solo dove la RAM di stato a 2 porte può fisicamente sostenerlo.

Nella variante unificata i **conteggi di round variabili a runtime** (dipendenti da `mode`) impediscono l'unrolling che è invece possibile nelle varianti standalone, dove i limiti sono costanti a compile-time.

## Il collo di bottiglia della union

> **Risolto in B-01 (LOG-013):** lo stato è solo `uint64_t st[25]` (Ascon: `st[5]`) con viste a byte via shift/mask; il partizionamento esplicito dello stato è il passo successivo. La sezione resta come motivazione.

Il vincolo strutturale centrale — e uno degli argomenti forti della tesi — è la **`union`** in `hash_ctx_t` che permette di vedere lo stato come `uint8_t b[200]` e `uint64_t q[25]`. Le due viste servono perché lo stato viene indirizzato in due modi (ad es. nell'absorbing loop), ma:

- costringono lo stato in una **singola RAM a 2 porte**;
- lo rendono **non partizionabile** da HLS (non è partizionabile nemmeno un singolo campo della union);
- impediscono ad **`ARRAY_PARTITION` di sbloccare l'unrolling** dei loop consumatori;
- limitano l'**II** raggiungibile dai cicli interni quando servono più di due letture/scritture per ciclo.

La direzione di soluzione, documentata in `OTTIMIZZAZIONI_LOGICHE.md` (B-01), è **indirizzare lo stato solo per word** (`uint64_t q[25]`) e ricostruire le viste a byte via shift/mask, così da abilitare ad esempio:

```c
#pragma HLS ARRAY_PARTITION variable=q type=cyclic factor=5 dim=1  // colonne su array separati
#pragma HLS ARRAY_PARTITION variable=q type=complete dim=1        // parallelismo totale [+ area]
```

Questo impatterebbe l'absorbing loop in `hash_update()` e il padding/squeezing in `hash_final()`.

## Verifica funzionale (KAT)

La correttezza è verificata con **Known Answer Test (KAT)**. Il testbench (`main.cpp`) fa le veci del DMA: impacchetta il messaggio in beat, legge il digest dallo stream e controlla TLAST, TKEEP, eventuali beat avanzati e `ap_return`. Copre **SHA3-256** (messaggio corto), **SHA3-512** (messaggio multiblocco) e **Ascon-Hash256** (incluso il messaggio vuoto); `-argv robust` verifica la gestione di una lunghezza DMA errata, `-argv <algo>` è la modalità throughput.

Il **test di equivalenza** (`bash tests/equivalence/run.sh all`, g++ con gli header di Vitis) confronta `hash_top` con riferimenti indipendenti (Python `hashlib`, `pyascon`) su tutte le lunghezze 0–256 e tutti gli algoritmi di ogni variante.

## Risultati HLS attuali

Flusso Tcl (`scripts/hls/`), Vitis HLS 2025.1, part `xck26-sfvc784-2LV-c`, design **`b03`** (union rimossa + interfaccia AXI), clock target **10 ns**. Area e frequenza post-route Vivado OOC, cicli per blocco dalla cosim di throughput (`results/hls/b03/`):

| Variante | LUT | FF | BRAM | f post-route | TP SHA3-256 / SHA3-512 / Ascon [Mbps] |
|---|---:|---:|---:|---:|---|
| Hybrid | 3665 | 3244 | 0 | 187.8 MHz | 62.1 / 33.1 / 26.8 |
| SHA-3 | 2527 | 2613 | 0 | 200.0 MHz | 66.6 / 35.5 / – |
| Ascon | 1103 | 1270 | 4 | 257.7 MHz | – / – / 687.2 |

Timing chiuso ovunque. Confronto completo, area per modulo e osservazioni in `LOGBOOK.md` (LOG-014); `baseline` (sweep del clock, LOG-010) e `b01` (LOG-013) restano in `results/hls/<design>/`.

**B-04 (LOG-015).** Le versioni `lite` di `b04` coincidono con `b03` (stessa csynth e stessi cicli di cosim). Le versioni `ib`, senza AXI4-Lite, risparmiano 70–240 LUT a parità di cicli per blocco. Nel sistema completo sulla KV260 (PS + 2 AXI DMA + SmartConnect, `pl_clk0` = 100 MHz) il timing è chiuso in tutte e 6 le configurazioni; i risultati sono in `results/vivado/b04/summary.csv`. Sulla scheda tutte e 6 le configurazioni danno digest corretti per len = 0..256 (771 / 514 / 257 vettori); il log è in `results/board/b04/`.

## Come compilare ed eseguire i test

**Benchmark di latenza software** — hybrid vs standalone, da WSL/Linux:

```bash
cd benchmarks/software-latency
sudo sysctl -w kernel.perf_event_paranoid=2   # contatori hardware (opzionale, fino al riavvio)
./run_all.sh          # oppure ./run_all.sh quick; output in results/<piattaforma>/
```

> ⚠️ Dal B-03 (LOG-014) i sorgenti sono C++ e `hash()` non esiste più: il benchmark va adattato e per ora non compila.

Misura una chiamata a `hash()` compilata **direttamente dai sorgenti Vitis**: latenza per chiamata (distribuzione), cicli core reali, istruzioni, IPC e cicli/byte (contatori PMU letti fuori dal loop misurato), e il footprint statico (contesto, stack, codice). Dettagli e istruzioni per la Kria in `benchmarks/software-latency/README.txt`.

**Software (gcc)** — codice di riferimento pre-HLS:

```bash
cd reference/original-hybrid-code
make            # gcc -Wall -O3; `make clean` rimuove i binari
./hashtest      # atteso: All Self-Tests OK!
```

Le varianti `*-Test/` compilano anche con g++ fuori da Vitis, con gli header HLS (`g++ -O2 -I"$VITIS_INC" hash.cpp main.cpp`, `VITIS_INC=/mnt/c/Xilinx/2025.1.1/Vitis/include` in WSL): le pragma HLS vengono ignorate.

**Vitis HLS — flusso di riferimento (Tcl)**, da Windows (cmd/PowerShell) nella root della repo; la versione di design è quella di `scripts/hls/design.txt`:

```bat
scripts\hls\run_all.bat 10
scripts\hls\sweep_hls.bat
scripts\hls\cosim_all.bat 10
vitis-run --mode hls --tcl scripts\hls\collect.tcl
```

- `run_all.bat <ns>`: tre varianti a un clock target, csim → csynth → cosim (KAT) → impl OOC;
- `sweep_hls.bat [ns …]`: griglia di clock (default 10 / 6.67 / 5 / 4 ns), poi `collect.tcl`;
- `cosim_all.bat [ns …]`: cosim di throughput sui punti già sintetizzati, poi `collect.tcl`;
- `collect.tcl`: solo archivio dei report e `summary.csv`.

Un singolo punto: `set VARIANT=Hybrid-Test`, `set T_HLS=6.67` (opzionale `set STEPS=csim cosim`), poi `vitis-run --mode hls --tcl scripts\hls\run_point.tcl`.

Il partizionamento automatico di HLS è disattivato di default (`AUTO_PARTITION=off`, vedi LOG-013): ogni partizionamento dello stato è una pragma esplicita nel codice. Una variabile d'ambiente `DESIGN` diversa da `scripts/hls/design.txt` produce un `WARNING`: dopo l'uso va rimossa (`Remove-Item Env:DESIGN`).

**Flusso B-04 (HLS + Vivado → bitstream per la KV260)**, da Windows nella root della repo:

```bat
scripts\run_b04_all.bat lite        &rem per ogni variante: HLS (IP + cosim) poi Vivado (bitstream)
scripts\run_b04_all.bat ib          &rem stessa cosa per la versione in-band (anche in parallelo)
vivado -mode batch -nojournal -nolog -source scripts\vivado\collect_vivado.tcl
```

In alternativa si possono lanciare i singoli passi: `scripts\hls\run_b04.bat <lite|ib>` e `scripts\vivado\run_b04.bat <lite|ib>`. Per una sola configurazione: `set VARIANT=…`, `set CTRL=…`, poi `vivado -mode batch -source scripts\vivado\build_bd.tcl`.

Dal Tcl console di Vivado, `source scripts/launch_b04.tcl` e poi `b04 all lite` avviano lo stesso flusso in background.

Il block design è composto da: Zynq MPSoC (preset KV260), due AXI DMA a 64 bit (canale 0 MM2S, canale 1 S2MM), SmartConnect, IP e `pl_clk0` a 100 MHz. Le uscite finiscono in `results/vivado/<design>/<variante>[-ib]/`. Il caricamento sulla scheda è descritto in [`sw/kv260/README.md`](sw/kv260/README.md).

**Vitis HLS (IDE)** — solo per l'ispezione (schedule viewer, analisi): aprire la root della repo come workspace in Vitis Unified 2025.1. Gli output della GUI (`*-Test/*-Test/`) non sono versionati.

## Workflow Vitis ↔ Git

- Il lavoro si svolge in Vitis su Windows (`C:\Users\monni\Desktop\Vitis-HLS_Components`); i commit si fanno da **WSL** sulla stessa cartella (`/mnt/c/Users/monni/Desktop/Vitis-HLS_Components`).
- Sono versionati **sorgenti, `hls_config.cfg`, `vitis-comp.json`, script e risultati del flusso Tcl** (`results/hls/<design>/`); build, output della GUI, cache, log e metadati dell'IDE sono esclusi dal `.gitignore`.
- **`main` contiene solo design verificati** (cosim PASS + voce nel LOGBOOK). Ogni voce del backlog si sviluppa in un **branch dedicato** (es. `b01-remove-union`), il cui primo commit aggiorna `scripts/hls/design.txt` (es. `b01`): i risultati del branch finiscono in `results/hls/b01/` e non sovrascrivono quelli della `baseline`. A lavoro verificato, merge in `main`.
- Ogni modifica al codice o alla configurazione corrisponde a una voce in `LOGBOOK.md` (motivazione, file toccati, risultati prima/dopo) e a un commit che la cita (es. `LOG-013: remove union from hash_ctx_t`).
- Prima di committare nuovi risultati si rilancia il flusso HLS e `collect.tcl`, così che report e sorgenti restino coerenti.

## Materiale bibliografico

La cartella `paper/` raccoglie la letteratura di riferimento. È un **submodule** che punta al repo privato `ascon-sha3-hybrid-hls-papers` (URL relativo in `.gitmodules`): un clone normale lascia la cartella vuota. Per scaricarla serve l'accesso al repo privato:

```bash
git submodule update --init paper
```

I paper sono organizzati per tema:

- **`sha3/`** — implementazioni FPGA di SHA-3 e lo standard **NIST FIPS 202**.
- **`ascon/`** — implementazioni hardware di Ascon e lo standard **NIST SP 800-232**.
- **`hybrid/`** — core che condividono risorse tra più algoritmi (AES + SHA-3, ASCON-KECCAK).
- **`hls/`** — implementazioni HLS/OpenCL di SHA-3 e metodologia di benchmarking HLS.
- **`benchmarking/`** — metodologia di valutazione su FPGA del GMU (finalisti SHA-3, candidati NIST LWC, analisi side-channel).
- **`crypto-agility/`** — **NIST CSWP 39** più una sintesi ragionata e slide sul tema.
- Livello superiore — **MYRTUS D3.1** (reference infrastructure) e un paper sull'accelerazione FPGA nel motion control industriale.

## Stato del progetto e roadmap

**Fatto (presente nel repo)**
- [x] Base di codice ibrida funzionante con verifica KAT (SHA-3 + Ascon).
- [x] Tre varianti (`hybrid`, `sha3`, `ascon`) dopo il **pass di ottimizzazione pragma-only**.
- [x] Ottimizzazioni logiche fatte e proposte documentate in `OTTIMIZZAZIONI_LOGICHE.md`.
- [x] Flusso Vitis HLS completo (csim → synth → cosim → package → impl OOC) sulle tre varianti, timing chiuso a 100 MHz.
- [x] Benchmark software hybrid vs standalone (parità: SHA3-256 Δ ≈ −0.9%, Ascon ≈ −0.1%, SHA3-512 ≈ +3.8%) — `benchmarks/software-latency/`.
- [x] Esplorazione delle pragma documentata (`PRAGMA_REPORT.md`, sorgenti in `docs/reports/`) e riportata nel codice come commenti `[EXPLORED]`.
- [x] Repo allineata al workspace Vitis locale + `LOGBOOK.md`.
- [x] Flusso HLS da Tcl, sweep del clock (10 / 6.67 / 5 / 4 ns) e risultati per versione di design (`results/hls/<design>/`).
- [x] Testbench in modalità throughput (`-argv <algo>`, cicli per blocco da due transazioni RTL).
- [x] Rimozione della `union` sullo stato nelle tre varianti (B-01, LOG-013) e test di equivalenza contro riferimenti indipendenti.
- [x] Interfaccia AXI4-Stream (64 bit) + AXI4-Lite nelle tre varianti, sorgenti in C++ (B-03, LOG-014).
- [x] Versione in-band senza AXI4-Lite, flusso Vivado 2025.1.1 per la KV260 e bitstream delle 6 configurazioni, con app di test per il driver `uniss_dma` (B-04, LOG-015).
- [x] Inquadramento teorico della crypto-agility (NIST CSWP 39) e raccolta bibliografica.

**Roadmap (da `TODO.txt`)**

*Priorità / test hardware*
- [ ] Test dell'implementazione ibrida su ARM Kria.
- [ ] Ottimizzazioni logiche pendenti (`OTTIMIZZAZIONI_LOGICHE.md`, §4): standalone con l'architettura B-13, Fmax del controllo dell'Hybrid.
- [x] Integrazione con AXI DMA + test su FPGA Kria (B-03 lato HLS, B-04 sistema e scheda).
- [ ] Adattare il benchmark software ai sorgenti C++ a stream.
- [x] Prova su scheda dei bitstream B-04 (`sw/kv260/`): 6 / 6 configurazioni con digest corretti (LOG-015).
- [ ] Dataset post-implementation completo: area stimata vs reale, II di sintesi vs II osservato in cosim.

*Teoria scritta*
- [ ] Motivare la tesi: MYRTUS Security Manager + Security Levels + Crypto-Agility.
- [ ] Stato dell'arte delle implementazioni SHA-3 / Ascon e delle implementazioni **ibride**.
- [ ] Stato dell'arte delle **metriche** usate.

*Pragma*
- [x] Trovare la configurazione ottimale delle pragma e preparare il **report** relativo
- [ ] Organizzare le prestazioni per configurazione.

*Latenza software*
- [ ] Misurare la latenza software su ARM Kria e su PC + report e grafici.
- [ ] Verificare se i risultati rientrano nella deviazione standard.
- [ ] Valutare l'impatto del contorno (uso CPU/RAM del processo) sull'esecuzione del solo acceleratore.
- [ ] Confrontare le prestazioni con lo stato dell'arte.

## Riferimenti

- **NIST FIPS 202** — SHA-3 Standard: Permutation-Based Hash and Extendable-Output Functions.
- **NIST SP 800-232** — Ascon-Based Lightweight Cryptography Standards.
- **NIST CSWP 39** — Considerations for Achieving Crypto Agility.
- **AMD UG1399** — Vitis HLS pragma reference.
- Documentazione **AMD Kria KV260** / Zynq UltraScale+ `xck26`.
- **MYRTUS D3.1** — Reference Infrastructure (in `paper/`).

