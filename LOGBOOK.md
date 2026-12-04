# LOGBOOK — ascon-sha3-hybrid-hls

Storico delle modifiche al codice e alla configurazione, dalla base di partenza (`reference/original-hybrid-code/`) fino allo stato corrente dei componenti Vitis (`Hybrid-Test/`, `Sha-Test/`, `Ascon-Test/`).

**Convenzioni**
- Ogni voce ha un identificativo `LOG-NNN`, citato nel messaggio del commit corrispondente.
- Struttura di ogni voce: *Contesto* → *Modifiche* (file toccati) → *Verifica* → *Risultati / note*.
- Le voci **LOG-000…LOG-004** ricostruiscono il lavoro svolto prima dell'adozione del logbook, a partire dal diff tra `reference/original-hybrid-code/` e i componenti Vitis e dai report HLS versionati.
- Le attività pianificate sono in fondo, nella sezione [Backlog](#backlog).

---

## Indice

| ID | Data | Titolo | Varianti |
|---|---|---|---|
| [LOG-000](#log-000--base-di-partenza) | — | Base di partenza: core ibrido derivato da `tiny_sha3` | Hybrid |
| [LOG-001](#log-001--ristrutturazione-del-codice-per-hls) | ≤ 2026-06 | Ristrutturazione del codice per HLS | Hybrid, SHA-3, Ascon |
| [LOG-002](#log-002--varianti-standalone-sha-3-e-ascon) | ≤ 2026-06 | Varianti standalone SHA-3 e Ascon | SHA-3, Ascon |
| [LOG-003](#log-003--pass-di-ottimizzazione-pragma-only) | ≤ 2026-06 | Pass di ottimizzazione pragma-only | Hybrid, SHA-3, Ascon |
| [LOG-004](#log-004--flusso-vitis-hls-completo) | 2026-06-25/26 | Flusso Vitis HLS completo (csim → impl OOC) | Hybrid, SHA-3, Ascon |
| [LOG-005](#log-005--allineamento-repo--workspace-vitis) | 2026-10-09 | Allineamento repo ↔ workspace Vitis | — |
| [LOG-006](#log-006--import-del-materiale-da-tesi-work--esplorazione-pragma-nel-codice) | 2026-10-09 | Import del materiale da `tesi-work` + esplorazione pragma nel codice | Hybrid, SHA-3, Ascon |
| [LOG-007](#log-007--benchmark-software-portabile-x86_64--aarch64-fonte-unica-pmu-footprint) | 2026-10-09 | Benchmark software portabile (x86_64 / aarch64): fonte unica, PMU, footprint | Hybrid, SHA-3, Ascon |
| [LOG-008](#log-008--benchmark-misura-robusta-a-clocksource-lenta-e-smt) | 2026-10-09 | Benchmark: misura robusta a clocksource lenta e SMT | — |
| [LOG-009](#log-009--benchmark-10000-iterazioni-e-isolamento-del-dispositivo-livello-1) | 2026-10-10 | Benchmark: 10 000 iterazioni e isolamento del dispositivo (livello 1) | — |
| [LOG-010](#log-010--flusso-hls-da-tcl-e-sweep-del-clock) | 2026-10-30 / 11-05 | Flusso HLS da Tcl e sweep del clock (10 / 6.67 / 5 / 4 ns) | Hybrid, SHA-3, Ascon |
| [LOG-011](#log-011--testbench-in-modalità-throughput) | 2026-11-05 | Testbench in modalità throughput (`-argv <algo>`) | Hybrid, SHA-3, Ascon |
| [LOG-012](#log-012--ristrutturazione-repo-versioni-di-design-e-flusso-di-riferimento) | 2026-11-05 | Ristrutturazione repo: versioni di design e flusso di riferimento | — |
| [LOG-013](#log-013--b-01-rimozione-della-union-sullo-stato) | 2026-11-05 | B-01: rimozione della `union` sullo stato (branch `b01-remove-union`) | Hybrid, SHA-3, Ascon |
| [LOG-014](#log-014--b-03-interfaccia-axi4-stream--axi4-lite) | 2026-11-06 | B-03: interfaccia AXI4-Stream + AXI4-Lite (branch `b03-axi-stream`) | Hybrid, SHA-3, Ascon |
| [LOG-015](#log-015--b-04-versione-in-band-e-flusso-vivado-per-la-kv260) | 2026-11-12/13 | B-04: versione in-band (senza AXI4-Lite) e flusso Vivado 2025.1.1 per la KV260 (block design, bitstream, prova su scheda) | Hybrid, SHA-3, Ascon |
| [LOG-016](#log-016--ricerca-della-fmax-per-rtl-e-sweep-del-clock-hls) | 2026-11-20/21 | Ricerca della Fmax per RTL, sweep del clock HLS sull'ibrido, Fmax delle standalone, area equivalente nel posizionamento SOTA | Hybrid, SHA-3, Ascon |
| [LOG-017](#log-017--b-13-core-a-un-round-per-ciclo-fsm-in-un-loop-pipelinato) | 2026-11-26/27 | B-13: core a un round per ciclo (FSM in un loop pipelinato), quattro ottimizzazioni misurate una alla volta, formula di C_blk corretta (B-11) | Hybrid |
| [LOG-018](#log-018--ristrutturazione-della-repo-prima-tranche-documenti-di-lavoro-in-radice) | 2026-12-03 | Ristrutturazione della repo, prima tranche: documenti di lavoro in radice | — |
| [LOG-019](#log-019--posizionamento-sota-riscritto-ed-excel-dello-stato-dellarte-aggiornato) | 2026-12-04 | Posizionamento SOTA riscritto (per algoritmo, con b04 e B-13) ed Excel dello stato dell'arte aggiornato | Hybrid, SHA-3, Ascon |
| [LOG-020](#log-020--b-15-controllo-a-larghezza-minima-ascon-a-2-roundciclo-buffer-a-indici-b-15b) | 2026-12-04 | B-15: controllo a larghezza minima, Ascon a 2 round/ciclo, buffer a indici (B-15b); stop alle ottimizzazioni del controllo (branch `b15-control-ascon2`) | Hybrid |

---

## LOG-000 — Base di partenza

**Contesto.** Il punto di partenza è `reference/original-hybrid-code/`: un'implementazione software in C che deriva da `tiny_sha3` di Markku-Juhani O. Saarinen (Makefile datato 19-Nov-11) ed è stata estesa per calcolare **sia SHA-3 sia Ascon-Hash** con un'unica permutazione, selezionata dal parametro `mode`.

**Caratteristiche del codice originale**
- `hash_ctx_t` con `union { uint8_t b[200]; uint64_t q[25]; } st`: due viste sulla stessa memoria, per il byte-addressing in absorb/squeeze e il word-addressing nella permutazione.
- `keccakf_asconp12(st, mode)` è **un'unica funzione monolitica** con tutti i round:
  - `nrounds = 12` (Ascon) oppure `24` (SHA-3), `chirounds = 5` oppure `25`;
  - il layer χ è condiviso, mentre i passi specifici sono selezionati con `if (mode > 0)`: θ, ρ+π e ι per SHA-3; costanti, layer lineare d'ingresso/uscita e diffusione per Ascon.
- API in stile OpenSSL: `hash_init`, `hash_update`, `hash_final`, più la funzione one-shot `void *hash(...)`, che restituisce `md`.
- Testbench `main.c` con 4 KAT: SHA3-256 (msg corto), SHA3-512 (msg multiblocco da 255 B), Ascon-Hash256 (23 B) e Ascon-Hash256 (msg vuoto).

**Verifica.** `make && ./hashtest` → `All Self-Tests OK!` (ri-verificato il 2026-10-09).

---

## LOG-001 — Ristrutturazione del codice per HLS

**Contesto.** Il codice originale non è sintetizzabile come top-level (usa puntatori `void*` e non ha dimensioni limitate) e la permutazione monolitica non permette di applicare direttive mirate a ogni passo.

**Modifiche** (`Hybrid-Test/hash.c`, `hash.h`, `main.c`, rispetto a `reference/original-hybrid-code/`)
1. **Scomposizione della permutazione** in funzioni foglia: `theta()`, `rho_pi()`, `chi(st, chirounds)`, `iota(st, r)` (SHA-3) e `diffusion()` (Ascon). `keccakf_asconp12()` diventa un orchestratore che chiama i passi in base a `mode`. La logica è invariata.
2. **Label su tutti i loop e su tutte le call-site** (`theta_C`, `theta_D_loop`, `rho_pi_loop`, `top_chi`, `bc_cp_chi`, `chi_nlin`, `bc_cp_diff`, `rounds_loop`, `init_loop`, `absorbing_loop`, `output_loop`, `squeezing_1..4`, `init_perm`, `absorb_perm`, `final_perm_0..3`). Servono a leggere i report di sintesi e ad applicare direttive mirate.
3. **Squeezing Ascon esplicitato** in 4 fasi (`squeezing_1..4` intervallate da `final_perm_1..3`).
4. `void *hash(...)` → `void hash(...)`: il valore di ritorno non era usato e un top con puntatore di ritorno non è sintetizzabile.
5. **Nuovo wrapper sintetizzabile** `hash_top(uint8_t in[256], int inlen, uint8_t md[64], int mdlen, uint8_t mode)`: tipi concreti e dimensioni limitate, inoltra la chiamata a `hash()`. Prototipo aggiunto in `hash.h`.
6. `main.c` chiama `hash_top()` al posto di `hash()`.

**Verifica.** KAT invariati; `gcc -O2 hash.c main.c` → `All Self-Tests OK!`.

**Note.**
- In `keccakf_asconp12()` del componente Hybrid è rimasta una copia della tabella `keccakf_rndc[24]` che non viene usata: le costanti vengono lette in `iota()`. È codice morto, rimosso dalla sintesi, ma da eliminare (vedi Backlog).

---

## LOG-002 — Varianti standalone SHA-3 e Ascon

**Contesto.** Il confronto ibrido vs. dedicato richiede due implementazioni standalone con la stessa struttura di codice, così che le differenze misurate dipendano solo dalla condivisione del datapath.

**Modifiche**
- `Sha-Test/`: solo il ramo SHA-3 (θ, ρ+π, χ su 25 word, ι, 24 round). API senza parametro `mode`: `hash_top(in, inlen, md, mdlen)`.
- `Ascon-Test/`: solo il ramo Ascon (χ su 5 word, diffusione, 12 round, rate 8 B, IV `0x0000080100cc0002`). API senza `mode`.
- Stessa interfaccia `hash_top` e stessi KAT, filtrati per algoritmo.

**Verifica.** `gcc -O2 hash.c main.c` → `All Self-Tests OK!` per entrambe (ri-verificato il 2026-10-09).

**Risultati (benchmark software, gcc `-O2 -march=native`).** L'ibrido è sostanzialmente alla pari con le versioni dedicate: SHA3-256 Δ ≈ −0.9%, Ascon ≈ −0.1%, SHA3-512 ≈ +3.8% (l'unico caso con un overhead misurabile).

---

## LOG-003 — Pass di ottimizzazione pragma-only

**Contesto.** Prima ottimizzazione *senza toccare la logica*. L'obiettivo è **area-first** (metrica finale: throughput/area), con `II=1` solo dove la RAM di stato a 2 porte lo permette.

**Modifiche principali** (stesse scelte nelle tre varianti, dove applicabili)

| Dove | Direttiva | Razionale |
|---|---|---|
| `keccakf_asconp12` | `INLINE off` | Una sola istanza fisica della permutazione, condivisa da init/update/final |
| `hash`, `hash_init/update/final` | `INLINE` | Tutte le call-site della permutazione nello stesso scope del top |
| `theta`, `rho_pi`, `chi`, `iota`, `diffusion` | `INLINE` | Funzioni foglia: una sola copia nel datapath, nessun overhead di chiamata |
| `bc[5]`, `keccakf_rndc`, `keccakf_rotc`, `keccakf_piln`, `asconp_rndc` | `ARRAY_PARTITION complete` | Registri invece di ROM/RAM: porte libere |
| `theta_D_loop`, `bc_cp_chi`, `chi_nlin`, `bc_cp_diff`, `init_loop`, `output_loop`, `squeezing_*` | `PIPELINE II=1` | Al massimo 1–2 accessi allo stato per iterazione |
| `theta_C`, `rho_pi_loop` | `PIPELINE` (II libero) | Più di 2 accessi allo stato per iterazione: II=1 non è raggiungibile con la RAM a 2 porte |
| `rounds_loop`, `top_chi`, `absorbing_loop`, `output_loop` | `LOOP_TRIPCOUNT` | Bound per i report di latenza (round e lunghezze variabili a runtime) |

- Ogni pragma è commentata in linea con il razionale e, dove serve, con il motivo per cui un loop non arriva a II=1.
- `ARRAY_PARTITION` su `H.st` è **disabilitata di proposito**: la `union` impedisce di partizionare lo stato (vedi Backlog B-01).
- `ALLOCATION instances=1` **non è usata**: `INLINE off` basta a ottenere un'unica istanza (vedi LOG-005).

---

## LOG-004 — Flusso Vitis HLS completo

**Contesto.** Prima caratterizzazione hardware delle tre varianti in Vitis Unified 2025.1.

**Configurazione** (`*/hls_config.cfg`): part `xck26-sfvc784-2LV-c`, `flow_target=vivado`, `package.output.format=ip_catalog`, top `hash_top`, clock di default a 10 ns. Su Hybrid-Test c'è in più `vivado.flow=impl`.

**Flusso eseguito:** C Simulation → C Synthesis → C/RTL Co-simulation → Package → Implementation (out-of-context).

**Risultati post-route**

| Variante | LUT | FF | BRAM | Permutazione (LUT/FF) | Period post-route | Cosim latency min/avg/max |
|---|---:|---:|---:|---|---:|---|
| Hybrid | 3281 | 2215 | 10 | 2514 / 1743 | 6.169 ns | 2287 / 5853 / 14352 |
| SHA-3 | 2214 | 1551 | 10 | 1832 / 1203 | 6.023 ns | 3449 / 8849 / 14250 |
| Ascon | 1200 | 744 | 4 | 826 / 332 | 4.722 ns | 183 / 260 / 338 |

- Timing chiuso in tutte le varianti, con un margine ampio sul target di 10 ns. Nel caso Hybrid il percorso critico parte dalla BRAM dello stato e attraversa θ/ρπ/χ.
- Cosim: **Pass** su tutte le varianti.

**Limite noto.** Le `#pragma HLS INTERFACE` in `hash_top` sono **commentate**. L'IP ha quindi porte grezze: `in`/`md` sono `ap_memory`, `inlen`/`mdlen`/`mode` sono `ap_none`, il controllo è `ap_ctrl_hs`. L'IP non è collegabile allo Zynq PS in un block design finché non si aggiunge un wrapper AXI (Backlog B-03).

---

## LOG-005 — Allineamento repo ↔ workspace Vitis

**Contesto.** La repo GitHub (`Master-Thesis`, ora `ascon-sha3-hybrid-hls`) e il workspace Vitis locale erano disallineati. L'obiettivo è che la repo **coincida con il workspace**, così da versionare anche configurazioni e report.

**Modifiche**
- Repo rinominata in `ascon-sha3-hybrid-hls`. La root della repo è ora il workspace Vitis.
- `code/opt-pragma/{hybrid,sha3,ascon}` → `Hybrid-Test/`, `Sha-Test/`, `Ascon-Test/`: git ha riconosciuto i rename, quindi la storia è conservata.
- `code/original-hybrid-code/` → `reference/original-hybrid-code/`: rimossi i binari `hash.o`, `main.o`, `hashtest.exe`.
- `ottimizzazioni_logiche*.md` → `docs/optimizations/`; `Notes.txt`, `TODO.txt` → `docs/notes/`.
- Aggiunti `.gitignore` (esclude build, cache, `_ide/`, `*/*/hls/`, log, `reports/.db/`) e `.gitattributes` (testo normalizzato LF).
- README aggiornato sulla nuova struttura; creato questo logbook.

**Divergenze GitHub ↔ locale trovate e come sono state risolte**

| File | GitHub | Locale |
|---|---|---|
| `sha3/hash.c` | `#pragma HLS ALLOCATION instances=keccakf_asconp12 limit=1 function` **attiva** | assente |
| `hybrid/hash.c` | stessa pragma, **commentata**; refuso nei commenti `ascon_rndc[12]` | assente; commento `ascon_rndc[24]` |
| `ascon/*`, `main.c`, `hash.h` | identici a parte i fine riga (LF su GitHub, CRLF in locale) | — |

- **Verifica di quale versione è stata sintetizzata.** Ho confrontato le pragma attive nei sorgenti locali con quelle delle copie che Vitis salva a ogni co-simulazione (`*/hls/sim/wrapc/hash.c_pre.c.tb.c`). Coincidono in tutte e tre le varianti, e nessuna contiene `ALLOCATION`. La sintesi SHA-3 (2026-06-26 12:26) è successiva all'ultima modifica di `Sha-Test/hash.c` (12:18). Per Hybrid, le modifiche fatte dopo la sintesi del 25/06 toccano solo commenti e righe vuote.
- **Decisione:** fa fede la versione **locale**. I report versionati sono coerenti con i sorgenti.
- **Osservazione:** i report post-route mostrano **una sola istanza** `grp_keccakf_asconp12_1` in tutte le varianti. `INLINE off` basta quindi per condividere il datapath, e `ALLOCATION` è ridondante.

---

## LOG-006 — Import del materiale da `tesi-work` + esplorazione pragma nel codice

**Contesto.** Parte del lavoro era solo nella cartella locale `tesi-work`: il benchmark di latenza software, i report sulle pragma e sull'esplorazione delle prestazioni, e le versioni del codice usate per quell'esplorazione (`code/HLS-pragma/`). L'obiettivo è avere **un'unica copia di lavoro**, cioè questa repo, senza perdere informazioni.

**Modifiche**
- `tesi-work/code/statistics-test/` → `benchmarks/software-latency/` (senza gli eseguibili `bench`).
- Report → `docs/reports/`: `ASCON-SHA_PERFORMANCE.docx` (esperimenti E0…E12, NE0 con screenshot di sintesi), `HLS_Pragma_Report.docx`, `pragma-analysis.docx` e `report_pragma_HLS_hash.md` (versione Markdown dell'analisi).
- `presentazione_latenza.pptx` → `docs/presentations/`.
- `docs/notes/TODO.txt` aggiornato: rimosse le voci sul MYRTUS Security Manager, che è diventato un progetto separato.
- **Non importato:** il codice di `tesi-work/code/HLS-pragma/{hybrid,sha3,ascon}-test`, cioè le versioni dell'esplorazione superate da `*-Test/`. Le sue lezioni sono riportate nel codice attuale come commenti (vedi sotto). Non importati nemmeno `opt-pragma/` e `original-hybrid-code/`, identici a quanto già presente.
- **Commenti nel codice** (`*-Test/hash.c`, **solo commenti**: verificato che, tolti i commenti, il codice è identico; KAT OK su tutte le varianti):
  - `[EXPLORED]`: pragma provate e scartate, con il motivo e i numeri (stime HLS) dagli esperimenti;
  - `[FIX comment]`: corretta la frase imprecisa secondo cui `ARRAY_PARTITION` srotola da sola i loop. In realtà rimuove soltanto il limite delle 2 porte; l'unroll lo fanno `UNROLL` o `PIPELINE` sul loop padre;
  - Ascon: chiarito che, a differenza di Keccak, la `PIPELINE` su `rounds_loop` è mantenuta (round su 5 word, NE0). Corretto il commento `nrounds=12 for sha3` → `for ascon`.

**Lezioni dall'esplorazione delle pragma** (stime di sintesi HLS, clock 10 ns)

| Esperimento | Pragma | Effetto | Esito |
|---|---|---|---|
| Ascon E1–E2 | copia locale partizionata dello stato (`stl[25]`) + copie srotolate | permutazione in 7 cicli, **28.1k LUT** (vs 4.7k) | scartata: B-01 è la via a basso costo d'area |
| Ascon E1 | `PIPELINE` su `absorbing_loop` | dipendenza di memoria su `st`, II=12 non rispettato | rimossa |
| Ascon E9 | rimozione di `INLINE off` su `keccakf_asconp12` | una permutazione per call-site: 4.7k → **9.5k LUT** | `INLINE off` mantenuta |
| Ascon E10–E12 | `UNROLL` su `squeezing_1..4` | `hash_final` diventa un modulo con una seconda permutazione: 4.7k → 6.6k LUT | mantenuta `PIPELINE II=1` |
| SHA-3 E2 | `PIPELINE` su `top_chi` vs solo sui loop interni | 5.0k LUT / BRAM 6 / 2641 cicli vs **4.2k LUT** / BRAM 18 / 3865 cicli | solo loop interni (area-first) |
| SHA-3 E5 + `rounds_loop` | `PIPELINE II=1` su `rounds_loop` | permutazione 2641 → **53 cicli**, 3.1k → 8.9k LUT (≈17× throughput/area) | scartata per il target area-first; **da rivalutare** (B-08) |

> I valori sono **stime di C Synthesis** delle versioni di esplorazione e non sono direttamente confrontabili con i valori post-route di LOG-004. Il trend però è indicativo.

---

## LOG-007 — Benchmark software portabile (x86_64 / aarch64): fonte unica, PMU, footprint

**Contesto.** Il benchmark di latenza va eseguito anche su ARM (Kria KV260) e rifatto su WSL e su Ubuntu nativo, con metriche aggiuntive, senza disturbare l'esecuzione degli algoritmi e con una definizione esplicita di cosa si misura.

**Verifica preliminare (codice benchmark vs Vitis).** Ho confrontato i sorgenti token per token, ignorando commenti, pragma, label e stile delle graffe. Il risultato è **funzionalmente equivalente**, con due differenze:
- Hybrid: Vitis contiene una tabella `keccakf_rndc` non usata in `keccakf_asconp12()` (B-06);
- SHA-3/Ascon: il benchmark usava le variabili locali `nrounds` e `chirounds` e passava `chirounds` come parametro a `chi()`, mentre Vitis usa costanti letterali. Questo può cambiare il codice generato da gcc.

**Modifiche** (`benchmarks/software-latency/`)
- **Fonte unica:** eliminate le copie `*/hash.c`, `*/hash.h`. `run_all.sh` compila `../../{Hybrid,Sha,Ascon}-Test/hash.c` in `build/<impl>/`.
- **Regione cronometrata** (documentata nel report e nel codice): una chiamata a `hash(msg, len, md, mdlen[, mode])`, cioè `hash_init` + `hash_update` + `hash_final`, chiamata diretta (macro `BENCH_MEASURE`, nessun puntatore a funzione).
- **Due fasi per caso:**
  - **A, per chiamata:** distribuzione (ns + tick). Nel loop ci sono solo letture di timestamp;
  - **B, batch:** chiamate consecutive, contatori PMU (`perf_event_open`: cicli core reali e istruzioni, solo user-space) letti solo prima e dopo il batch. Danno ns/hash senza overhead del timer, cicli/hash, IPC e **cicli/byte**.
- **Tick portabili:** `rdtsc` su x86_64 (chiamato esplicitamente TSC, non cicli reali), `cntvct_el0` + `cntfrq_el0` su aarch64. In precedenza su ARM i cicli valevano 0.
- **Calibrazione:** l'overhead del timer viene misurato e riportato, non sottratto.
- **Footprint statico:** `sizeof(hash_ctx_t)`, stima dello stack peggiore (`-fstack-usage`), `.text`/`.rodata` di `hash.o`, confronto ibrido vs (SHA-3 + Ascon).
- **Piattaforma:**
  - rilevata automaticamente (`<arch>-<native|wsl>`), flag `-march=native` / `-mcpu=native`;
  - processo fissato sull'ultimo core (`taskset`);
  - intestazione del report con CPU, kernel, governor, compilatore e stato della PMU.
- **Output:** `results/<piattaforma>/result.txt` (stesso formato a tabelle, più la tabella PMU e il footprint) e `data.tsv` (dati grezzi per i grafici). Rimosso il vecchio `result.txt` misurato in WSL: va rifatto.

**Verifica**
- x86_64 (container cloud): build, KAT, report e `data.tsv` OK. La PMU non è disponibile in quell'ambiente (fallback "n/a" verificato).
- aarch64: cross-compilazione con `aarch64-linux-gnu-gcc` ed esecuzione sotto `qemu-aarch64`. KAT OK, percorso `cntvct_el0`/`cntfrq_el0` OK.
- I valori misurati nel container **non sono rappresentativi**: VM condivisa, variazioni fino al 60% fra run identici. Le misure valide sono quelle sulle macchine reali (WSL, Ubuntu nativo, Kria).

**Da fare.** Eseguire `./run_all.sh` su WSL, Ubuntu nativo (portatile) e Kria, poi committare `results/*`.

---

## LOG-008 — Benchmark: misura robusta a clocksource lenta e SMT

**Contesto.** I primi run completi (LOG-007):
- **x86_64-wsl** (Ryzen 5 5600G) pulito e coerente: ibrido vs standalone in cicli core, SHA-3 da +0.7 a +3.1%, Ascon da −0.6 a −0.1%. cpb a 4096 B: SHA3-256 ≈ 48, SHA3-512 ≈ 87, Ascon ≈ 147.
- **x86_64-native** (portatile, Ryzen 5 3500U) **non affidabile**:
  - overhead del timer di 1467 ns per misura, perché il kernel ha scartato il TSC ("TSC found unstable after boot") e usa **HPET**: `clock_gettime` costa circa 700 ns;
  - cicli PMU incoerenti nello stesso run (+26% e −36% su singoli casi) per **SMT attivo**: la CPU 7 condivide il core fisico con la CPU 6;
  - governor `schedutil`.

**Modifiche** (`bench_common.h`, `run_all.sh`)
- **Fase A** con sole letture dei tick (`rdtsc` / `cntvct_el0`), nessuna `clock_gettime` nel loop; ns = tick / f_tick, con la frequenza calibrata una volta all'avvio. Il misurato non dipende più dalla clocksource del kernel. Su un singolo core fissato il TSC è affidabile anche quando il kernel lo scarta come clocksource globale.
- **Fase B** divisa in 10 sotto-batch: si riporta la **mediana** e la **dispersione** `disp%` = (max − min) / mediana, che serve da indicatore di qualità.
- Testata del report: clocksource e costo di `clock_gettime`, stato SMT e CPU sorelle. Nuova sezione **"Avvisi sulla qualità della misura"**: clocksource lenta, SMT con fratello attivo, governor diverso da `performance`, PMU multiplexata, `disp%` > 5%.
- `data.tsv`: aggiunte le colonne `spread_pct` e `pmu_scaled`.

**Verifica.** Container x86: quick run OK e avvisi corretti (il container è rumoroso, quindi scatta l'avviso `disp%`). aarch64 sotto qemu: KAT OK, formato corretto.

**Da fare.** Rifare i run con la nuova metodologia su **tutte e tre** le piattaforme, così sono confrontabili. Sul portatile: SMT disattivato e governor `performance` durante la misura.

---

## LOG-009 — Benchmark: 10 000 iterazioni e isolamento del dispositivo (livello 1)

**Contesto.** Con la metodologia di LOG-008:
- **x86_64-wsl** è pulito: dispersione < 2.3% (un solo caso al 33%, con mediana comunque coerente). Ibrido vs standalone in cicli: SHA3-256 da +0.2 a +1.7%, SHA3-512 da −0.6 a +2.1%, Ascon da −0.9 a −0.1%.
- **x86_64-native** (portatile), pur con SMT spento e governor `performance`, ha 6 casi con dispersione fra il 10 e il 55%. Sono consecutivi nel tempo: è un disturbo durato minuti (probabile throttling termico o processi in background). Ascon, misurato per ultimo, è perfetto. L'indicatore `disp%` li ha segnalati correttamente.

**Decisioni (su proposta di A. Monni)**
1. **10 000 iterazioni** per fase invece di 100 000: statisticamente sufficienti (sotto-batch da 1 000 chiamate) e run 10 volte più corti, quindi meno esposti a riscaldamento e attività di sistema.
2. **Isolamento del dispositivo**, livello 1 (runtime, senza riavvio): sul core di misura gira solo il benchmark e il resto del sistema è a riposo.

**Modifiche**
- `run_all.sh`:
  - 10 000 iterazioni (quick: 1 000);
  - core di misura passato da `isolate.sh` (`BENCH_CORE`);
  - riga "Isolamento" nella testata;
  - avviso "dispositivo NON isolato" su Linux nativo;
  - `NCPU` letto con `getconf` (le CPU online, non quelle concesse al processo).
- Nuovo `isolate.sh` (`on` | `off` | `status` | `run`):
  - SMT spento e governor `performance`;
  - core di misura riservato: tutti gli altri processi spostati sugli altri core (`systemctl set-property --runtime … AllowedCPUs=` su `user.slice`, `system.slice`, `init.scope`);
  - interrupt spostati;
  - servizi automatici fermati;
  - benchmark eseguito come utente normale in `bench.slice`;
  - ripristino completo anche con Ctrl+C.
- Non applicabile in WSL (scheduler di Windows): lì l'unica misura possibile è chiudere le app, ed è dichiarato come limite.

**Verifica.** Sintassi e logica di selezione delle CPU verificate nel container ("0-1" → core 1, altri "0"). `isolate.sh on/off` richiede systemd come PID 1, quindi la prima esecuzione reale avviene sul portatile e sulla Kria.

---

## LOG-010 — Flusso HLS da Tcl e sweep del clock

**Contesto.** Il flusso dalla GUI non è ripetibile né scriptabile. Per la metodologia clock/Fmax serve uno sweep del clock target HLS: stringendo il clock, l'area cresce. Si cerca prima il compromesso throughput/area in HLS, poi la Fmax in Vivado sull'RTL scelto.

**Modifiche** (`scripts/hls/`, commit `987314a`, `6d7082c`, `986025e`)
- `run_point.tcl`: una variante × un clock target, `csim → csynth → cosim → export_design -flow impl` (Vivado out-of-context). Impostazioni portate da `hls_config.cfg`: part, top, `sim.O`, `ip_catalog`. `clock_uncertainty=27%` è reso esplicito.
- `enable_auto_rewind=true` per **tutte** le varianti. **[WAS]** In `Ascon-Test/hls_config.cfg` era `=0`. **[OPT]** Il confronto ibrido vs standalone deve essere fatto a parità di condizioni.
- `run_all.bat` (tre varianti a un clock), `sweep_hls.bat` (griglia di clock, default 10 / 6.67 / 5 / 4 ns = 100 / 150 / 200 / 250 MHz), `collect.tcl` (archivio dei report e `summary.csv`). Il prefisso di ogni colonna indica la fonte: `csyn_` stima HLS, `syn_` Vivado post-synthesis, `impl_` post-route, `cosim_` cicli di co-simulazione.

**Risultati post-route** (`results/hls/baseline/summary.csv`; Vivado OOC, timing chiuso in tutti i 12 punti)

| Variante | T_HLS [ns] | LUT | FF | BRAM | CP post-route [ns] | f [MHz] | Cosim latency max (KAT) |
|---|---:|---:|---:|---:|---:|---:|---:|
| Hybrid | 10 | 3281 | 2215 | 10 | 6.169 | 162.1 | 14352 |
| Hybrid | 6.67 | 3279 | 2222 | 10 | 5.329 | 187.7 | 14448 |
| Hybrid | 5 | 3142 | 2426 | 10 | 4.502 | 222.1 | 17009 |
| Hybrid | 4 | 3044 | 2600 | 6 | 3.819 | 261.8 | 17459 |
| SHA-3 | 10 | 2214 | 1551 | 10 | 6.023 | 166.0 | 14250 |
| SHA-3 | 6.67 | 2219 | 1565 | 10 | 5.362 | 186.5 | 14346 |
| SHA-3 | 5 | 2053 | 1829 | 10 | 4.165 | 240.1 | 16907 |
| SHA-3 | 4 | 1675 | 2002 | 10 | 3.814 | 262.2 | 17358 |
| Ascon | 10 | 1148 | 1020 | 4 | 4.735 | 211.2 | 317 |
| Ascon | 6.67 | 1148 | 1020 | 4 | 4.168 | 239.9 | 317 |
| Ascon | 5 | 1189 | 1086 | 4 | 4.072 | 245.6 | 341 |
| Ascon | 4 | 1178 | 1165 | 4 | 3.529 | 283.4 | 359 |

**Note**
- La latenza di cosim aggrega i 4 vettori KAT e non è confrontabile tra varianti: il throughput per algoritmo è misurato con LOG-011.
- Ascon @ 10 ns differisce da LOG-004 (1148 vs 1200 LUT, 1020 vs 744 FF) per `auto_rewind`. Da qui in avanti i valori di riferimento sono quelli del flusso Tcl.

---

## LOG-011 — Testbench in modalità throughput

**Contesto.** Le latenze di cosim sui KAT mescolano algoritmi e lunghezze diverse. Il throughput per algoritmo richiede il costo in cicli di un blocco di rate.

**Modifiche** (`*-Test/main.c`, `scripts/hls/run_cosim.tcl`, `cosim_all.bat`; commit `fb3c1ff`)
- **Senza argomenti:** i 4 KAT come prima. **[WAS]** `return 0`: csim/cosim davano PASS anche con un digest sbagliato. **[OPT]** Exit diverso da zero in caso di mismatch.
- **Con `-argv <algo>`** (`sha3-256`, `sha3-512`, `ascon`, più `sha3-256v` / `sha3-512v` per il controllo di linearità):
  1. KAT eseguiti in C puro su `hash()`, senza transazioni RTL;
  2. **esattamente due** transazioni RTL `L(len0)` e `L(len1)`, con `len1 − len0 = k · rate`.
  
  Dal report di cosim: `cicli/blocco = (lat_max − lat_min) / k`. Ogni digest RTL è confrontato con `hash()`.
- `run_cosim.tcl` riapre un punto già sintetizzato senza `-reset` (csynth e impl restano) e lancia una cosim per algoritmo → `cosim/<algo>.rpt`. Il report KAT viene salvato come `cosim/kat.rpt`.

**Verifica.** gcc: KAT OK e tutte le configurazioni di throughput OK; un algoritmo sconosciuto dà exit 1. **Cosim non ancora eseguita.**

---

## LOG-012 — Ristrutturazione repo: versioni di design e flusso di riferimento

**Contesto.**
- Esistevano due serie di report "ufficiali": quella della GUI (`*-Test/*-Test/reports/`, LOG-004) e quella del flusso Tcl (`results/hls/`), con configurazioni diverse.
- I risultati non erano separati per versione del design: un branch di ottimizzazione avrebbe sovrascritto i risultati della baseline.

**Modifiche**
- **Versione di design.** Nuovo `scripts/hls/design.txt` (tracciato) con l'etichetta della versione (`baseline`, `b01`, …), letta da `scripts/hls/common.tcl`; la variabile d'ambiente `DESIGN` la sovrascrive. Gli output finiscono in:
  - `build/hls/<design>/<variant>/T_<ns>/` (ignorato da git);
  - `results/hls/<design>/<variant>/T_<ns>/` e `results/hls/<design>/summary.csv` (tracciati).
  
  L'etichetta si cambia nel primo commit di ogni branch: il branch non può sovrascrivere i risultati di un altro design.
- `run_point.tcl`, `run_cosim.tcl`, `collect.tcl` usano `common.tcl` (`env_or`, `ROOT`, `DESIGN`).
- `collect.tcl`:
  - colonna `design` in `summary.csv`;
  - archivia anche `cosim/<algo>.rpt`;
  - per le colonne `cosim_*` usa `cosim/kat.rpt` quando esiste. **[WAS]** Dopo `run_cosim.tcl`, `hls/sim/report/` contiene l'ultimo run di throughput, quindi venivano letti i cicli sbagliati.
- `results/hls/{Hybrid,Sha,Ascon}-Test/` e `summary.csv` → `results/hls/baseline/` (`git mv`).
- **Output della GUI non più tracciati** (`*-Test/*-Test/`: report, summary, IP impacchettato). Restano nella storia git: i valori di LOG-004 sono recuperabili dal commit `fb3c1ff`. La GUI resta per l'ispezione (schedule viewer).
- `Ascon-Test/hls_config.cfg`: `enable_auto_rewind=0` → `=1`, come nel flusso Tcl (LOG-010).

**Regole di lavoro**
- `main` contiene solo design verificati: cosim PASS e voce nel LOGBOOK.
- Ogni voce del backlog si sviluppa in un branch dedicato (`b01-remove-union`, …), con `design.txt` aggiornato nel primo commit, e si integra in `main` con un merge.
- Il flusso di riferimento è quello Tcl (`scripts/hls/`). I sorgenti restano unici in `*-Test/`.

**Verifica.** `collect.tcl` testato con `tclsh` su un albero `build/` di prova (report KAT preservato, `cosim/*.rpt` archiviati, etichetta non valida rifiutata). `run_point.tcl` e `run_cosim.tcl` testati con comandi Vitis fittizi (path e banner). Il run reale di `collect.tcl` sui build spostati rigenera `results/hls/baseline/`.

---

## LOG-013 — B-01: rimozione della `union` sullo stato

**Contesto.** La `union { uint8_t b[200]; uint64_t q[25]; } st` in `hash_ctx_t` impedisce a HLS di separare lo stato dal resto del contesto. Nella baseline tutta la struct (stato + contatori) è un'unica memoria `H_i` da 64 bit × 27, su cui non si può applicare `ARRAY_PARTITION` (backlog B-01). Il lavoro si sviluppa nel branch `b01-remove-union`, con `design.txt` = `b01`. Ordine: Hybrid, poi SHA-3 e Ascon.

### Hybrid

**Modifiche** (`Hybrid-Test/hash.h`, `hash.c`; commit `4abf98a`)
- `hash.h`: **[WAS]** union → **[OPT]** `uint64_t st[25]`.
- `hash.c`: due helper `INLINE`, `st_get_byte()` e `st_xor_byte()`, ricostruiscono la vista a byte con shift/mask. Il byte `idx` sta nella word `idx >> 3`, alla lane `idx & 7`, in little-endian come in FIPS 202 e SP 800-232. La mappatura quindi è la stessa per i due algoritmi e non dipende da `mode`.
- Accessi aggiornati:
  - 9 accessi a byte (absorb, padding, squeeze);
  - 2 accessi a word;
  - 6 call-site della permutazione.
- **Nessuna pragma nuova.** La `ARRAY_PARTITION` sullo stato resta commentata, così B-01 si misura da solo.

**Flusso** (`scripts/hls/`)
- `run_point.tcl`: nuovo parametro `AUTO_PARTITION`, default `off`, che imposta `config_array_partition -throughput_driven` (vedi sotto).
- `run_point.tcl` cancella anche la `cosim/` del punto dopo `open_component -reset`. **[WAS]** Il `kat.rpt` di una sintesi precedente sopravviveva al reset e veniva archiviato come KAT della nuova.
- `common.tcl`: `WARNING` se la variabile d'ambiente `DESIGN` non coincide con `design.txt`. Una variabile rimasta impostata nella shell aveva mandato un run b01 in `build/hls/baseline/`.
- `collect.tcl`: archivia `hls_config.cfg` senza la riga `cosim.argv=` lasciata da `run_cosim.tcl`.

**Partizionamento automatico di HLS: disattivato.** Al primo run di b01 con le impostazioni di default del tool (`throughput_driven auto`), HLS ha dedotto da solo `array_partition type=cyclic factor=3` sullo stato (`HLS 214-270`, a causa della `PIPELINE` di `theta_C`). Con 3 banchi da 9 word, ogni accesso con indice calcolato a runtime richiede banco = word % 3 e indirizzo = word / 3:
- negli helper a byte un `urem` sequenziale da 35 cicli più 4 DSP;
- `urem` da 8 cicli nei loop della permutazione, con profondità di pipeline da 2 a 9–10.

Risultato (run non archiviato; post-route e cosim @ 10 ns):

| Hybrid @ 10 ns | LUT | FF | BRAM | DSP | f [MHz] | cicli/blocco SHA3-256 / SHA3-512 / Ascon |
|---|---:|---:|---:|---:|---:|---|
| b01 + partizionamento automatico | 5300 | 4497 | 0 | 4 | 139.2 | 10338 / 7970 / 826 |

**Decisione:** `AUTO_PARTITION=off` come default del flusso. Ogni partizionamento dello stato sarà una pragma esplicita, annotata `[OPT]`. La baseline non cambia: in nessuno dei suoi 12 log c'è un messaggio `214-270`.

**Risultati** (`results/hls/b01/`, @ 10 ns; area e frequenza post-route Vivado OOC, cicli dalla cosim)

| Hybrid @ 10 ns | LUT | FF | BRAM | DSP | CP [ns] | f [MHz] | Cosim KAT min / avg / max |
|---|---:|---:|---:|---:|---:|---:|---|
| baseline | 3281 | 2215 | 10 | 0 | 6.169 | 162.1 | 2287 / 5853 / 14352 |
| b01 | 3183 | 2606 | 0 | 0 | 6.653 | 150.3 | 2281 / 5690 / 13832 |

Throughput dalla cosim in modalità throughput (LOG-011): cicli/blocco = `(L(len1) − L(len0)) / k`; TP = bit di rate × f post-route / cicli per blocco.

| Hybrid @ 10 ns | Algoritmo | L(len0) | L(len1) | k | cicli/blocco | TP [Mbps] | TP/kLUT |
|---|---|---:|---:|---:|---:|---:|---:|
| baseline | SHA3-256 | 3319 | 7241 | 1 | 3922 | 44.97 | 13.71 |
| baseline | SHA3-512 | 3351 | 14157 | 3 | 3602 | 25.92 | 7.90 |
| baseline | Ascon | 2287 | 17839 | 32 | 486 | 21.35 | 6.51 |
| b01 | SHA3-256 | 3309 | 6959 | 1 | 3650 | 44.80 | 14.08 |
| b01 | SHA3-512 | 3341 | 13715 | 3 | 3458 | 25.04 | 7.87 |
| b01 | Ascon | 2281 | 17321 | 32 | 470 | 20.47 | 6.43 |

**Osservazioni**
- **Area.** Le 10 BRAM della baseline scompaiono: in b01 Vivado mette lo stato in LUTRAM (stima csynth: `H_st` 64 bit × 25, `RAM_1WNR`). LUT −3%, FF +18%.
  - Ipotesi da verificare: senza la union le scritture a byte diventano read-modify-write su word da 64 bit, quindi non servono più i byte-enable delle BRAM.
- **Cicli.** Da −4% a −7% per blocco. Il percorso critico si allunga: f post-route da 162.1 a 150.3 MHz (−7%). Il throughput resta circa invariato (da −0.4% a −4%), il TP/kLUT è alla pari.
- **Baseline.** HLS aveva già scelto `RAM_1WNR` (RAM replicata con più porte di lettura) per la memoria della union: `theta_C` e `rho_pi_loop` arrivano già a II=1. I commenti nel codice secondo cui II=1 "non è raggiungibile per la RAM a 2 porte" non descrivono il comportamento della 2025.1: il costo era nelle BRAM replicate. I commenti vanno corretti.
- **Cosa sblocca B-01.** Lo stato ora è un array ordinario: è possibile la `ARRAY_PARTITION` esplicita (`complete` o `cyclic` con fattore potenza di 2/5) e la ristrutturazione dei loop. È il prossimo passo, misurabile rispetto a `b01`.

**Verifica**
- gcc: equivalenza (`tests/equivalence/run.sh`, 771 vettori contro hashlib/pyascon), KAT, modalità throughput, ASan/UBSan.
- HLS: csim PASS, cosim PASS (KAT e 3 run di throughput), timing chiuso.

**Note**
- I report della cosim di throughput della baseline Hybrid @ 10 ns (valori nella tabella sopra) sono andati persi con il build sovrascritto. Si rigenerano da `main`.
- `collect.tcl` ora conserva le righe archiviate il cui build non esiste più. **[WAS]** `summary.csv` veniva ricostruito solo da `build/`, quindi cancellare un build eliminava la sua riga.

### SHA-3

**Modifiche** (`Sha-Test/hash.h`, `hash.c`)
- Stessa modifica dell'Hybrid, limitata all'indirizzamento di SHA-3: `uint64_t st[25]` e gli helper generici `st_get_byte()` / `st_xor_byte()`.
- L'indice di word variabile serve davvero: l'absorb tocca le word 0–16 (rate 136 B) o 0–8 (72 B), l'output le word 0–7.
- Accessi aggiornati: 4 a byte, 1 a word, 2 call-site. Nessuna pragma nuova.

### Ascon

**Modifiche** (`Ascon-Test/hash.h`, `hash.c`): versione specializzata, non quella generica dell'Hybrid.
- **Stato a 5 word.** **[WAS]** union da 25 word, di cui 20 inutilizzate → **[OPT]** `uint64_t st[5]` (i 320 bit dello stato Ascon). Il prototipo diventa `keccakf_asconp12(uint64_t st[5])`.
- **Indice di word costante.** La rate è 8 byte, cioè `st[0]`: absorb, padding e squeeze toccano solo `st[0]`. Gli helper `st0_get_byte()` / `st0_xor_byte()` selezionano solo la lane, senza indice di word.
- **`init_loop`.** Passa da 25 a 5 iterazioni: è la prima voce di B-07, assorbita qui.
- Accessi aggiornati: 6 a byte, IV, 5 call-site. Nessuna pragma nuova.
- **Motivazione.** Le standalone sono il caso migliore per ciascun algoritmo. L'indirizzamento generico resta solo nell'Hybrid, dove lo impone SHA-3: fa parte del costo della crypto-agility.

### Riepilogo B-01 (@ 10 ns; area e frequenza post-route Vivado OOC, cicli dalla cosim di throughput)

| Variante | Design | LUT | FF | BRAM | f [MHz] | Algoritmo | cicli/blocco | TP [Mbps] | TP/kLUT |
|---|---|---:|---:|---:|---:|---|---:|---:|---:|
| Hybrid | baseline | 3281 | 2215 | 10 | 162.1 | SHA3-256 | 3922 | 44.97 | 13.71 |
| | | | | | | SHA3-512 | 3602 | 25.92 | 7.90 |
| | | | | | | Ascon | 486 | 21.35 | 6.51 |
| Hybrid | b01 | 3183 | 2606 | 0 | 150.3 | SHA3-256 | 3650 | 44.80 | 14.08 |
| | | | | | | SHA3-512 | 3458 | 25.04 | 7.87 |
| | | | | | | Ascon | 470 | 20.47 | 6.43 |
| SHA-3 | baseline | 2214 | 1551 | 10 | 166.0 | SHA3-256 | 3898 | 46.33 | 20.93 |
| | | | | | | SHA3-512 | 3578 | 26.72 | 12.07 |
| SHA-3 | b01 | 2101 | 1950 | 0 | 192.0 | SHA3-256 | 3626 | 57.61 | 27.42 |
| | | | | | | SHA3-512 | 3434 | 32.21 | 15.33 |
| Ascon | baseline | 1148 | 1020 | 4 | 211.2 | Ascon | 61 | 221.6 | 193.0 |
| Ascon | b01 | 983 | 975 | 4 | 300.1 | Ascon | 45 | 426.8 | 434.2 |

Cosim (cicli): SHA-3 `L(0)` / `L(136)` = 3289 / 7187 (baseline) → 3283 / 6909 (b01); `L(0)` / `L(216)` = 3321 / 14055 → 3315 / 13617. Ascon `L(0)` / `L(256)` = 160 / 2112 → 136 / 1576.

**Osservazioni**
- **LUT in calo in tutte le varianti:** −3% (Hybrid), −5% (SHA-3), −14% (Ascon).
  - Nell'Hybrid e in SHA-3 le 10 BRAM dello stato spariscono (lo stato va in LUTRAM); i FF crescono (+18%, +26%).
  - In Ascon restano 4 BRAM. La csynth stimava 0 BRAM per `H_st` (`ram_t2p` 64 bit × 5) e il report gerarchico non le attribuisce a un sotto-modulo: da verificare in Vivado.
- **Il throughput dipende dalla variante:**
  - Hybrid: invariato (cicli da −4% a −7%, ma f −7%);
  - SHA-3: +24% (SHA3-256), grazie a meno cicli e f +16%;
  - Ascon: +93%, con 26% di cicli in meno e f +42% (CP post-route da 4.735 a 3.332 ns).
- **Il caso Hybrid.** È l'unico in cui la frequenza scende. L'ipotesi, da verificare sul percorso critico del timing report, è che la logica d'indirizzamento generica (indice di word variabile, condivisa dai due algoritmi) sia la causa: sarebbe un primo dato quantitativo sul costo dell'agilità.
- **Cosa sblocca B-01.** Il partizionamento esplicito dello stato, che è il passo successivo, va misurato rispetto a `b01`.

---

## LOG-014 — B-03: interfaccia AXI4-Stream + AXI4-Lite

**Contesto.** Il top `hash_top(uint8_t in[256], …, uint8_t md[64], …)` era un wrapper con porte `ap_memory` attorno alla funzione software `hash()`, aggiunto solo per rendere sintetizzabile il codice. Un IP con queste porte non si collega all'AXI DMA dello Zynq. Il riferimento per l'integrazione è il driver `/dev/uniss_dma` (mdc-suite, AXI-based-driver-applications): un canale MM2S per l'ingresso, un canale S2MM per l'uscita, e S2MM chiude il trasferimento su TLAST. Il lavoro si sviluppa nel branch `b03-axi-stream`, con `design.txt` = `b03`.

**Decisioni**
- **Dati.** AXI4-Stream a 64 bit (`hls::stream<ap_axiu<64,0,0,0>>`): un beat corrisponde a una word di stato. Le rate di 136, 72 e 8 byte sono tutte multiple di 8.
- **Controllo.** AXI4-Lite (`s_axilite`) per `inlen`, `mdlen`, `mode` e `return`, con `ap_ctrl_hs`. L'alternativa `ap_ctrl_none` con header in-band è stata scartata per le restrizioni in cosim.
- **Lunghezza.** `inlen` stabilisce quanti byte entrano nell'hash, TLAST stabilisce dove finisce lo stream. L'IP consuma sempre fino a TLAST e restituisce 1 se i due non coincidono:
  - non c'è stallo con un DMA programmato male;
  - nessun beat avanzato finisce nel messaggio successivo;
  - il messaggio vuoto funziona con `inlen = 0`, senza trasferimento DMA.
- **Codice.** C++ (`hash.cpp`, `main.cpp`), con un solo percorso: `hash()` e la API a puntatori sono eliminate.

### Hybrid

**Modifiche** (commit `145f076`: rinomina in `.cpp` e `design.txt`; normalizzazione dei fine riga di `hash.cpp`; codice nel commit LOG-014)
- `hash_top(hls::stream<axis64_t> &in, &out, int inlen, int mdlen, uint8_t mode) -> int`. È il top dell'IP: crea il contesto e chiama `hash_init` (invariata) → `hash_absorb` → `hash_squeeze`.
- **`hash_absorb`.** **[WAS]** `hash_update`, un byte per iterazione con `st_xor_byte()` → **[OPT]** un beat per iterazione, XOR nella word `w`; l'ultimo beat parziale è mascherato in base a `inlen`. La permutazione parte quando `w` raggiunge `rsiz/8`. Il drain fino a TLAST restituisce 1 in caso di mismatch.
- **`hash_squeeze`.** **[WAS]** `hash_final` con loop a byte (`st_get_byte`) → **[OPT]** una word per beat, con TKEEP e TLAST sull'ultimo beat. SHA-3 emette `ceil(mdlen/8)` beat; Ascon 4 beat di `st[0]`, con le 3 chiamate alla permutazione invariate. Il padding è invariato.
- Rimossi `hash()`, `hash_update`/`hash_final` (`void*`), le porte array e `st_get_byte`.
- **Testbench (`main.cpp`).** Fa la parte del DMA e controlla TLAST, TKEEP, i beat avanzati e `ap_return`.
  - Default: i 4 KAT. In csim si aggiungono i test di robustezza.
  - `-argv robust`: TLAST in anticipo o in ritardo e lunghezza esatta, anche in cosim.
  - Modalità throughput: digest attesi da `golden.txt`.
- **`tests/equivalence/`.** `kat_sweep.c` pilota gli stream per l'Hybrid. **[WAS]** `run.sh` rieseguiva il binario precedente se la compilazione falliva (falso OK con `g++` mancante) → **[OPT]** il binario viene rimosso prima della compilazione e l'esito controllato.

**Interfaccia sintetizzata** (csynth, `s_axi_control`, 32 bit)

| Offset | Registro | Accesso | Note |
|---|---|---|---|
| `0x00` | `CTRL` | RW | bit 0 `AP_START`, 1 `AP_DONE`, 2 `AP_IDLE`, 3 `AP_READY`, 7 `AUTO_RESTART` |
| `0x04` / `0x08` / `0x0C` | `GIER` / `IP_IER` / `IP_ISR` | RW | interrupt |
| `0x10` | `ap_return` | R | 0 = OK, 1 = TLAST ≠ `inlen` |
| `0x18` | `inlen` | W | byte del messaggio |
| `0x20` | `mdlen` | W | byte del digest |
| `0x28` | `mode` | W | 0 = Ascon, > 0 = SHA-3 |

AXIS `in_r` / `out_r` (le porte `in`/`out` vengono rinominate da HLS): TDATA 64, TKEEP 8, TSTRB 8, TLAST, register mode `both`.

**Risultati** (`results/hls/b03/`, @ 10 ns; area e frequenza post-route Vivado OOC, cicli dalla cosim)

| Hybrid @ 10 ns | LUT | FF | BRAM | DSP | CP [ns] | f [MHz] | Cosim KAT min / avg / max |
|---|---:|---:|---:|---:|---:|---:|---|
| b01 | 3183 | 2606 | 0 | 0 | 6.653 | 150.3 | 2281 / 5690 / 13832 |
| b03 | 3665 | 3244 | 0 | 0 | 5.326 | 187.8 | 2275 / 4534 / 13109 |

| Hybrid @ 10 ns | Algoritmo | L(len0) | L(len1) | k | cicli/blocco | TP [Mbps] | TP/kLUT |
|---|---|---:|---:|---:|---:|---:|---:|
| b01 | SHA3-256 | 3309 | 6959 | 1 | 3650 | 44.80 | 14.08 |
| b01 | SHA3-512 | 3341 | 13715 | 3 | 3458 | 25.04 | 7.87 |
| b01 | Ascon | 2281 | 17321 | 32 | 470 | 20.47 | 6.43 |
| b03 | SHA3-256 | 3283 | 6576 | 1 | 3293 | 62.05 | 16.93 |
| b03 | SHA3-512 | 3287 | 13094 | 3 | 3269 | 33.09 | 9.03 |
| b03 | Ascon | 2275 | 16643 | 32 | 449 | 26.77 | 7.30 |

Cosim `robust`: Pass (3 transazioni: TLAST in anticipo, TLAST in ritardo, lunghezza esatta).

**Osservazioni**
- **Absorb.** Passa da circa 3 cicli per byte a circa 3 cicli per word: la differenza tra SHA3-256 (17 word) e SHA3-512 (9 word) è 24 cicli per 8 word. Il costo per blocco ora è quasi tutto nella permutazione: circa 3240 cicli per Keccak-f e circa 445 per Ascon-p12 sul datapath condiviso, con i loop ancora rolled.
- **Area.** LUT +15% e FF +24% rispetto a b01. Comprendono gli adattatori AXI4-Lite (`s_axi_control`) e i register slice AXIS (`both` su due stream da 81 bit). Il dettaglio per modulo è da leggere nel report gerarchico di Vivado.
- **Frequenza.** f post-route da 150.3 a 187.8 MHz (+25%). Ipotesi da verificare sul percorso critico: la rimozione dei percorsi a byte di absorb e squeeze.
- **Throughput.** +39% (SHA3-256), +32% (SHA3-512), +31% (Ascon). TP/kLUT +20%, +15%, +14%.
- **Confronto con le standalone.** Vedi il riepilogo sotto, a parità di interfaccia.

**Verifica**
- g++ con gli header di Vitis 2025.1.1: KAT, robust, 5 configurazioni di throughput, equivalenza su 771 vettori via stream, ASan/UBSan puliti. Controllo negativo: un TLAST sbagliato viene rilevato.
- HLS: csim PASS (KAT + robust), cosim PASS (KAT, 3 run di throughput, robust), timing chiuso.

### SHA-3

**Modifiche** (commit strutturale `ee186f8`: rinomina in `.cpp`, fine riga LF, cfg della GUI; codice in `5aef631`)
- Stessa trasformazione dell'Hybrid, senza `mode`: `int hash_top(in, out, inlen, mdlen)`. AXI4-Lite: `ap_return` (`0x10`), `inlen` (`0x18`), `mdlen` (`0x20`).
- Testbench: stessi helper di stream, test `robust`, digest attesi da `golden.txt`.

### Ascon

**Modifiche** (commit strutturale: rinomina in `.cpp`, fine riga LF, cfg della GUI; codice in `1aa1b4d`)
- `int hash_top(in, out, inlen)`. Niente `mode` né `mdlen`: il digest di Ascon-Hash256 è sempre di 32 byte. **[WAS]** `mdlen` nel contesto e in `hash_init`, impostato ma mai letto → **[OPT]** rimosso. AXI4-Lite: `ap_return` (`0x10`), `inlen` (`0x18`).
- **Absorb.** Specializzato sulla rate di 8 byte: un beat corrisponde a un blocco. Ogni beat pieno viene XORato in `st[0]` e seguito dalla permutazione; l'ultimo beat parziale è mascherato in base a `inlen`.
- **Squeeze.** 4 beat di `st[0]`, con le 3 chiamate alla permutazione invariate. `st0_get_byte` è rimosso.
- `tests/equivalence/kat_sweep.c`: tutte e tre le varianti passano per gli stream.

### Riepilogo B-03 (@ 10 ns; area e frequenza post-route Vivado OOC, cicli dalla cosim di throughput)

| Variante | LUT | FF | BRAM | f [MHz] | Algoritmo | L(len0) / L(len1) | k | cicli/blocco | TP [Mbps] | TP/kLUT |
|---|---:|---:|---:|---:|---|---|---:|---:|---:|---:|
| Hybrid | 3665 | 3244 | 0 | 187.8 | SHA3-256 | 3283 / 6576 | 1 | 3293 | 62.05 | 16.93 |
| | | | | | SHA3-512 | 3287 / 13094 | 3 | 3269 | 33.09 | 9.03 |
| | | | | | Ascon | 2275 / 16643 | 32 | 449 | 26.77 | 7.30 |
| SHA-3 | 2527 | 2613 | 0 | 200.0 | SHA3-256 | 3258 / 6527 | 1 | 3269 | 66.56 | 26.34 |
| | | | | | SHA3-512 | 3262 / 12997 | 3 | 3245 | 35.50 | 14.05 |
| Ascon | 1103 | 1270 | 4 | 257.7 | Ascon | 130 / 898 | 32 | 24 | 687.20 | 623.03 |

Rispetto a b01: SHA-3 TP +16% / +10% (SHA3-256 / SHA3-512) e TP/kLUT −4% / −8%; Ascon da 45 a 24 cicli/blocco, TP da 426.8 a 687.2 Mbps (+61%) e TP/kLUT +43%. Cosim `robust`: Pass in tutte e tre le varianti.

**Area per modulo** (report gerarchico post-route, LUT / FF)

| Modulo | Hybrid | SHA-3 | Ascon |
|---|---|---|---|
| permutazione `keccakf_asconp12` | 2233 / 1823 | 1540 / 1288 | 693 / 656 |
| stato `H_st` | 764 / 320 | 418 / 320 | 93 / 0 (+ 4 BRAM) |
| `s_axi_control` (AXI4-Lite) | 163 / 126 | 184 / 118 | 108 / 85 |
| register slice AXIS (dati in + out) | 233 / 266 | 151 / 266 | 153 / 266 |
| **totale** | 3665 / 3244 | 2527 / 2613 | 1103 / 1270 |

**Osservazioni**
- **Costo dell'interfaccia.** `s_axi_control` più i register slice valgono circa 260–400 LUT e 350–390 FF per variante: il 24% dei LUT di Ascon, l'11–13% di Hybrid e SHA-3.
- **Le 4 BRAM di Ascon** appartengono a `H_st` (stato di 5 word × 64 bit, `ram_t2p`): Vivado ha mappato in BRAM una memoria che la csynth stimava 0 BRAM. Il partizionamento completo dello stato (5 registri) le eliminerebbe.
- **Permutazione dell'Hybrid.** Usa 2233 LUT, esattamente la somma di quelle delle due standalone (1540 + 693), e 121 FF in meno. In questa fase, con i loop rolled e lo stato in memoria, la condivisione del datapath non riduce i LUT della permutazione. È un dato puntuale, da ricontrollare dopo l'ottimizzazione del datapath.
- **Hybrid contro due standalone.**
  - Area: 3665 LUT contro 3630 della somma (+1%); FF 3244 contro 3883 (−16%); 0 BRAM contro 4.
  - SHA3-256: il throughput dell'Hybrid è il 93% di quello della standalone.
  - Ascon: l'Hybrid fa 449 cicli per blocco, la standalone 24. Nella standalone `rounds_loop` è in pipeline con II=1 sullo stato a 5 word; nell'Hybrid Ascon passa per il datapath generico (stato a 25 word in memoria, loop rolled dimensionati per Keccak).
  - Allo stato attuale l'Hybrid non è giustificato in termini di throughput/area: per Ascon, TP/kLUT 7.3 contro 189 del sistema formato dalle due standalone. Il collo di bottiglia è il ramo Ascon del datapath condiviso: è il primo bersaglio delle ottimizzazioni (partizionamento esplicito dello stato, ristrutturazione dei loop).

**Verifica**
- g++: KAT, `robust`, throughput ed equivalenza (771 / 514 / 257 vettori) via stream; ASan/UBSan puliti; controlli negativi rilevati.
- HLS: csim PASS, cosim PASS (KAT, throughput, `robust`), timing chiuso in tutte e tre le varianti.

**Note**
- Il benchmark software (`benchmarks/software-latency`) non compila più (`hash.c`, `hash()`): va adattato a fine lavoro.

---

## LOG-015 — B-04: versione in-band e flusso Vivado per la KV260

**Contesto.** I relatori hanno indicato due cose: riusare gli script Tcl del repo [mdc-suite/AXI-based-driver-applications](https://github.com/mdc-suite/AXI-based-driver-applications) per i flussi Vitis e Vivado, e passare i parametri nel primo buffer dello stream invece che tramite AXI4-Lite. Il motivo è che il loro driver `uniss_dma` pilota solo gli AXI DMA. Gli script Vivado del repo sono dump di Vivado 2021.2/2023 legati ai loro design (AES, VPA), quindi non si possono rieseguire così come sono:
- controllo bloccante sulla versione del tool;
- percorsi assoluti;
- versioni delle IP fissate;
- checkpoint importati.

Per questo il flusso è stato riscritto per Vivado 2025.1.1 mantenendo la stessa architettura di sistema. Si producono entrambe le versioni dell'IP, `lite` (AXI4-Lite, interfaccia b03) e `ib` (in-band), nelle tre varianti. In tutto sono 6 IP e 6 bitstream, con etichetta di design `b04`.

**Decisioni**
- **Un solo sorgente per variante.** La versione si sceglie a compile time con `-DHASH_INBAND` (Tcl: `CTRL=lite|ib`). La spugna (init / absorb / squeeze) è la stessa nelle due versioni; cambia solo il top.
- **Versione `ib`.**
  - `ap_ctrl_none`, quindi l'IP è free-running come `VPA_IP`. La cosim resta possibile perché tutte le porte sono `hls::stream` (UG1399).
  - **Header** nel primo beat dello stream di ingresso: `[31:0]` inlen, `[47:32]` mdlen, `[55:48]` mode. Il formato è comune alle tre varianti; le standalone ignorano i campi che non usano.
  - **Beat di stato** dopo il digest, con TLAST: 0 = OK, 1 = TLAST ≠ inlen. Sostituisce `ap_return`. Il trasferimento S2MM diventa digest + 8 byte.
  - **Robustezza invariata.** L'IP consuma sempre lo stream fino a TLAST. Si aggiunge il caso "TLAST già sull'header con inlen > 0".
- **Block design.** Il sistema replica quello dei relatori, con stream a 64 bit:
  - Zynq MPSoC con il preset della board `kv260_som`;
  - AXI DMA `axi_dma_0`, solo MM2S, canale 0 del driver, a `0xA000_0000`;
  - AXI DMA `axi_dma_1`, solo S2MM, canale 1, a `0xA001_0000`;
  - SmartConnect per i dati (verso `S_AXI_HPC0_FPD`, 128 bit) e per il controllo (da `M_AXI_HPM0_FPD`);
  - registri dell'IP `lite` a `0xA002_0000`;
  - `pl_clk0` a 100 MHz.
- **Uscite per configurazione:**
  - `.bit`;
  - `.bit.bin` prodotto da bootgen, nello stesso formato byte-swapped del `aes256_dma.bin` dei relatori, da caricare con `fpgautil -b`;
  - `.xsa`;
  - `pl.dtsi` per `uniss_dma`, nel formato di `pl_vpa.dtsi`;
  - report post-route;
  - `summary.txt`.

**Modifiche**
- `*-Test/hash.h`, `hash.cpp`, `main.cpp` (tutte e tre le varianti):
  - macro `HDR_*` e `HASH_DIGEST_TLAST`;
  - `hash_absorb(..., bool ended)`: **[WAS]** `last = (nbeats == 0)` dentro la funzione → **[OPT]** lo decide il chiamante. Con `lite` il valore è identico a b03; con `ib` è il TLAST dell'header;
  - nuovo top `#ifdef HASH_INBAND`;
  - testbench con header e beat di stato, più un test `robust` in più per la versione `ib`.
- `tests/equivalence/`: `kat_sweep.c` e `run.sh` supportano `CTRL=ib`.
- `scripts/hls/`:
  - `common.tcl`: `CTRL`, `variant_dir`, `ip_name`, VLNV `unica.it:hls:hash_<v>_<ctrl>:1.0`;
  - `run_point.tcl`: `-cflags`, `config_export`, export dell'IP sempre attivo, tabella di confronto passo per passo con il `run_hls.tcl` dei relatori;
  - `run_cosim.tcl`: `CTRL`;
  - `run_b04.bat`;
  - `design.txt` = `b04`.
- `scripts/vivado/` (nuovo):
  - `build_bd.tcl`, con tabella di confronto con gli script Vivado dei relatori;
  - `ps_kv260_preset.tcl`, preset del PS preso dallo script AES 2023, usato solo senza board files;
  - `run_b04.bat`, `collect_vivado.tcl`.
- `scripts/`: `run_b04_all.bat`, `launch_b04.tcl` (avvio in background dal Tcl console di Vivado), `clean_env.bat`.
- `sw/kv260/`:
  - `hash_dma_test.c`: test di tutti i digest 0..256 contro `golden.txt` via `/dev/uniss_dma`, entrambe le versioni;
  - `load_cfg.sh`: carica una configurazione senza riavvio (rimozione di driver e overlay precedenti, `fpgautil -b`, overlay via configfs, `insmod`);
  - `test_all.sh`: le 6 configurazioni in sequenza, con log;
  - `build_driver.sh`: compila `axidma.ko` sulla scheda;
  - `README.md`: procedura su scheda.
- `results/board/b04/`: log della prova su scheda (`results_b04.txt`, `results_b04_summary.txt`).
- `.gitignore`: `results/vivado/**/hw/` (bitstream e `.xsa`, ~30 MB per configurazione, rigenerabili).

**Verifica**
- **g++ (header HLS):** KAT, `robust`, throughput ed equivalenza (771 / 514 / 257 vettori) in entrambe le versioni; ASan/UBSan puliti.
- **HLS, 6 punti @ 10 ns:** csim PASS e cosim PASS (KAT, `robust`, throughput), timing chiuso.
  - La cosim della versione `ib` (`ap_ctrl_none`) funziona come atteso con porte solo stream.
  - Le versioni `lite` b04 coincidono con b03: stessa csynth (LUT/FF stimati, latenza), stessi cicli di cosim (KAT 2275 / 4534 / 13109 sull'Hybrid) e stessa area post-route OOC. La modifica di `hash_absorb` non cambia l'RTL.
- **Vivado 2025.1.1:** 6 bitstream con timing chiuso a 100 MHz (WNS da +4.17 a +5.14 ns, WHS ≥ +0.010 ns). Board part `kv260_som:part0:1.4`, quindi è stato applicato il preset ufficiale.
- **`.bit.bin`:** nello stesso formato del `.bin` dei relatori (sync word `665599AA`, byte-swapped).
- **Overlay:** i 6 `pl.dtsi` compilano con `dtc -@`.
- **App di test (`sw/kv260/hash_dma_test.c`):** verificata sul PC contro il modello C dell'IP, con un driver `uniss_dma` simulato. Risultato: 771 / 514 / 257 digest corretti in tutte e 6 le configurazioni. Gli offset dei registri `lite` sono confermati dalla csynth: `0x10` `ap_return`, `0x18` `inlen`, `0x20` `mdlen`, `0x28` `mode`.
- **Su scheda (KV260, 2026-11-13):**
  - Ubuntu 22.04.5 LTS, kernel `5.15.0-1080-xilinx-zynqmp`; driver `uniss_dma` dei relatori compilato sulla scheda;
  - app di default `k26-starter-kits` scaricata con `xmutil unloadapp`;
  - `pl0_ref` = 99 999 999 Hz e attivo anche senza overlay, quindi il dtsi non deve impostare il clock;
  - per ogni configurazione il driver rileva i 2 canali (MM2S canale 0, S2MM canale 1, 64 bit);
  - le 6 configurazioni sono state caricate in sequenza senza riavvio (`test_all.sh`): **tutti i digest sono corretti**.

**Risultati IP** (`results/hls/b04/`, @ 10 ns; area e frequenza post-route Vivado OOC dell'IP da solo)

| Variante | Versione | LUT | FF | BRAM | f post-route [MHz] | Δ LUT / Δ FF vs `lite` |
|---|---|---:|---:|---:|---:|---|
| Hybrid | lite | 3665 | 3244 | 0 | 194.0 | — |
| | ib | 3423 | 3078 | 0 | 182.0 | −242 (−6.6%) / −166 (−5.1%) |
| SHA-3 | lite | 2527 | 2613 | 0 | 174.9 | — |
| | ib | 2434 | 2466 | 0 | 178.3 | −93 (−3.7%) / −147 (−5.6%) |
| Ascon | lite | 1103 | 1270 | 4 | 257.7 | — |
| | ib | 1033 | 1219 | 4 | 265.4 | −70 (−6.3%) / −51 (−4.0%) |

**Cicli per blocco** (cosim di throughput, c = (L(len1) − L(len0)) / k)

| Variante | SHA3-256 lite / ib | SHA3-512 lite / ib | Ascon lite / ib |
|---|---|---|---|
| Hybrid | 3293 / 3290 | 3269 / 3268 | 449 / 449 |
| SHA-3 | 3269 / 3266 | 3245 / 3244 | – |
| Ascon | – | – | 24 / 24 |

- **Latenze della versione `ib`.** Con `ap_ctrl_none` la cosim riporta la latenza di ogni transazione a partire dall'inizio della simulazione, non dal suo avvio. La seconda transazione vale quindi `max − min` del report, e il calcolo di c va fatto su questo valore.
  - Per questa ragione le colonne `cosim_*` di `summary.csv` sulle righe `-ib` non sono latenze per transazione.
  - L'header aggiunge 1 ciclo di latenza fissa (L(len0): 3284 contro 3283 sull'Hybrid); il costo per blocco è lo stesso a meno di ±3 cicli.

**Risultati di sistema** (`results/vivado/b04/summary.csv`: post-route nel block design completo, `pl_clk0` = 100 MHz)

| Variante | Versione | `hash_0` LUT / FF / BRAM | PL totale LUT / FF / BRAM | WNS [ns] |
|---|---|---|---|---:|
| Hybrid | lite | 3724 / 3218 / 0 | 8822 / 11660 / 3 | +5.109 |
| | ib | 3524 / 3052 / 0 | 8543 / 11427 / 3 | +4.464 |
| SHA-3 | lite | 2676 / 2587 / 0 | 7767 / 11029 / 3 | +4.171 |
| | ib | 2615 / 2439 / 0 | 7637 / 10814 / 3 | +5.144 |
| Ascon | lite | 1103 / 1275 / 2 | 6203 / 9717 / 5 | +5.130 |
| | ib | 1034 / 1224 / 2 | 6049 / 9599 / 5 | +5.092 |

Le BRAM sono in tile RAMB36. Nel sistema, le 2 RAMB36 di Ascon corrispondono alle "4 BRAM" (RAMB18) del report OOC.

**Risultati su scheda** (`results/board/b04/`, `hash_dma_test`, len = 0..256 byte per ogni algoritmo, `pl_clk0` = 100 MHz)

| Variante | Versione | Digest corretti | Tempo medio per messaggio [µs] |
|---|---|---:|---:|
| Hybrid | lite | 771 / 771 | 648.3 |
| | ib | 771 / 771 | 647.9 |
| SHA-3 | lite | 514 / 514 | 635.0 |
| | ib | 514 / 514 | 635.4 |
| Ascon | lite | 257 / 257 | 596.9 |
| | ib | 257 / 257 | 598.6 |

Il tempo per messaggio è un tempo di sistema, misurato lato utente intorno a `ip_hash()`. Comprende il reset dei DMA, le `ioctl` e le copie fisse da 65 535 byte del driver per ogni `WRITE_BUFFER` / `READ_BUFFER`, oltre al polling. Non misura il core e non va usato per il throughput: per quello restano validi i cicli per blocco della cosim.

**Osservazioni**
- **Costo di AXI4-Lite.** Togliere `s_axi_control` fa risparmiare 70–240 LUT e 50–170 FF sull'IP, più uno slave della SmartConnect di controllo (circa 80 LUT). Su Ascon il risparmio vale il 6% dei LUT dell'IP. I cicli per blocco non cambiano, quindi nella metrica throughput/area la versione `ib` migliora solo grazie all'area.
- **Peso dell'infrastruttura.** PS, 2 AXI DMA e 2 SmartConnect occupano circa 5100 LUT e 8400 FF, uguali per tutte le varianti. A livello di sistema l'IP vale dal 17% (Ascon) al 42% (Hybrid) dei LUT del PL. Il confronto Hybrid contro standalone resta quindi sull'area dell'IP (OOC o `hash_0`), non sul totale del PL.
- **Frequenza OOC.** Con lo stesso RTL la frequenza post-route OOC cambia rispetto a b03: SHA-3 lite passa da 200.0 a 174.9 MHz, Hybrid lite da 187.8 a 194.0 MHz. L'unica differenza è il nome dell'IP (VLNV), che cambia i nomi dei moduli e quindi il placement. Con un target di 10 ns la frequenza post-route OOC è solo indicativa (variabilità di P&R): per la Fmax serve la fase 2 del metodo (`config_export -vivado_clock`, LOG-010).
- **Clock su scheda.** Il bitstream è chiuso a 100 MHz. Il dtsi, come quelli dei relatori, non imposta `pl_clk0`: si usa il valore del boot firmware della Kria (vedi `sw/kv260/README.md`). Sulla scheda il valore è confermato: 99 999 999 Hz.
- **Versioni `lite` e `ib` su scheda.** Entrambe danno digest corretti con lo stesso driver. Nella versione `ib` basta il driver dei relatori; la versione `lite` richiede in più l'accesso ai registri via `/dev/mem`. Il tempo per messaggio delle due versioni differisce al massimo di 1.7 µs, cioè meno dello 0.3%.

**Note**
- I file `.bit`, `.bit.bin` e `.xsa` sono in `results/vivado/b04/<variante>[-ib]/hw/` e non sono versionati (`.gitignore`). Il `.bin` di `write_bitstream` non è byte-swapped e non va usato con `fpgautil`.
- Il partizionamento dello stato e le altre ottimizzazioni logiche (B-02, B-07, B-08) restano da fare. Con l'IP ora integrabile, ogni ottimizzazione si può provare anche su scheda.

---

## LOG-016 — Ricerca della Fmax per RTL e sweep del clock HLS

**Contesto.** È la seconda parte del metodo di LOG-010. La metrica è throughput/area, quindi per ogni RTL servono tre misure: la Fmax post-route, i cicli per blocco dalla cosim e l'area alla Fmax. Due fasi:
1. **Sweep del clock target HLS** sull'ibrido: cambia l'RTL, quindi cambiano cicli e area.
2. **Ricerca della Fmax in Vivado** su ogni RTL fissato (`config_export -vivado_clock`, senza rifare csynth).

Si lavora solo sulla versione `ib`; la versione `lite` si misura dopo, a configurazione fissata. I sorgenti restano quelli del design `b04`.

**Decisioni**
- **Fmax** = frequenza più alta con timing rispettato (WNS ≥ 0) in un probe OOC post-route. Ricerca a bisezione: passi da 25 MHz fino al primo probe fallito, poi risoluzione di 5 MHz, al massimo 12 probe nuovi per RTL.
- **Sweep T_HLS sull'ibrido:** 10, 8, 6.67, 5, 4, 3.33 ns. Per ogni RTL si eseguono le cosim di throughput (`sha3-256`, `sha3-512`, `ascon`, più le configurazioni di linearità `sha3-256v` e `sha3-512v`) e la ricerca della Fmax su tutti gli RTL, non su una selezione.
- **Criterio:** per ogni algoritmo, fronte di Pareto (TP, LUT); come criterio aggregato, la media geometrica dei TP/kLUT. T_10 è il riferimento, perché è l'RTL dei bitstream b04.
- **C_blk per la versione `ib`.** Con `ap_ctrl_none` la cosim misura le latenze dall'inizio della simulazione, quindi C_blk = (max − 2·min) / k. La formula ridà i valori di LOG-015 (3290 / 3268 / 449).
- **Standalone:** solo T_HLS = 10 ns, con la stessa ricerca della Fmax.

**Modifiche**
- `scripts/hls/fmax_search.tcl` (nuovo nel commit wip `2cbbf0e`, poi esteso): ricerca della Fmax su un RTL fissato, in modalità griglia o bisezione. Nel commit `218bba8`:
  - **[WAS]** risultati in `results/fmax/<D>/<V>/` → **[OPT]** una cartella per RTL, `T_<ns>/`, con log e file di avanzamento separati: più RTL della stessa variante possono girare in parallelo;
  - **ripresa** da `points.csv` (`RESUME=1`): i probe già fatti non vengono rifatti, e una notte interrotta riparte da dove si era fermata;
  - `MAX_RUNS` conta solo i probe nuovi; il calcolo del probe successivo è in `bisect_next`.
- `scripts/hls/run_point.tcl`: con `F_VIVADO`, componenti in `build/fmax/<D>/<V>/T_<ns>/F_<MHz>/` [OPT] (una cartella per RTL).
- `scripts/hls/tp_analysis.tcl` (nuovo): C_blk (`lite` o `ib`), controllo di linearità, TP, TP/kLUT, fronte di Pareto per algoritmo, media geometrica, classifica → `results/fmax/<D>/<V>/tp_sweep.{csv,txt}`. Legge `TP_CFG` da `main.cpp`, così lunghezze e rate restano allineati al testbench.
- `scripts/hls/run_fmax_night.bat` (nuovo): esecuzione non presidiata, riavviabile:
  - fase 1: punti HLS e cosim di throughput, in sequenza;
  - `collect.tcl`;
  - fase 2: ricerca della Fmax in due ondate da tre ricerche in parallelo;
  - `collect.tcl` e `tp_analysis.tcl`;
  - variabili `NIGHT_*` per variante, griglia e ondate; ogni `vitis-run` gira in un `cmd /v:off`.
- `scripts/hls/run_fmax.bat`, `run_fmax_point.bat`: intestazioni aggiornate ai nuovi percorsi.
- `results/fmax/b04/*-ib/` → `T_10/` (`git mv`), per allinearsi alla nuova struttura.
- Commit wip `2cbbf0e`: anche `scripts/vivado/template.tcl` e `README_template.md` (flusso Vivado generico, riusabile per altri IP) e `docs/reports/porting_flusso_vivado.md`.

**Verifica**
- `fmax_search.tcl` provato con `tclsh` e una finta `run_fmax_point`: la ripresa e la bisezione convergono alla Fmax fittizia, e un nuovo lancio su un RTL concluso non rifà probe.
- `tp_analysis.tcl` sui dati reali di T_10 coincide con il calcolo a mano.
- Esecuzione reale:
  - ibrido nella notte del 20/11: 6 RTL, circa 3 ore e 20 minuti, nessun passo fallito;
  - SHA-3 e Ascon standalone il 21/11.

**Risultati — sweep T_HLS sull'ibrido** (`results/fmax/b04/Hybrid-Test-ib/tp_sweep.txt`; ogni RTL alla propria Fmax)

| T_HLS [ns] | Fmax [MHz] | LUT | FF | C_blk SHA3-256 | C_blk SHA3-512 | C_blk Ascon | TP SHA3-256 [Mbps] | Media geom. TP/kLUT |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 10 | 310 | 3468 | 3078 | 3290 | 3268 | 448.9 | 102.5 | 18.11 |
| 8 | 310 | 3468 | 3078 | 3290 | 3268 | 448.9 | 102.5 | 18.11 |
| 6.67 | 310 | 3468 | 3078 | 3290 | 3268 | 448.9 | 102.5 | 18.11 |
| 5 | 315 | 3539 | 3082 | 3314 | 3292 | 448.9 | 103.4 | 17.94 |
| 4 | 315 | 3531 | 3283 | 3914 | 3892 | 448.9 | 87.6 | 16.09 |
| 3.33 | 340 | 3736 | 3950 | 4387 | 4357 | 509.9 | 84.3 | 14.58 |

**Risultati — Fmax a T_HLS = 10 ns** (versione `ib`, OOC post-route, area e CLB al probe di Fmax dal report di utilizzo *routed*)

| Variante | Fmax [MHz] (primo fallito) | LUT | FF | CLB | RAMB36 | C_blk | TP [Mbps] | TP/kLUT |
|---|---:|---:|---:|---:|---:|---|---|---|
| Hybrid | 310 (315) | 3468 | 3078 | 744 | 0 | 3290 / 448.9 | 102.5 / 44.2 | 29.6 / 12.7 |
| SHA-3 | 370 (375) | 2456 | 2466 | 511 | 0 | 3266 | 123.3 | 50.2 |
| Ascon | 390 (395) | 1036 | 1219 | 198 | 2 | 23.9 | 1044.1 | 1007.8 |

Per l'ibrido i valori sono SHA3-256 / Ascon. Su SHA3-512 l'ibrido fa 54.6 Mbps e lo standalone 65.7.

**Osservazioni**
- **Stringere T_HLS non conviene.** L'Fmax resta tra 310 e 340 MHz, mentre i cicli per blocco crescono (SHA3-256 da 3290 a 4387). Le stime di timing di Vitis HLS sono pessimistiche: l'RTL schedulato a 10 ns chiude a 310 MHz post-route. Per i prossimi design si tiene T_HLS = 10 ns e si esplora la frequenza in Vivado.
- **T_10, T_8 e T_6.67** danno risultati identici in tutto (cicli, Fmax, LUT, FF): molto probabilmente sono lo stesso RTL. Il confronto diretto dei Verilog è ⏳.
- **Area e vincolo.** Rispetto al probe a 250 MHz della prima griglia (commit `2cbbf0e`), l'ibrido alla Fmax usa 45 LUT in più (3468 contro 3423): un vincolo più stretto costa poca area.
- **Ibrido contro standalone.** L'ibrido ha una Fmax inferiore (310 MHz contro 370 e 390) e più area. Il percorso critico dei tre RTL non è ancora stato analizzato.
- **Linearità.** `sha3-256v` dà circa il 2 % di cicli in meno della configurazione principale, sia nell'ibrido (3224 contro 3290) sia nello SHA-3 standalone (3201 contro 3266); `sha3-512v` torna. Da chiarire prima di citare il TP assoluto di SHA3-256 ⏳.
- **Area equivalente** (formula 10 di Rubattu et al., `docs/reports/posizionamento_sota.md` §3): ibrido 5952 LUT6 eq., SHA-3 4088, Ascon 2736, di cui 1152 di memoria. In area equivalente l'ibrido è dominato dalle standalone in entrambe le modalità. Il riempimento delle CLB dei nostri RTL (58–65 %) è più basso di quello dei core RTL di riferimento (82–87 %).
- **Fmax del sistema.** Queste Fmax sono quelle dell'IP da solo (OOC). La Fmax del sistema sulla KV260, con PS, DMA e SmartConnect sullo stesso clock, è ancora da misurare (B-10); oggi i bitstream girano a 100 MHz.

**Note**
- `fmax.txt` è scritto da Windows con fine riga CRLF: negli script bash togliere `\r` (`tr -d '\r'`) prima di usare i valori in un percorso.
- `docs/reports/posizionamento_sota.md` e `stato_arte_fpga.xlsx` aggiornati: area equivalente (fogli *Area equivalente* e *Parametri vendor*) e valori b04 del nostro acceleratore.

---

## LOG-017 — B-13: core a un round per ciclo (FSM in un loop pipelinato)

**Contesto.** In b04 il limite era nei cicli per blocco, non nella frequenza: SHA3-256 3292 cicli, Ascon 449, contro i 24 del core Keccak high-speed e i 13 di ascon-verilog risintetizzati sulla xck26 (`docs/reports/posizionamento_sota.md`, K01 e K03). Le cause erano i round in loop rotolati e lo stato in una memoria a 2 porte. B-13 porta in HLS la struttura dei core RTL ad alte prestazioni: **un round combinatorio, il registro di stato e un buffer di rate**. La struttura è quella del core high-speed del Keccak team (*Keccak implementation overview* 3.2, §4.2): lì 1 round/ciclo è il punto migliore per throughput/area, e il buffer di I/O sovrappone il trasferimento del blocco successivo alla permutazione. Lavori recenti sull'unione di funzioni hash (SHARMONY, TCHES 2026, SHA-2 + SHA-3) condividono registri, costanti e controllo senza unificare il round. Qui si condivide anche il χ.

**Decisioni**
- **Architettura:** 1 round/ciclo per entrambi gli algoritmi (24 round Keccak, 12 Ascon); stato Ascon sulla riga y = 0 della matrice Keccak; **un solo χ**, con un mux 2:1 sulle 5 lane della riga 0 in ingresso al χ.
- **Stile di codifica:** l'intero sponge è **una FSM in un solo loop con `PIPELINE II=1`** (un'iterazione = un ciclo di clock), con una sola lettura di `in` e una sola scrittura di `out` per ciclo. La lettura è non bloccante (`read_nb`): una `read()` bloccante fermerebbe l'intero loop, round compresi, quando il DMA non ha dati. Il datapath è unico per costruzione (un solo call-site del round), quindi `INLINE off` e `ALLOCATION` non servono più. Niente DATAFLOW né costrutti speciali: pragma usate `INTERFACE`, `ARRAY_PARTITION complete`, `PIPELINE II=1`, `INLINE`, `UNROLL` (solo sull'init, fuori dal loop) e `LOOP_TRIPCOUNT`.
- **Quattro ottimizzazioni misurate una alla volta** (`B13_STEP`, cumulative, una etichetta di design per step):

  | Step | Etichetta | Ottimizzazione |
  |---|---|---|
  | S1 | `b13-s1` | 1 round/ciclo, χ condiviso, buffer di rate, padding a livello di word; caricamento → XOR (1 ciclo) → permutazione |
  | S2 | `b13-s2` | + overlap: il blocco successivo si carica durante la permutazione |
  | S3 | `b13-s3` | + stato iniziale di Ascon-Hash256 precalcolato: p12(IV ‖ 0) è una costante, sparisce la permutazione di init |
  | S4 | `b13-s4` | + XOR di absorb fuso nel round 0: niente ciclo di XOR per blocco |

- **Digest SHA-3:** i quattro di FIPS 202 (`mdlen` = 28 / 32 / 48 / 64): il buffer ha 18 word (rate di SHA3-224). Con un altro `mdlen` lo status vale 2; il protocollo dello stream resta lo stesso.
- **Metodo invariato rispetto a LOG-016:** T_HLS = 10 ns, Fmax cercata in Vivado (bisezione, 25 MHz poi 5 MHz), versione `ib`; la `lite` si misura a configurazione fissata (B-12).
- **Rimandato** (B-14): unroll a compile-time di più round per ciclo, compreso Ascon a 2 round/ciclo sulle righe 0 e 1 del χ in cascata.

**Modifiche**
- `Hybrid-Test/hash.cpp` — riscrittura del core, annotata [WAS]/[OPT]:
  - `round_keccak_ascon()` (nuova; [WAS] `keccakf_asconp12()`): un round di Keccak-f[1600] o di Ascon-p, combinatorio. ρ+π in forma statica (tabelle `PI_DST` / `RHO_ROT` derivate da `tiny_sha3` e controllate su FIPS 202): rotazioni costanti, quindi solo fili ([WAS] B-02, mai applicato). Il ramo Ascon calcola il layer lineare prima della S-box e sostituisce solo la riga 0 dell'ingresso del χ;
  - `hash_sponge()` (nuova; [WAS] `hash_init` / `hash_absorb` / `hash_squeeze`): FSM con le fasi `P_LOAD`, `P_XOR`, `P_PERM`, `P_SQZ`, `P_STAT`. `st[25]` e `buf[18]` sono array locali partizionati completamente, quindi registri; `hash_ctx_t` non esiste più;
  - padding a livello di word ([WAS] `st_xor_byte` con indice di byte variabile, cioè un decoder su 200 byte): la lane `pt >> 3` riceve il byte di pad, la lane `rw − 1` il bit 63 (SHA-3);
  - il blocco finale si riconosce dalla posizione del padding (`pt < 8·rw`), non dal numero di word: una word finale parziale può riempire il buffer. È l'unico errore trovato in verifica, dal KAT Ascon a 23 byte, e corretto prima di ogni run;
  - `hash_top` (`ib` e `lite`): interfacce, header e beat di status invariati.
- `Hybrid-Test/hash.h`: macro `B13_STEP` / `B13_OVERLAP` / `B13_ASCON_IV` / `B13_FUSED_XOR`, `HASH_BUF_W`, `HASH_MAX_OUT`, bit di status `HASH_ST_LEN` / `HASH_ST_PARAM`; prototipi nuovi al posto di `hash_ctx_t` e delle funzioni dello sponge.
- `Hybrid-Test/main.cpp` — configurazioni di throughput **a regime**. [WAS] `len0 = 0`: la differenza L(len1) − L(len0) conteneva anche il caricamento del primo blocco, che con l'overlap non si sovrappone a nulla (SHA3-256: 42 cicli in csim invece di 25). [OPT] entrambe le lunghezze partono da un blocco pieno, `TP_MAXLEN` = 512: SHA3-256 136 → 408 byte, SHA3-512 72 → 360, Ascon 8 → 264, configurazioni `v` con altre lunghezze. Per b04 e S1 il valore non cambia. Digest attesi da `hashlib` e dall'Ascon-Hash256 di riferimento (sotto).
- `scripts/hls/common.tcl`: etichetta `b13-s<N>` → `-DB13_STEP=<N>`, passato a sintesi, csim e cosim; `IP_VERSION` per generazione di design (1.0 per b04, 2.0 per `b13-*`).
- `scripts/hls/design.txt`: `b13-s4` durante il run ([WAS] `b04`), poi `b13-s2`, la configurazione scelta; anche il default di `B13_STEP` in `hash.h` è 2 ([WAS] 4), così la GUI di Vitis costruisce S2.
- `scripts/hls/fmax_search.tcl`, `run_fmax_point.bat`: l'etichetta del design arriva ai probe ([WAS] `run_fmax_point.bat` azzerava `DESIGN`); log e avanzamento in `logs/fmax/<DESIGN>/`, così più design girano in parallelo sulla stessa variante.
- `scripts/hls/tp_analysis.tcl` — **formula di C_blk per la versione `ib` corretta**. [WAS] C_blk = (max − 2·min)/k, con le latenze contate dall'inizio della simulazione. [OPT] La cosim conta la latenza della seconda transazione dall'arrivo dei suoi dati; lo scarto è la colonna *Interval*. Quindi C_blk = (max + interval − 2·min)/k. Inoltre `TP_CFG` si legge dalla copia del testbench salvata con i risultati del design (`results/hls/<D>/<V>/tb_main.cpp`), perché il testbench corrente può avere altre lunghezze.
- `scripts/hls/collect.tcl`: salva `tb_main.cpp` alla prima raccolta di un design, senza mai sovrascriverlo. Copie aggiunte a mano per b04 (testbench del commit `8f23e86`) e per `b13-s1…s4`.
- Nuovi: `scripts/hls/run_b13.bat` (flusso non presidiato dei quattro step, coda con al più `B13_JOBS` = 3 worker in parallelo, riavviabile), `scripts/hls/b13_worker.bat` (flusso completo di un design), `scripts/hls/b13_compare.tcl` (tabella `results/fmax/b13_compare_<V>.{txt,csv}`), `tests/b13_diff/` (test differenziale, sotto).
- Risultati: `results/hls/b13-s{1..4}/`, `results/fmax/b13-s{1..4}/`, `results/fmax/b13_compare_Hybrid-Test-ib.*`; `results/fmax/b04/*-ib/tp_sweep.*` ricalcolati con la formula corretta.

**Verifica**
- **Funzionale, senza Vitis** (`tests/b13_diff/run.sh`, g++ con versioni minime di `hls_stream.h` e `ap_axi_sdata.h`), per i quattro step e le due versioni:
  - KAT, golden e test di robustezza di `main.cpp` superati;
  - 7010 casi per build: SHA3-224/256/384/512 e Ascon-Hash256, lunghezze 0–700 byte, due messaggi. Riferimento indipendente dal codice C: `hashlib`, e un'Ascon-Hash256 scritta da SP 800-232 che si controlla sui KAT di `main.cpp` e riproduce `tests/equivalence/golden.txt` (pyascon);
  - stessi casi con bolle casuali del DMA (`read_nb` che fallisce con p = 0.4), due messaggi consecutivi sullo stesso stream, `mdlen` non supportato: tutto superato;
  - cicli per blocco a regime contati sulle iterazioni della FSM: S1 42 / 34 / 14, S2–S3 25 / 25 / 13, S4 24 / 24 / 12 (SHA3-256 / SHA3-512 / Ascon).
- **Vitis HLS e Vivado** (`run_b13.bat`, dal 26/11 18:25 al 27/11 13:42; il PC è rimasto sospeso dalle 19:43 alla mattina, i processi sono ripartiti al risveglio senza perdere dati):
  - csim superata nei quattro step; `fsm_loop` pipelinato con **II = 1**, profondità 3;
  - cosim KAT e le 5 cosim di throughput superate (digest corretti); con la formula corretta i cicli per blocco coincidono con la csim in tutte le configurazioni, `v` comprese;
  - ricerca della Fmax: in ogni probe l'RTL è identico a quello di T_10.

**Risultati** (`results/fmax/b13_compare_Hybrid-Test-ib.txt`; T_HLS = 10 ns, Vivado OOC post-route, ogni RTL alla propria Fmax; C_blk dalla cosim, a regime)

| Design | Fmax [MHz] (primo fallito) | LUT | FF | C_blk SHA3-256 / SHA3-512 / Ascon | TP [Mbps] SHA3-256 / SHA3-512 / Ascon | TP/kLUT SHA3-256 / SHA3-512 / Ascon | Media geom. TP/kLUT |
|---|---:|---:|---:|---|---|---|---:|
| b04 | 310 (315) | 3468 | 3078 | 3292 / 3268.7 / 449.0 | 102.5 / 54.6 / 44.2 | 29.5 / 15.8 / 12.7 | 18.1 |
| S1 | 305 (310) | 5438 | 3613 | 42 / 34 / 14 | 7901 / 5167 / 1394 | 1453 / 950 / 256 | 707.4 |
| **S2** | **310 (315)** | **5495** | **3614** | **25 / 25 / 13** | **13491 / 7142 / 1526** | **2455 / 1300 / 278** | **960.6** |
| S3 | 280 (285) | 5703 | 3620 | 25 / 25 / 13 | 12186 / 6451 / 1379 | 2137 / 1131 / 242 | 836.0 |
| S4 | 230 (235) | 7446 | 3625 | 24 / 24 / 12 | 10427 / 5520 / 1227 | 1400 / 741 / 165 | 555.1 |

Stime csynth (solo per il dataset di B-05, non da citare come area): circa 20 000 LUT stimate per S1–S3 e 22 757 per S4, contro le 5438–7446 post-route. La Fmax stimata è 183.7 MHz (S4: 160.0).

**Osservazioni**
- **S2 è la configurazione dell'ibrido.** Rispetto a b04: throughput SHA3-256 × 132 (102.5 → 13 491 Mbps), TP/kLUT × 83, media geometrica × 53, con il 58 % di LUT e il 17 % di FF in più. I FF (3614) sono in gran parte stato (1600 bit) e buffer (1152 bit).
- **Rispetto ai core RTL di riferimento sulla xck26:**
  - SHA3-256: 13.5 contro 18.2 Gbps di K03, e il 60 % del suo TP/kLUT (2455 contro 4097);
  - Ascon: 1.53 contro 2.69 Gbps di K01;
  - l'ibrido usa 5495 LUT, meno di K03 + K01 (5774), e copre entrambi gli algoritmi con interfaccia AXI-Stream e padding. K03 lascia il padding all'host: i perimetri vanno dichiarati nel confronto;
  - l'area equivalente (formula di Rubattu, calcolata dai CLB) non è ancora aggiornata nel documento SOTA.
- **S4 è scartato, ed è un risultato misurato.** Lo XOR fuso nel round 0 fa risparmiare il 4 % dei cicli (8 % su Ascon), ma costa il 26 % di Fmax e il 35 % di LUT. Il percorso critico parte dai confronti per lane del padding, passa per lo XOR e arriva nel round e nello stato (4.2 ns a 230 MHz).
- **S3 contro S2 non è ancora deciso.** S3 toglie 11 cicli di latenza a ogni messaggio Ascon (cosim `ascon`: L(8) da 85 a 74 cicli) e costa 208 LUT. I 30 MHz in meno però non vengono dalla parte modificata: il percorso che fallisce a 285 MHz va dal contatore dei beat (confronto a 32 bit, due CARRY8) al reset sincrono di `buf[4]`, e la stessa logica c'è anche in S2. Probabilmente è variabilità di implementazione, da quantificare con più run (B-18).
- **In S2 e S3 la Fmax è limitata dalla logica di controllo, non dal datapath.** I percorsi peggiori arrivano al registro del beat di uscita e al buffer, attraverso i contatori e i comparatori a 32 bit (`b`, `nbeats`). I percorsi del round hanno slack simile ma non peggiore. È il prossimo bersaglio (B-15), verso i 400 MHz di K03.
- **Le stime csynth sono pessimistiche di circa 3.6 volte sulle LUT** per questa logica larga (in b04 lo erano di 1.9 volte): HLS somma gli operatori a 64 bit senza considerare l'impacchettamento nelle LUT6.
- **B-11 è chiuso.** La discrepanza del 2 % tra `sha3-256` e `sha3-256v` in b04 dipendeva dalla formula di C_blk. Con la formula corretta le due configurazioni coincidono (3292 / 3292) e lo sweep di b04 non ha più avvisi di linearità; i valori di b04 cambiano di meno dello 0.1 %. Le tabelle di LOG-015 e LOG-016 restano come scritte: i valori corretti sono in `results/fmax/b04/*/tp_sweep.*`.
- **Il costo in area del buffer non è isolato:** S1 ha già il buffer. Per isolarlo serve una variante di S1 con lo XOR diretto nello stato, come in b04 (B-16).

**Note**
- Gli IP impacchettati da questo run hanno ancora la versione 1.0. La versione 2.0 si applica dal prossimo `export_design`: vanno reimpacchettati prima di usarli in Vivado.
- `fmax.txt` di `b13-s*`: l'etichetta "same RTL as the b04 IP" scritta da `fmax_search.tcl` era sbagliata per questi design. Corretti lo script (solo per b04) e i quattro file.
- `minutes` in `fmax.txt` di S1–S3 include la notte di sospensione del PC.
- La durata di un probe è circa 9–12 minuti (csynth 30 s, il resto Vivado OOC): il carico del flusso è per circa l'85 % nella ricerca della Fmax.

---

## LOG-018 — Ristrutturazione della repo, prima tranche: documenti di lavoro in radice

**Contesto.** Prima di scrivere i documenti dei risultati, la repo viene riordinata: i documenti di lavoro vivi stanno in radice, accanto a `README.md` e `LOGBOOK.md`. La tranche procede per passi, e un file si elimina solo quando il suo contenuto è già in un altro documento. Il lavoro è sul branch `b13-round-per-cycle`, dove continuano le ottimizzazioni (merge su `main` a ottimizzazioni concluse).

**Modifiche — passo 1**
- `docs/notes/TODO.txt` → `TODO.txt`; `docs/notes/arco_narrativo.txt` → `ARCO_NARRATIVO.txt`.
- `docs/reports/posizionamento_sota.md` → `POSIZIONAMENTO_SOTA.md`; `docs/reports/stato_arte_fpga.xlsx` → `STATO_ARTE_FPGA.xlsx`. Contenuto invariato: la riscrittura è una task a parte (`TODO.txt`, sezione 1).
- `docs/notes/Notes.txt` eliminato: motivazioni e pro/contro dell'ibrido sono già in `ARCO_NARRATIVO.txt` (commit `b41ea2b`). La cartella `docs/notes/` non esiste più.
- `README.md`: albero della repo aggiornato. `TODO.txt`: percorsi aggiornati e voci della ristrutturazione.

**Modifiche — passo 2**
- `paper/` diventa un **submodule** che punta al repo privato `ascon-sha3-hybrid-hls-papers`, con URL relativo in `.gitmodules` (`../ascon-sha3-hybrid-hls-papers.git`), così vale sia con HTTPS sia con SSH. Il contenuto è quello della vecchia `paper/` (sha3, ascon, crypto-agility, MYRTUS D3.1), copiato e verificato prima di togliere i file da questo repo.
- Motivo: i paper restano su git, ma un clone normale non li scarica (servono `git submodule update --init paper` e l'accesso al repo privato). Il repo della tesi è pubblico, mentre molti paper sono di editori (IEEE, Elsevier, Springer).
- `README.md` (albero e sezione *Materiale bibliografico*) e `TODO.txt` aggiornati.
- Scartato: Git LFS con `fetchexclude` nello stesso repo, perché i PDF sarebbero rimasti pubblici.
- La storia non è riscritta: i PDF committati prima di questo passo restano nella storia del repo.

**Modifiche — passo 3** (nel repo dei paper, poi puntatore del submodule)
- Aggiunti i paper di `Desktop/paper/` (lettura dello stato dell'arte, LOG-016/017). I doppioni esatti di file già presenti sono saltati dopo il confronto byte per byte (Rubattu et al.).
- Tre cartelle nuove: `hybrid/` (Kundi et al., Choudhary et al.), `hls/` (Homsirikamol e Gaj, HLS e OpenCL per SHA-3), `benchmarking/` (Gaj et al. 2012, Mohajerani et al. 2020 e 2023).
- I file con nomi illeggibili sono rinominati come `<PrimoAutore><Anno>_<tema>_<sede>.pdf` (es. `2012-368.pdf` → `Gaj2012_SHA3-finalists_ePrint-2012-368.pdf`), compresi `sha3/meco2015.pdf` (Ioannou et al.) e `sha3/s13389-023-00334-0.pdf` (Sideris et al.).
- RECO-ASCON: tenuta la versione pubblicata (Integration 2023), tolta la versione accettata (`-am`).
- `README.md` (albero e *Materiale bibliografico*) aggiornato.
- Identificati dalla prima pagina e rinominati: `crypto-agility/24636.pdf` → `NAS2017_Crypto-agility-interoperability-workshop.pdf` (National Academies, *Cryptographic Agility and Interoperability: Proceedings of a Workshop*, 2017) e `ascon/07-hardware-implementation-of-ascon.pdf` → `Kandi2023_Ascon-hardware-implementation.pdf` (Kandi et al., *Hardware Implementation of ASCON*). `Raphael2025_Ascon-IoT_Sensors.pdf` → `Raphael2025_ChaosFortress-vs-Ascon_Sensors.pdf`: il paper tratta ChaosFortress e lo confronta con Ascon.
- Ioannou et al. (MECO 2015) era presente due volte, come copia degli atti e come copia IEEE, con lo stesso testo: tenuta la copia IEEE.

**Modifiche — passo 4**
- Nuovo `OTTIMIZZAZIONI_LOGICHE.md` in radice: un solo documento, organizzato per intervento (baseline, B-01, B-03, B-04, B-13), con la descrizione della modifica e le prestazioni per variante, più le modifiche aperte (B-17, B-15, B-14). Solo dati di questo LOGBOOK e di `results/`; le pragma sono in `PRAGMA_REPORT.md`.
- `docs/optimizations/` eliminata: il contenuto dei tre file per variante è in `OTTIMIZZAZIONI_LOGICHE.md`, in questo LOGBOOK (LOG-006) e nei commenti `[EXPLORED]` del codice.
- Riferimenti aggiornati in `README.md`, `TODO.txt` e nella colonna *Riferimento* del backlog.

**Modifiche — passo 5**
- Nuovo `PRAGMA_REPORT.md` in radice: legenda delle pragma e delle loro interazioni, set iniziale e problemi trovati dall'analisi, pass pragma-only (LOG-003), pragma di interfaccia (B-03, B-04), esplorazioni scartate (E0…E12, stime csynth), `AUTO_PARTITION=off` (B-01), set di pragma del core B-13, pragma attuali per variante. Fonti: questo LOGBOOK, i report di `docs/reports/` (che restano come sorgenti) e i commenti `[WAS]` / `[OPT]` / `[EXPLORED]` del codice.
- `OTTIMIZZAZIONI_LOGICHE.md`: refusi corretti, "Modifiche aperte" rinumerata da §5 a §4. `ARCO_NARRATIVO.txt`: un refuso.
- Rimandi del backlog a `OTTIMIZZAZIONI_LOGICHE.md` aggiornati ai titoli delle sezioni (B-01, B-03, B-13, §4).

**Tranche conclusa.** Restano fuori da questa tranche: i report di `docs/reports/`, lasciati come sono.

**Integrazione in `main` (2026-12-04).** `b13-round-per-cycle` (B-13 e questa tranche) è integrato in `main`. B-13 rispetta la regola di LOG-012: cosim PASS e voce nel LOGBOOK (LOG-017). Il merge, inizialmente rimandato alla fine delle ottimizzazioni, è anticipato: le ottimizzazioni successive partono da branch dedicati (B-15: `b15-control-ascon2`). `main` non aveva commit propri rispetto a `b13-round-per-cycle`, quindi l'integrazione è un fast-forward.

**Note.** Le voci precedenti (LOG-005, LOG-006, LOG-016, LOG-017) e `docs/reports/riepilogo_LOG-017.md` citano i percorsi vecchi e restano come scritte.

## LOG-019 — Posizionamento SOTA riscritto ed Excel dello stato dell'arte aggiornato

**Contesto.** Prima task della sezione 1 di `TODO.txt`: presentare lo stato dell'arte e le metriche del nostro acceleratore in forma leggibile. Il `POSIZIONAMENTO_SOTA.md` precedente (LOG-016) era organizzato per gruppi di Pareto, con appendici, e riportava solo b04. Lavoro su `main`, dopo l'integrazione di B-13 (LOG-018).

**Decisioni**
- Formato `.md` nella repo, struttura per algoritmo (Ascon-Hash256, poi SHA3-256), pubblico: i relatori, circa 10 pagine.
- Nel testo solo i lavori del confronto diretto: architetture iterative con al più 1 round per ciclo, senza unrolling né pipelining; una sola edizione per benchmark ripetuto (GMU Round 2; Sideris et al. solo *JCEN* 2024); famiglia vicina alla xck26 (slice AMD solo 7-series, Intel da 28 nm, HLS da 7-series). Le risintesi sulla xck26 e il nostro acceleratore sono sempre riportati per intero; altri vendor e IP commerciali compaiono come contesto.
- Punti esclusi, dominati e fonti in attesa restano solo nell'Excel: non sono più appendici del documento.

**Modifiche**
- `POSIZIONAMENTO_SOTA.md` riscritto: §1 legenda e metodo (simboli, definizioni, criteri, risintesi sulla xck26); §2 Ascon-Hash256; §3 SHA3-256, con HLS e lavori in slice convertiti in LUT6 eq.; §4 ibrido contro coppia di core dedicati (b04 e B-13 S2) e ibridi in letteratura; §5 limiti e lavoro aperto; fonti citate, con la numerazione del foglio *Fonti*.
- `STATO_ARTE_FPGA.xlsx`:
  - sfondo per categoria del dato: nessuno = dichiarato dagli autori, giallo = calcolato da noi, grigio = non dichiarato, azzurro = conversione con la formula (10) di Rubattu et al., verde = misurato da noi sulla xck26. Tolti i font blu e le righe gialle; chiave dei colori nel foglio *Legenda e metodo*;
  - colonna *Confronto diretto* (✓) nei fogli *AMD – LUT*, *AMD – slice*, *Intel*, *HLS* e *Altre architetture*, al posto delle righe evidenziate;
  - foglio *xck26 (KV260)*: righe K09–K16, B-13 S1–S4 nelle due modalità (LUT, FF e CLB alla Fmax, *c* dalla cosim di LOG-017);
  - foglio *Area equivalente*: sezione B-13 in fondo; fronti di Pareto ricalcolati con le righe B-13. Nessun punto entra o esce dal fronte: cambia solo l'elenco dei dominanti di S20 e S50;
  - fonte [35] aggiornata.
- `TODO.txt`: voce della presentazione dei risultati chiusa.

**Verifica.** Ricalcolo completo con LibreOffice: nessun errore di formula, valori di b04 invariati (K07: 5952 LUT6 eq., 17.2 kbps/LUT6 eq.). Lo script dei fronti di Pareto, senza le righe B-13, riproduce i fronti già presenti nel foglio. I numeri del documento sono controllati contro l'Excel.

**Risultati — B-13 S2 sulla xck26 (post-route OOC, alla Fmax di 310 MHz)**

| Modo | LUT | CLB | LUT6 eq. | c | TP (Mbps) | TP/LUT (kbps) | TP/LUT6 eq. (kbps) |
|---|---|---|---|---|---|---|---|
| SHA3-256 | 5495 | 969 | 7752 | 25 | 13491.2 | 2455.2 | 1740.4 |
| Ascon-Hash256 | 5495 | 969 | 7752 | 13 | 1526.2 | 277.7 | 196.9 |

- Contro la coppia ascon-verilog + Keccak team (K01 + K03): −4.8 % LUT ma +14.4 % LUT6 eq.; TP al 74 % (SHA3-256) e al 57 % (Ascon) dei core dedicati. Il netlist HLS riempie le CLB al 70.9 %, la coppia RTL all'85.2 %.
- In LUT6 eq. S2 è dominato, in modo SHA3-256, da K03 e dai core 1 r/c in slice di Sideris et al. (distacco in TP/LUT6 eq. di 2.6–3.0 volte); in modo Ascon da K01 e K02.
- CLB degli altri step alla rispettiva Fmax: S1 962, S3 993, S4 1217.

**Note.** Le CLB non sono nei report raccolti in `results/fmax/b13-s*/` (`export_impl.rpt` riporta LUT, FF, DSP, BRAM, URAM e SRL): vengono da `hash_top_export.rpt` del build locale, non versionato, e coincidono con `bd_0_wrapper_utilization_placed.rpt` di `impl_1`. Il documento precedente resta nella storia di git.

---

## LOG-020 — B-15: controllo a larghezza minima, Ascon a 2 round/ciclo, buffer a indici (B-15b)

**Contesto.** In S2 (LOG-017) i percorsi peggiori passavano per la logica di controllo: contatori e comparatori a 32 bit (`b`, `nbeats`), registro del beat di uscita, reset del buffer. B-15 restringe quel controllo. Nello stesso run si misura l'opzione rimandata in LOG-017 (B-14) di Ascon a 2 round/ciclo, con il secondo round sulla riga 1 del χ in cascata alla riga 0: dimezza i cicli della permutazione Ascon senza aggiungere un χ.

**Decisioni**
- **B-15:** quattro modifiche al solo controllo di S2, introdotte insieme. Stato, buffer, round e pragma restano quelli di LOG-017.
  1. tipi `ap_uint` a larghezza esatta al posto degli `int` a 32 bit: fase 3 bit, round 5, word di rate 5, word di digest 4, beat 30;
  2. buffer gestito con maschere di lane: `wpos` (one-hot, abilitazione di scrittura), `wmask` (termometro, maschera dei dati), `pmask` / `pb` (posizione del padding), flag `full`;
  3. contatore dei beat alla rovescia, con `last_beat` e `msg_end` calcolati un beat prima; lo status viene da due flag che restano alzati (`early`, `late`) al posto del contatore `bt`;
  4. beat di uscita da un registro (`ob`, `ov`) scritto con `write_nb`, più la fase `P_FLUSH`: il loop non si ferma quando lo stream di uscita non è pronto.
- **Ascon a 2 round/ciclo** (`ASCON_RPC = 2`): p12 in 6 cicli. I layer lineari di Ascon sono estratti in `ascon_pre()` / `ascon_post()` (inline), così la catena dei due round si legge nel codice.
- **Due design nello stesso run**, per separare l'effetto delle due modifiche: `b15` (S2 + B-15) e `b15-a2` (`b15` + Ascon a 2 round/ciclo).
- **B-15b**, dopo l'analisi dei report di `b15`: buffer di nuovo a indici, ma su 5 bit (`w`, `pw`; scrittura `buf[w] = dw`, maschera `k < w`, padding `k == pw`); il resto di B-15 invariato. Design `b15b`.

**Modifiche**
- `Hybrid-Test/hash.cpp`, annotato [WAS]/[OPT]:
  - `round_keccak_ascon()`: indice di round `ap_uint<5>`; `ascon_pre()` / `ascon_post()`; con `ASCON_RPC == 2` il secondo round Ascon entra nel χ dalla riga 1 (`b[5..9]`) ed esce da `y[5..9]`. Al posto di `&b[5]` copie esplicite: niente puntatori dentro array partizionati;
  - `hash_sponge()`: registri di controllo di B-15, fase `P_FLUSH` (`P_DONE` = 6), shift variabili con cast `(int)` espliciti; `B15_BUF_IDX` per B-15b.
- `Hybrid-Test/hash.h`: `#include "ap_int.h"`; macro `ASCON_RPC` (1 o 2) e `B15_BUF_IDX` (0 o 1), con `#error` sui valori non ammessi; prototipi con `ap_uint<5>`.
- `scripts/hls/common.tcl`: etichette `b15` (`-DB13_STEP=2 -DASCON_RPC=1 -DB15_BUF_IDX=0`), `b15-a2` (`-DASCON_RPC=2`), `b15b` (`-DB15_BUF_IDX=1`); `IP_VERSION` 3.0 per `b15*`. Le etichette `b13-s*` ora compilano con il controllo di B-15: i risultati di LOG-017 vengono dal commit `cd17a9c` (tag `log017-b13`).
- `scripts/hls/design.txt`: `b15` ([WAS] `b13-s2`).
- `scripts/hls/fmax_search.tcl`, `b13_worker.bat`, `run_b13.bat` — **ricerca della Fmax "dall'alto"**. [WAS] prima sonda alla frequenza raggiunta a 10 ns; se la prima sonda falliva, punto medio verso 100 MHz (da 340 MHz sarebbe stato 220). [OPT] prima sonda vicina alla Fmax attesa (`F_START`), poi +`STEP_UP` finché le sonde passano e −`STEP_DOWN` finché falliscono, quindi bisezione a 5 MHz. Si attiva con `B13_F_START` / `B13_FSTEP`; senza, il comportamento è quello di LOG-016 e LOG-017.
- `scripts/hls/collect.tcl`: `regsub --` in `col_tb_snapshot`. Senza `--` Tcl leggeva il pattern `-(ib|lite)$` come un'opzione e la raccolta si fermava prima di `summary.csv`: il primo run di `b15` si è interrotto prima della ricerca della Fmax.
- `scripts/hls/b13_compare.tcl`, `run_b13.bat`: tag della tabella (`B13_TAG` → `results/fmax/<tag>_compare_<V>.*`) e lista dei design da confrontare (`B13_CMP`); descrizioni e C_blk attesi per `b15*`.
- Nuovi: `scripts/hls/run_b15.bat` (`b15` e `b15-a2` in parallelo), `scripts/hls/run_b15b.bat` (`b15b`, Fmax da 340 MHz a passi di 20), `tests/b13_diff/shim/ap_int.h` (versione minima di `ap_uint<W ≤ 64>`).
- `tests/b13_diff/`: 32 build (step 1–4 × `ASCON_RPC` 1/2 × `B15_BUF_IDX` 0/1 × `ib` / `lite`); oltre alle bolle in ingresso, contropressione casuale in uscita (`write_nb` che fallisce con p = 0.4).
- Risultati: `results/hls/b15*/`, `results/fmax/b15*/`, `results/fmax/b15_compare_Hybrid-Test-ib.*`, `results/fmax/b15b_compare_Hybrid-Test-ib.*` (quest'ultima con tutti i design).

**Verifica**
- **Funzionale, senza Vitis** (`tests/b13_diff/run.sh`): le 32 build superano KAT, golden e i 7010 casi, anche con bolle in ingresso e contropressione in uscita, due messaggi consecutivi e `mdlen` non supportato. Cicli per blocco a regime: `b15` e `b15b` 25 / 25 / 13 (come S2), `b15-a2` 25 / 25 / 7.
- **Vitis HLS e Vivado** (`run_b15.bat` 04/12 10:48–13:25, con un'interruzione dalle 11:07 alle 11:21 per l'errore di `collect.tcl`; `run_b15b.bat` 14:08–15:31):
  - csim superata con gli header reali di Vitis (`ap_int.h` era stato provato solo con la versione minima); `fsm_loop` pipelinato con **II = 1**, profondità 2 ([WAS] 3 in B-13);
  - cosim KAT e le 5 cosim di throughput superate; i cicli per blocco coincidono con la csim. La latenza di un messaggio in cosim è invariata rispetto a S2 (`b15` e `b15b`: Ascon da 8 byte 85 cicli, SHA3-256 da 136 byte 78; `b15-a2`: Ascon da 8 byte 49);
  - ricerca della Fmax: in ogni sonda l'RTL è identico a quello di T_10.

**Risultati** (`results/fmax/b15b_compare_Hybrid-Test-ib.txt`; T_HLS = 10 ns, Vivado OOC post-route, ogni RTL alla propria Fmax; C_blk dalla cosim, a regime)

| Design | Fmax [MHz] (primo fallito) | LUT | FF | C_blk SHA3-256 / SHA3-512 / Ascon | TP [Mbps] SHA3-256 / SHA3-512 / Ascon | TP/kLUT SHA3-256 / SHA3-512 / Ascon | Media geom. TP/kLUT |
|---|---:|---:|---:|---|---|---|---:|
| S2 (`b13-s2`, LOG-017) | 310 (315) | 5495 | 3614 | 25 / 25 / 13 | 13491 / 7142 / 1526 | 2455 / 1300 / 278 | **960.6** |
| `b15` | 340 (345) | 6585 | 3471 | 25 / 25 / 13 | 14797 / 7834 / 1674 | 2247 / 1190 / 254 | 879.1 |
| `b15-a2` | 240 (245) | 7577 | 3478 | 25 / 25 / 7 | 10445 / 5530 / 2194 | 1378 / 730 / 290 | 662.9 |
| `b15b` | **340 (345)** | 6429 | 3424 | 25 / 25 / 13 | **14797 / 7834 / 1674** | 2302 / 1218 / 260 | 900.5 |

Primitive Vivado a 10 ns (stesso vincolo per i tre design; `b15-a2` a 10 ns: 7128 LUT, 3463 FF, 1253 CLB):

| Design | LUT6 | LUT5 | LUT4 | LUT3 | LUT2 | LUT1 | MUXF7 | CARRY8 | LUT | FF | CLB |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| S2 | 3149 | 1287 | 488 | 249 | 756 | 40 | 370 | 100 | 5458 | 3613 | 1019 |
| `b15` | 4511 | 1362 | 642 | 92 | 102 | 7 | 598 | 10 | 6488 | 3471 | 1128 |
| `b15b` | 4429 | 1291 | 611 | 150 | 76 | 7 | 598 | 10 | 6326 | 3418 | 1085 |

Stime csynth (non da citare come area): 20 962 LUT (`b15`), 22 469 (`b15-a2`), 18 755 (`b15b`), contro 20 011 di S2; Fmax stimata 151.6 / 151.6 / 174.6 MHz.

**Osservazioni**
- **B-15 toglie il controllo dal percorso critico.** A 340 MHz i 5 percorsi peggiori di `b15` collegano registri dati a 64 bit (`x1`, `x3`, `x4`, `st_2`, `ob_data_1`, nomi assegnati da HLS) con 6 livelli di LUT (2.85–2.91 ns, circa il 73 % in routing); l'ultimo LUT è il mux di inizializzazione del loop, presente su ogni bit dello stato. Nessun contatore o comparatore. In S2 a 310 MHz gli stessi percorsi avevano 7 livelli (3.21 ns). Risultato: +30 MHz (+9.7 %) e throughput +9.7 % su tutti gli algoritmi, con 143 FF in meno. Il guadagno non è attribuibile a una singola delle quattro modifiche, introdotte insieme.
- **Ma costa area:** +1090 LUT alla Fmax (+19.8 %), quindi TP/kLUT −8.5 %. Nelle primitive i comparatori sono spariti (CARRY8 −90, LUT2 + LUT3 −811), ma LUT6 (+1362) e MUXF7 (+228) sono cresciuti.
- **B-15b smentisce la prima diagnosi.** Dalle tabelle di csynth i LUT in più sembravano venire dalla scrittura condizionale nel buffer (`if (wpos[k]) buf[k] = dw`: 18 select e 36 mux a 64 bit). Con la scrittura per indice csynth stima 2207 LUT in meno, Vivado ne toglie 162 a 10 ns (156 alla Fmax): quel mux Vivado lo aveva già assorbito nelle abilitazioni dei registri. **Le tabelle di csynth non servono a localizzare l'area post-route.**
- **Causa probabile, dal Verilog generato (non verificata).** In S2 la lane del blocco da assorbire legge direttamente i registri del buffer, con il confronto `k < w` registrato: il blocco si calcola nel secondo stadio della pipeline. In `b15b` il confronto è combinatorio e il buffer passa per un inoltro (`ap_sig_allocacmp_buf_*`, 18 mux 2:1 a 64 bit) che porta nel blocco la word scritta dall'iterazione precedente: il blocco si calcola nel primo stadio, il buffer si scrive nel secondo. In `b15` lo stesso inoltro c'è in un'altra forma. 18 × 64 = 1152 bit di mux, lo stesso ordine di grandezza dei LUT in più; anche la profondità del loop (2 invece di 3) indica uno scheduling diverso. Ipotesi: il controllo più veloce ha anticipato il calcolo del blocco. Toglierlo richiederebbe un vincolo nella FSM e una pragma `DEPENDENCE` (B-15c, proposta e non fatta: complessità non giustificata dal guadagno atteso).
- **Ascon a 2 round/ciclo non conviene nell'ibrido.** Ascon passa da 13 a 7 cicli per blocco (throughput Ascon +31 % rispetto a `b15`, miglior TP/kLUT Ascon dei tre: 290), ma la Fmax scende a 240 MHz (−29 %) per tutti gli algoritmi e servono 992 LUT in più. I percorsi peggiori hanno 7–8 livelli (4.0–4.1 ns) e finiscono nelle lane della riga 0. Alcuni partono da lane che Ascon non usa (`st_11`, `st_13`): sono percorsi misti, dati Keccak attraverso la catena Ascon, impossibili in esercizio ma contati dall'analisi statica perché il modo è un segnale a runtime. Il percorso solo Ascon (`x3` → riga 0, 7 livelli, 4.13 ns) è però lungo uguale: dichiarare falsi i percorsi misti non aiuterebbe. Il dato resta utile per una standalone Ascon (B-17), dove il percorso Keccak non c'è.
- **Variabilità di Vivado (B-18).** `b15b` fallisce a 360 MHz per 7 ps (359 MHz raggiunti); `b15-a2` passa a 240 MHz (4.137 ns), fallisce a 245 (−0.232 ns) e a 250 con WNS −1.403 ns, un esito anomalo rispetto ai vicini. Le Fmax vanno lette con un'incertezza dell'ordine di 5–10 MHz.
- **Ricerca della Fmax dall'alto:** `b15b` ha richiesto 4 sonde in 70 minuti (340 passa; 360, 350, 345 falliscono), contro 10 sonde in 124 minuti per `b15`.
- **Rispetto ai core RTL di riferimento** (`b15b`): SHA3-256 14.8 contro 18.2 Gbps di K03 (81 %), TP/kLUT 2302 contro 4097 (56 %); Ascon 1.67 contro 2.69 Gbps di K01.
- **Configurazione.** S2 resta la migliore in throughput/area (960.6); `b15b` la migliore in throughput assoluto (+9.7 % con +17 % di LUT). La scelta è rimandata alla revisione (B-19).

**Decisione (2026-12-04): ci si ferma con le ottimizzazioni del controllo.** Il sorgente di `hash_sponge()` contiene ora più varianti selezionate da macro (`B13_STEP`, `ASCON_RPC`, `B15_BUF_IDX`) e alcune scelte di B-15 non hanno pagato; inseguire il resto (B-15c) aggiungerebbe complessità per un guadagno incerto. Prossimo passo (B-19): revisione indipendente del design rispetto alla baseline (errori, antipattern HLS, ottimizzazioni da tenere), poi una versione a percorso unico con una guida al codice. Le varianti restano recuperabili dai tag `log017-b13` e `log020-b15`.

**Note**
- I tre design `b15*` hanno lo stesso VLNV (versione 3.0): un block design ne deve usare uno solo.
- I log restano in `logs/b13/<design>/`: gli script di B-13 sono riusati.
- I commenti di `hash.h` e `hash.cpp` su B-15b sono stati corretti dopo la misura: la prima versione attribuiva i LUT in più alla scrittura nel buffer.

---

## Backlog

Attività pianificate, in ordine di priorità. Quando un'attività parte, riceve un `LOG-NNN`.

| ID | Attività | Varianti | Riferimento | Stato |
|---|---|---|---|---|
| B-01 | **Rimuovere la `union` su `st`** (LOG-013): stato solo `uint64_t q[25]` (Ascon: `q[5]`), viste a byte ricostruite con shift/mask. Sblocca `ARRAY_PARTITION` sullo stato e II=1 nei loop limitati dalle porte | tutte | `OTTIMIZZAZIONI_LOGICHE.md`, B-01 | fatto (branch `b01-remove-union`) |
| B-02 | Rompere la dipendenza seriale in `rho_pi()` | Hybrid, SHA-3 | `OTTIMIZZAZIONI_LOGICHE.md`, B-13 e §4 | Hybrid: assorbito da B-13 (ρ+π statico, LOG-017); SHA-3: con la standalone B-13 (B-17) |
| B-03 | **Wrapper AXI4-Stream** (LOG-014: fatto nelle tre varianti; scelto AXI4-Lite + `inlen`/TLAST) (`hls::stream` + `ap_axiu`, TLAST sull'ultimo beat) per l'integrazione con AXI DMA. Da decidere: controllo via AXI-Lite oppure header in-band + `ap_ctrl_none` (32 bit, compatibile con il driver `uniss_dma` di [mdc-suite/AXI-based-driver-applications](https://github.com/mdc-suite/AXI-based-driver-applications)). Bozza AXI-Lite a 8 bit già verificata in C (KAT + TLAST) | Hybrid → poi tutte | `OTTIMIZZAZIONI_LOGICHE.md`, B-03 | fatto (branch `b03-axi-stream`) |
| B-04 | Block design Vivado: Zynq MPSoC + AXI DMA + IP, bitstream/`.xsa`, applicazione di test sulla KV260 (LOG-015: bitstream delle 6 configurazioni `lite` / `ib`; prova su scheda superata in tutte e 6, tutti i digest corretti) | tutte | `scripts/vivado/`, `sw/kv260/` | fatto (branch `b04-vivado`) |
| B-05 | Dataset di tesi: area stimata vs reale, II di sintesi vs II osservato in cosim, throughput/area per algoritmo (LOG-016: TP/area alla Fmax per le tre varianti `ib`) | tutte | — | in corso |
| B-06 | Pulizia: rimuovere `keccakf_rndc` non usato in `keccakf_asconp12()` (Hybrid) e le variabili inutilizzate (`i`, `j`) | Hybrid | LOG-001 | superato da B-13 (LOG-017): `keccakf_asconp12()` non esiste più, il core è `round_keccak_ascon()` |
| B-07 | Ottimizzazioni Ascon minori: ~~azzerare solo 5 word in `hash_init`~~ (fatto in B-01), ~~absorb a granularità di word~~ (fatto in B-03: un beat a 64 bit è una word di rate) | Ascon | `OTTIMIZZAZIONI_LOGICHE.md`, B-01 e B-03 | fatto (LOG-013, LOG-014) |
| B-08 | Rivalutare `PIPELINE II=1` su `rounds_loop`: in SHA-3 E5 ≈17× throughput/area a ≈2.8× LUT. Ha senso se la metrica è throughput/area e non area pura; da misurare dopo B-01 | SHA-3, Hybrid | LOG-006 | Hybrid: assorbito da B-13 (un round per ciclo, LOG-017); SHA-3: B-17 |
| B-09 | Partizionamento esplicito dello stato (`ARRAY_PARTITION`), sbloccato da B-01 (`AUTO_PARTITION=off` di default, LOG-013). È l'intervento con più impatto sui cicli per blocco | Hybrid → poi tutte | LOG-013, LOG-016 | Hybrid: assorbito da B-13 (stato in registri, LOG-017); standalone: B-17 |
| B-10 | Fmax del sistema sulla KV260 (block design con PS, AXI DMA e SmartConnect): sweep di `pl_clk0` con `build_bd.tcl` (`PL_MHZ`), uscite separate per frequenza, frequenza reale di `pl_clk0` e blocco del percorso critico; bitstream e prova su scheda alla frequenza trovata | Hybrid (poi tutte) | LOG-015, LOG-016 | da fare |
| B-11 | Chiarire lo scarto del 2 % tra `sha3-256` e `sha3-256v` nella cosim di throughput | Hybrid, SHA-3 | LOG-016, LOG-017 | fatto: era la formula di C_blk della versione `ib` (LOG-017) |
| B-12 | Fmax e TP/area della versione `lite`, a configurazione fissata | tutte | LOG-016 | da fare |
| B-13 | **Core a un round per ciclo**: FSM in un loop `PIPELINE II=1`, χ condiviso, buffer di rate con overlap; quattro step misurati uno alla volta (LOG-017). Configurazione scelta: S2 | Hybrid | LOG-017 | fatto (branch `b13-round-per-cycle`, integrato in `main` il 2026-12-04) |
| B-14 | Opzioni architetturali rimandate: unroll a compile-time di più round per ciclo (`UNROLL_K` / `UNROLL_A`), compreso Ascon a 2 round/ciclo sulle righe 0 e 1 del χ in cascata | Hybrid → poi tutte | LOG-017, LOG-020 | Ascon 2 round/ciclo misurato (`b15-a2`, LOG-020): scartato per l'ibrido (Fmax −29 %), da riconsiderare nella standalone Ascon (B-17); più round Keccak per ciclo: da valutare |
| B-15 | Fmax dell'ibrido B-13: percorsi critici nel controllo (contatori e comparatori a 32 bit di `b` / `nbeats`, registro del beat di uscita, reset del buffer). Contatori più stretti, flag precalcolati, registro di uscita | Hybrid → poi tutte | LOG-017, LOG-020 | fatto (LOG-020, branch `b15-control-ascon2`): +30 MHz, +17–20 % di LUT; B-15b misurato, B-15c non fatto; si prosegue con B-19 |
| B-16 | Costo in area del buffer di rate: variante di S1 con XOR diretto nello stato, senza buffer | Hybrid | LOG-017 | da valutare |
| B-17 | Standalone SHA-3 e Ascon con l'architettura B-13 (stessi step, senza S4) e confronto ibrido / standalone stessa architettura / core RTL di riferimento | SHA-3, Ascon | LOG-017 | da fare |
| B-18 | Variabilità di implementazione Vivado: più run (strategie o seed) sugli RTL S2 e S3, prima di attribuire a S3 la perdita di Fmax (LOG-020: fallimenti per pochi ps ed esiti non monotoni in `b15b` e `b15-a2`) | Hybrid | LOG-017, LOG-020 | da fare |
| B-19 | **Revisione indipendente e versione pulita dell'ibrido**: analisi del design rispetto alla baseline (errori funzionali e di protocollo, antipattern HLS, commenti superati, ottimizzazioni da tenere / semplificare / togliere), poi `hash_sponge()` a percorso unico senza le macro di variante e una guida al codice (registri, larghezze, fasi, pragma); un run finale per i numeri di tesi | Hybrid → poi B-17 | LOG-020 | da fare |
| B-20 | Ricerca della Fmax con due sonde in parallelo (circa 3.5 GB di RAM per sonda) | tutte | LOG-020 | da valutare |
| — | Dopo ogni modifica logica che cambia l'IP: incrementare `ip.version` nel package | tutte | — | regola |
