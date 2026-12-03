# Posizionamento rispetto allo stato dell'arte

Acceleratori hardware su FPGA (AMD, Intel, Lattice, Microchip) per **Ascon-Hash256** (NIST SP 800-232) e **SHA3-256** (FIPS 202).

> **Stato del documento:** bozza aggiornata al 26/11/2026, allineata a `stato_arte_fpga.xlsx` (stessa cartella), che contiene tutti i valori, le formule e i commenti di cella. Rispetto alla versione del 30/10: confronto in area equivalente con la formula (10) di [40] e parametri dei vendor (§3, fogli *Area equivalente* e *Parametri vendor*); nostro acceleratore aggiornato al design b04 con Fmax post-route (§2.6). Le voci ⏳ sono in attesa di dati (fonti non ancora lette, verifiche indicate nelle note).

**Legenda**
- **ID** identificativo della riga in `stato_arte_fpga.xlsx`.
- `*` valore **ricalcolato** da noi (TP = r · f / c, Fmax = 1000 / T, area da percentuale), non dichiarato dagli autori.
- † dato da usare **con cautela**; il motivo è nelle note sotto la tabella.
- n.d. dato **non dichiarato** dalla fonte.
- ⏳ dato **da aggiornare**.
- `r/c` round per ciclo; *c* cicli per blocco; TP throughput su messaggi lunghi.
- **eq.** grandezza **equivalente** calcolata con la formula (10) di [40] o con la sua inversa (§3): area eq., LUT6 eq., LUT4 eq., ALUT eq.
- (1), (2), (3) criteri di confronto diretto (§5) non soddisfatti, nelle tabelle dell'Appendice B.

---

## 1. Definizioni

- **AEAD** (Authenticated Encryption with Associated Data): cifratura autenticata, cioè cifratura più un tag di integrità. Molti core Ascon implementano AEAD e hash insieme, e la loro area include logica che un core solo hash non ha.
- **Rate *r*:** bit di messaggio assorbiti per blocco: 64 per Ascon-Hash, 1088 per SHA3-256.
- **Cicli per blocco *c*:** cicli di clock tra l'assorbimento di due blocchi consecutivi dello stesso messaggio, a regime. Per i design multi-messaggio si usa il *c* del messaggio singolo.
- **Throughput su messaggi lunghi (TP):** TP = r · f / c, con *f* = Fmax. È la definizione dei benchmark GMU. Se *f* o *c* non sono dichiarati si usa il TP dichiarato dagli autori.
- **Unità d'area:**
  - **LUT**: LUT a 6 ingressi AMD.
  - **slice (AMD)**: 4 LUT6 e 8 FF su 7-series. Su UltraScale+ il CLB contiene una sola slice da 8 LUT6 e 16 FF.
  - **ALM** (Intel Cyclone V, Arria, Stratix): blocco logico con LUT frazionabile e registri. **ALUT** è la metà di un ALM (Stratix III).
  - **LE** (Intel Cyclone II–IV, Cyclone 10 LP, MAX 10): LUT a 4 ingressi più un registro.
  - **LUT4**: LUT a 4 ingressi (Lattice ECP5, Microchip PolarFire).
- **TP/area:** TP diviso per l'area nell'unità dichiarata, in kbps/unità; sempre calcolato da noi. In §2 è confrontabile solo all'interno della stessa famiglia e della stessa unità, e i blocchi di memoria (BRAM, M20K) non entrano nell'area: dove un lavoro li usa è indicato nelle note.
- **Area equivalente (area eq.):** area nell'unità della famiglia, con la memoria a blocchi convertita in LUT-RAM equivalente: area eq. = s + b_mem / (2^in · lut_s), formula (10) di [40]. *lut_s* è il numero di LUT per unità d'area e *in* il numero di ingressi del LUT, entrambi dai documenti dei vendor (Tabella 10).
- **LUT equivalenti (LUT eq.):** formula inversa, LUT eq. = area eq. · lut_s. Si indicano come LUT6 eq., LUT4 eq. o ALUT eq. secondo il tipo di LUT della famiglia; è un limite superiore dei LUT effettivi, perché assume unità piene (§3.1).
- **Latenza:** cicli necessari per elaborare un intero messaggio di lunghezza data.
- **Fmax:** massima frequenza di clock alla quale il design rispetta i vincoli di timing. Se un lavoro dichiara un periodo o un ritardo T, Fmax = 1000 / T. Nelle nostre risintesi è il massimo di 1000 / (T − WNS) su una serie di periodi di clock T, dove WNS è lo slack peggiore del percorso critico.
- **Post-route:** valori ottenuti dopo place and route, cioè i più affidabili.
- **Out-of-context (OOC):** implementazione del core senza assegnare i pin di I/O.

---

## 2. Risultati

Una sezione per vendor e unità d'area, come i fogli di `stato_arte_fpga.xlsx`, con l'area nell'unità dichiarata dagli autori. Nel testo compaiono solo i punti del fronte di Pareto scelti per il **confronto diretto** (criteri in §5); gli altri punti del fronte sono in Appendice B, i punti dominati e gli esclusi in Appendice C. Per SHA-3 tutti i valori si riferiscono a SHA3-256. Il confronto tra unità e famiglie diverse, e quindi tra i lavori in slice e il nostro acceleratore, è in §3.

### 2.1 AMD — area in LUT

Confronto diretto: architetture iterative, al più 1 round per ciclo, senza unrolling né pipelining (1); una sola edizione per benchmark ripetuto, cioè GMU Round 2, che dichiara *c* (2).

**Tabella 1 — Punti del fronte di Pareto per il confronto diretto**

| ID | Alg. | Lavoro | Famiglia | Architettura | LUT | FF | Fmax (MHz) | c | TP (Mbps) | TP/LUT (kbps/LUT) |
|---|---|---|---|---|---|---|---|---|---|---|
| A09 | Ascon-Hash | Rezvani et al. [6] | Spartan-6 | 1 r/c, include AEAD | 2188 | n.d. | 158.9 | 15 | 678.0* | 309.9 |
| A01 | Ascon-Hash | RECO-ASCON [4] | Artix-7 | Hash + Hasha | 1083 | 681 | 200 † | 25 | 512.0* | 472.8 |
| A03 | Ascon-Hash | GMU Round 2, GMU2-v1h [1] | Artix-7 | 1 r/c, include AEAD | 1375 | 862 | 276 | 13 | 1358.8* | 988.2 |
| A06 | Ascon-Hash | Khan et al. [3] | Virtex-7 | 1 r/c, solo hash | 773 | n.d. | 272.03 | 12* | 1450.8* † | 1876.9 |
| S01 | SHA3-256 | Kerckhof et al. [7] | Virtex-6 | compatto, per lane | 519 | 429 | 250 | 2137 | 127.3* † | 245.2 |
| S02 | SHA3-256 | GMU Round 2, SHA3-v1 [1] | Artix-7 | ripiegato ×8, senza padding | 1263 | 277 | 195 | 233 | 910.6* | 720.9 |
| S03 | SHA3-256 | Choudhary et al. [8] | Artix-7 | 1 r/c, solo permutazione | 2970 | 1607 | 244.31 | 25* | 10632.4* † | 3579.9 |
| S04 | SHA3-256 | Choudhary et al. [8] | Kintex-7 | 1 r/c, solo permutazione | 2970 | 1607 | 313.47 | 25* | 13642.2* † | 4593.3 |

- Rezvani et al.: *c* = 15 per blocco hash (TP = f · 64 / 15, Tab. 2 degli autori); Ascon v1.2.
- RECO-ASCON è su Zynq-7020, la cui logica programmabile è un Artix-7: per questo sta nel gruppo Artix-7. † 200 MHz è la frequenza di funzionamento sulla PYNQ, non un'Fmax; *c* = 25 è dichiarato (N = 25M + 78).
- GMU2 implementa Ascon-Hash v1.2 (stessa permutazione e stesso rate di Hash256). I core dei progettisti (Graz) sono dominati dai GMU2 su Artix-7; il loro successore, ascon-verilog, è in Tabella 8 come risintesi.
- † Khan et al.: il TP pubblicato (697.5 Mbps) è su un singolo messaggio di 256 bit. *c* è ricavato dalla formula di latenza degli autori (96/z + 4 cicli). Tool e tipo di dato non dichiarati.
- † Kerckhof et al.: tool ISE 12.1; post-route non dichiarato; Fmax con l'opzione di sintesi "area".
- † Choudhary et al.: sola permutazione Keccak-p[1600,24] dentro un AEAD Ascon-Keccak, senza padding né I/O. Il TP dichiarato (20062.6 Mbps su Kintex-7) usa 1600 bit per permutazione invece del rate; *c* è ricavato da quel valore.
- Con così pochi punti SHA-3 in LUT, il riferimento principale per SHA-3 resta il core risintetizzato in Tabella 8; i lavori in slice (§2.2) ampliano il quadro della letteratura.

### 2.2 AMD — area in slice

Nessun lavoro su Ascon-Hash dichiara l'area in slice. Confronto diretto: criteri (1) e (2) come in §2.1 (Sideris et al.: solo *JCEN* 2024); (3) solo famiglie 7-series (Artix-7, Kintex-7, Virtex-7), la generazione più vicina alla xck26.

**Tabella 2 — Punti del fronte di Pareto per il confronto diretto (SHA3-256)**

| ID | Lavoro | Famiglia | Architettura | slice | Fmax (MHz) | c | TP (Mbps) | TP/slice (kbps/slice) |
|---|---|---|---|---|---|---|---|---|
| S96 | Sideris et al. [20] | Artix-7 | 1 r/c | 902 | 397.41 | 24 | 18015.9* | 19973.3 |
| SD3 | Rao et al. [29] | Kintex-7 | 1 r/c (LUT6 con INIT condiviso) | 1185 | 213.17 | 24 | 9663.7* | 8155.0 |
| S94 | Sideris et al. [20] | Virtex-7 | 1 r/c | 1094 | 498.27 | 24 | 22588.2* | 20647.4 |

- FF non dichiarati in nessuno dei lavori in slice.
- Sideris et al. [20]: device e tipo di dato non dichiarati.
- Rao et al. [29]: tool e tipo di dato non dichiarati (potenza riportata post place and route); dichiarato solo SHA3-256.
- TP/slice non è confrontabile direttamente con TP/LUT (§2.1) né con TP/LUT della xck26 (§2.6): il confronto passa per l'area equivalente (§3.2, §3.3).

### 2.3 Intel

Area nell'unità dichiarata (ALM, ALUT, LE, "slice"), con fronti separati per unità. Confronto diretto:
- criteri (1) e (2) come in §2.1;
- (3) solo famiglie a 28 nm o più recenti (Cyclone V, Stratix V, Arria 10), la stessa generazione della 7-series.

Due esclusioni conseguono dai criteri:
- I lavori di Sideris et al. su Arria 10 non soddisfano (1): usano una pipeline a 2 stadi. Inoltre dichiarano l'area in "slice", unità non definita su Intel.
- La Cyclone 10 LP non soddisfa (3): ha la stessa architettura LE della Cyclone IV.

**Tabella 3 — Punti del fronte di Pareto per il confronto diretto (area in ALM)**

| ID | Alg. | Lavoro | Famiglia | Architettura | ALM | FF | Fmax (MHz) | c | TP (Mbps) | TP/ALM (kbps/ALM) |
|---|---|---|---|---|---|---|---|---|---|---|
| A20 | Ascon-Hash | Rezvani et al. [6] | Cyclone V | 1 r/c, include AEAD | 1064 | n.d. | 210.5 | 15 | 898.1* | 844.1 |
| I03 | SHA3-256 | Honda et al. [11] | Cyclone V | 1 r/c + interfaccia 64 bit | 2679 | n.d. | 60.11 | 41 | 1595.1* | 595.4 |
| I30 | SHA3-256 | Maache & Kalache [30] | Cyclone V | 1 r/c, ingresso 128 bit/ciclo | 3415 | n.d. | 271.69 | n.d. | 11000 † | 3221.1 |
| I07 | SHA3-256 | Honda et al. [11] | Stratix V | 1 r/c + interfaccia 64 bit | 3647 | n.d. | 328.62 | 41 | 8720.5* | 2391.1 |

- Rezvani et al.: stesso RTL della riga A09 (Tabella 1); *c* = 15 per blocco hash.
- Honda et al.: stesso RTL delle righe Xilinx (Appendice B.2); *c* include i cicli di ingresso del messaggio (41 per r = 1088). Padding pre-FIPS 202, stesso costo hardware.
- † Maache & Kalache: 8947 LE (3415 ALM); *c* non dichiarato, usato il TP dichiarato; core Keccak inserito in un sistema AES + Keccak.
- TP/ALM non è confrontabile con TP/LUT AMD né con TP/LE (§5 e Tabella 6). In area equivalente gli ALM diventano ALUT eq. (§3.5).

### 2.4 HLS

Confronto diretto: criteri (1) e (2) come in §2.1; (3) famiglia dichiarata, 7-series / 28 nm o più recente.

**Tabella 4 — Implementazioni HLS per il confronto diretto**

| ID | Alg. | Lavoro | Famiglia | Architettura | LUT | FF | Fmax (MHz) | c | TP (Mbps) | TP/LUT (kbps/LUT) |
|---|---|---|---|---|---|---|---|---|---|---|
| H01 | SHA3-256 | Urbano-Molano & Velasco-Medina [9] | Virtex-7 | HLS (C) | 6234 | 2597 | 162.31 | 49 | 3603.9* † | 578.1 |

- † Urbano-Molano & Velasco-Medina: Vivado HLS 2020.1; riduzioni di area incoerenti tra testo e Tab. III. Gli autori dichiarano solo SHA3-512: *c* di SHA3-256 assunto uguale a quello di SHA3-512 (49 cicli).
- Restano fuori dal confronto diretto (Appendice B.4) Bensalem et al. [31] su Arria 10 (architettura e *c* non dichiarati) e la AMD Vitis Security Library [10] (device non dichiarato). ⏳ Per la libreria AMD è prevista la risintesi sulla xck26.
- Nessuna implementazione HLS di Ascon-Hash trovata.
- Un core RTL scritto a mano supera la stessa architettura in HLS: per Keccak su Virtex-6, throughput/area RTL/HLS = 1.84 [45].

### 2.5 Altri vendor (Lattice, Microchip)

Area in LUT a 4 ingressi, non confrontabile con i LUT6 AMD né con gli ALM/LE Intel: dati di contesto. Confronto diretto: criteri (1) e (2) come in §2.1; nessun criterio sulla famiglia, perché solo la Lattice ECP5 ha dati completi.

**Tabella 5 — Lattice ECP5, punti del fronte di Pareto per il confronto diretto (GMU Round 2 [1])**

| ID | Alg. | Design | Architettura | LUT4 | FF | Fmax (MHz) | c | TP (Mbps) | TP/LUT4 (kbps/LUT4) |
|---|---|---|---|---|---|---|---|---|---|
| L13 | Ascon-Hash | Graz-v1 | 1 r/c, include AEAD Ascon-128 | 2544 | 676 | 59.3 | 14 | 271.1* | 106.6 |
| L14 | Ascon-Hash | Graz-v2 | 1 r/c, include AEAD Ascon-128a | 2603 | 674 | 64.0 | 14 | 292.6* | 112.4 |
| L10 | Ascon-Hash | GMU2-v1h | 1 r/c, include AEAD | 2928 | 864 | 110.1 | 13 | 542.0* | 185.1 |
| L20 | SHA3-256 | SHA3-v1 | ripiegato ×8, senza padding | 1804 | 249 | 90.3 | 233 | 421.7* | 233.7 |

**Tabella 6 — Stesso RTL su tre famiglie di tre vendor (GMU Round 2 [1], stesso flusso di benchmark)**

| Design | Alg. | LUT Artix-7 | LE Cyclone 10 LP | LUT4 ECP5 | LE / LUT | LUT4 / LUT | TP Artix-7 (Mbps) | TP Cyclone 10 LP (Mbps) | TP ECP5 (Mbps) | TP Artix-7 / Cyclone 10 LP | TP Artix-7 / ECP5 |
|---|---|---|---|---|---|---|---|---|---|---|---|
| GMU2-v1h | Ascon-Hash | 1375 | 2415 | 2928 | 1.76 | 2.13 | 1358.8* | 864.5* | 542.0* | 1.57 | 2.51 |
| GMU2-v2h | Ascon-Hash | 2126 | 3215 | 3764 | 1.51 | 1.77 | 2139.4* | 1232.5* | 815.5* | 1.74 | 2.62 |
| SHA3-v1 | SHA3-256 | 1263 | 5417 | 1804 | 4.29 | 1.43 | 910.6* | 394.6* | 421.7* | 2.31 | 2.16 |

- *c* è lo stesso sulle tre famiglie: il rapporto dei TP coincide con il rapporto delle Fmax.
- Medie GMU su tutti i design del Round 2 (sez. 5.1 di [1]):

  | Rapporto | Valore |
  |---|---|
  | LE Cyclone 10 LP / LUT Artix-7 | 1.88 |
  | LUT ECP5 / LUT Artix-7 | 1.77 |
  | Fmax Artix-7 / Cyclone 10 LP | 1.72 |
  | Fmax Artix-7 / ECP5 | 2.59 |
- SHA3-v1 su Cyclone 10 LP usa 4.29× i LE e 12.43× i FF rispetto ad Artix-7. Nostra interpretazione: su Artix-7 lo stato da 1600 bit sta in RAM distribuita, mentre la Cyclone 10 LP non ne dispone e GMU esclude i blocchi M9K, quindi lo stato finisce in FF.
- I rapporti d'area variano da 1.43 a 4.29 a seconda del design: non esiste un fattore di conversione unico tra vendor (§5).

**Tabella 7 — IP commerciali su Lattice e Microchip (datasheet del vendor, solo area)**

| ID | Alg. | IP | Famiglia | Configurazione | LUT4 |
|---|---|---|---|---|---|
| C20 | SHA-3 | Xiphera XIP3030C, compatto [38] | Lattice ECP5 | SHA-3 + SHAKE + cSHAKE | 1278 |
| C21 | SHA-3 | Xiphera XIP3030C, compatto [38] | Lattice CertusPro-NX | SHA-3 + SHAKE + cSHAKE | 1245 |
| C22 | SHA-3 | Xiphera XIP3030C, compatto [38] | Microchip PolarFire | SHA-3 + SHAKE + cSHAKE | 1853 |
| C23 | Ascon-Hash | Xiphera XIP2201B, bilanciato [39] | Lattice (n.d.) | AEAD + Hash + XOF | 4665 |

- Fmax e TP non dichiarati nelle pagine del vendor (product brief non letto).
- XIP2201B: device indicato solo come FPGA Lattice tipica; il vendor dichiara oltre 803.77 Mbps senza specificare la modalità; supporta Ascon v1.2.

### 2.6 AMD UltraScale+ — xck26 (KV260): risintesi e nostro acceleratore

Risintesi dei core di riferimento (Vivado 2025.1.1, OOC, post-route, prestazione di picco) e nostro acceleratore [35]: design b04, IP in-band (`ib`), Vitis HLS 2025.1 con clock target T_HLS = 10 ns, Fmax post-route OOC cercata in Vivado (LOG-016). Tabella non filtrata.

**Tabella 8 — Risultati sulla xck26-sfvc784-2LV-c**

| ID | Alg. | Core | Flusso, vincolo | LUT | FF | CLB | RAMB18 | Fmax (MHz) | c | TP @Fmax (Mbps) | TP/LUT (kbps/LUT) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| K01 | Ascon-Hash | ascon-verilog v4, solo hash [32] | RTL, 1.4 ns | 1330 | 336 | 192 | 0 | 547.3 | 13 | 2694.4* | 2025.9 |
| K02 | Ascon-Hash | GMU2 Ascon-128 x1 [33] | RTL, 1.8 ns | 1327 | 839 | 203 | 0 | 535.3 † | 13 | 2635.3* | 1985.9 |
| K03 | SHA3-256 | Keccak team high-speed v3.1 [34] | RTL, 2.2 ns | 4444 | 2708 | 655 | 0 | 401.6 | 24 | 18205.9* | 4096.7 |
| K05 | Ascon-Hash | Nostro: Ascon standalone (non è un riferimento) | HLS, T_HLS 10 ns | 1036 | 1219 | 198 | 4 | 390 | 24 | 1040.0* | 1003.9 |
| K06 | SHA3-256 | Nostro: SHA-3 standalone (non è un riferimento) | HLS, T_HLS 10 ns | 2456 | 2466 | 511 | 0 | 370 | 3266 | 123.3* | 50.2 |
| K07 | SHA3-256 | **Nostro: ibrido, modo SHA3-256** | HLS, T_HLS 10 ns | **3468** | **3078** | **744** | **0** | **310** | **3290** | **102.5*** | **29.6** |
| K08 | Ascon-Hash | **Nostro: ibrido, modo Ascon** | HLS, T_HLS 10 ns | **3468** | **3078** | **744** | **0** | **310** | **449** | **44.2*** | **12.7** |

Core di riferimento
- ascon-verilog: tra 2.0 e 1.4 ns l'Fmax stimata oscilla tra 518.9 e 547.3 MHz (variabilità del place and route). Percorso critico nella logica di controllo (FSM → contatore), non nella permutazione. *c* = 13 è ricavato dai cicli pubblicati dal progettista (118 per 32 B, 1730 per 1024 B).
- † GMU2 x1: ricerca fermata a 1.8 ns, con slack appena negativo (−0.068 ns). Valore vicino al limite, non verificato oltre. Include l'AEAD e implementa Ascon-Hash v1.2; *c* = 13 è dichiarato nel benchmark GMU Round 2.
- Keccak team: 1 round per ciclo, rate parametrico, padding a carico dell'host; *c* = 24 misurato in simulazione. Il timing non chiude da 2.5 ns in giù: l'Fmax è il miglior valore stimato tra le passate. Percorso critico: un round della permutazione (4 livelli di logica). FF = 1600 bit di stato + buffer d'ingresso da *r* bit + controllo.

Nostro acceleratore
- Design b04: stato senza `union` (B-01, LOG-013), interfaccia AXI4-Stream con parametri in-band e `ap_ctrl_none` (B-03/B-04, LOG-014 e LOG-015). È la versione provata sulla KV260. DSP: 0 in tutti i casi.
- **Fmax.** Ricerca a bisezione in Vivado sull'RTL a T_HLS = 10 ns: passi da 25 MHz fino al primo probe fallito, poi risoluzione di 5 MHz (LOG-016). Ibrido 310 MHz (primo probe fallito a 315), SHA-3 standalone 370 MHz (375), Ascon standalone 390 MHz (395). LUT, FF e CLB sono quelli del probe alla Fmax: per l'ibrido 3468 LUT, contro 3423 con vincolo a 250 MHz.
- **Clock target HLS.** Lo sweep T_HLS = 10, 8, 6.67, 5, 4, 3.33 ns sull'ibrido (LOG-016) non trova RTL con TP/area migliore: l'Fmax resta tra 310 e 340 MHz, mentre i cicli per blocco crescono (SHA3-256 da 3290 a 4387). Le stime di timing di Vitis HLS sono pessimistiche: l'RTL schedulato a 10 ns chiude a 310 MHz post-route.
- ***c*** dalla co-simulazione di throughput, per differenza tra due messaggi di lunghezza diversa (LOG-011, LOG-015): ibrido 3290 (SHA3-256) e 448.9 (Ascon), SHA-3 standalone 3266, Ascon standalone 24 (23.9 nella co-simulazione della ricerca LOG-016, per un TP di 1044.1 Mbps). La configurazione di linearità `sha3-256v` dà circa il 2 % di cicli in meno, sia nell'ibrido sia nello standalone (3201 contro 3266): da chiarire ⏳.
- Il distacco dai core di riferimento è nei cicli per blocco (3290 contro 24 per SHA3-256, 449 contro 13 per Ascon), non nella frequenza: le ottimizzazioni logiche previste (partizionamento dello stato, `PIPELINE` sui round) agiscono su *c*.
- Nell'ibrido l'area è condivisa tra le due modalità e contata per intero in entrambe le righe.
- Memoria: l'Ascon standalone usa 2 RAMB36 (73 728 bit, riportati come 4 RAMB18 equivalenti); le altre varianti nessuna. La memoria non entra in TP/LUT; in area equivalente vale 1152 LUT6 eq. (§3.4).
- **CLB alla Fmax** dal report di utilizzo *routed* di Vivado: 744 per l'ibrido, 511 per lo SHA-3 standalone, 198 per l'Ascon standalone. Servono per l'area equivalente (§3).

### 2.7 IP commerciali su AMD e Intel

Dati di datasheet, non peer-reviewed, non filtrati. TP calcolato solo dove il vendor dichiara i bit per ciclo. Gli IP su Lattice e Microchip sono in Tabella 7.

**Tabella 9 — IP commerciali (CAST Inc.)**

| ID | Alg. | IP | Famiglia | Configurazione | Area | Unità | f (MHz) | bit/ciclo | TP (Mbps) | TP/area (kbps/unità) |
|---|---|---|---|---|---|---|---|---|---|---|
| C01 | SHA-3 | CAST SHA-3 [36] | Spartan-7 | 64 bit, 1 round/ciclo, 1 buffer | 4767 | LUT | 125 | n.d. | n.d. | n.d. |
| C02 | SHA-3 | CAST SHA-3 [36] | Artix-7 | 64 bit, 1 round/ciclo, 1 buffer | 4772 | LUT | 150 | n.d. | n.d. | n.d. |
| C03 | SHA-3 | CAST SHA-3 [36] | UltraScale+ | 64 bit, 1 round/ciclo, 1 buffer | 4808 | LUT | 375 | n.d. | n.d. | n.d. |
| C04 | SHA-3 | CAST SHA-3 [36] | UltraScale+ | 128 bit, 2 round/ciclo, 2 buffer | 10340 | LUT | 200 | n.d. | n.d. | n.d. |
| C05 | SHA-3 | CAST SHA-3 [36] | UltraScale+ | 512 bit, 4 round/ciclo, 2 buffer | 20672 | LUT | 100 | n.d. | n.d. | n.d. |
| C06 | SHA-3 | CAST SHA-3 [36] | Cyclone V | 32 bit, 1 round/ciclo, 0 buffer | 3291 | ALM | 100 | n.d. | n.d. | n.d. |
| C07 | SHA-3 | CAST SHA-3 [36] | Arria 10 | 64 bit, 1 round/ciclo, 1 buffer | 3852 | ALM | 300 | n.d. | n.d. | n.d. |
| C08 | SHA-3 | CAST SHA-3 [36] | Agilex | 64 bit, 1 round/ciclo, 1 buffer | 4087 | ALM | 500 | n.d. | n.d. | n.d. |
| C09 | SHA-3 | CAST SHA-3 [36] | Agilex | 128 bit, 2 round/ciclo, 2 buffer | 6537 | ALM | 250 | n.d. | n.d. | n.d. |
| C10 | SHA-3 | CAST SHA-3 [36] | Agilex | 512 bit, 4 round/ciclo, 2 buffer | 14228 | ALM | 125 | n.d. | n.d. | n.d. |
| C11 | Ascon-Hash | CAST ASCON-F [37] | Kintex-7 | AEAD + Hash | 1202 | LUT | 475 | 5.3 | 2517.5* | 2094.4 |
| C12 | Ascon-Hash | CAST ASCON-F [37] | UltraScale | AEAD + Hash | 1223 | LUT | 700 | 5.3 | 3710.0* | 3033.5 |
| C13 | Ascon-Hash | CAST ASCON-F [37] | UltraScale+ | AEAD + Hash | 1211 | LUT | 900 | 5.3 | 4770.0* | 3938.9 |
| C14 | Ascon-Hash | CAST ASCON-F [37] | Versal | AEAD + Hash | 1481 | LUT | 625 | 5.3 | 3312.5* | 2236.7 |
| C15 | Ascon-Hash | CAST ASCON-F [37] | Agilex | AEAD + Hash | 1295 | ALM | 700 | 5.3 | 3710.0* | 2864.9 |
| C16 | Ascon-Hash | CAST ASCON-F [37] | Arria 10 | AEAD + Hash | 1225 | ALM | 525 | 5.3 | 2782.5* | 2271.4 |
| C17 | Ascon-Hash | CAST ASCON-F [37] | Cyclone V | AEAD + Hash | 1207 | ALM | 250 | 5.3 | 1325.0* | 1097.8 |
| C18 | Ascon-Hash | CAST ASCON-F [37] | MAX 10 | AEAD + Hash | 2058 | LE | 175 | 5.3 | 927.5* | 450.7 |
| C19 | Ascon-Hash | CAST ASCON-F [37] | Stratix V | AEAD + Hash | 1173 | ALM | 500 | 5.3 | 2650.0* | 2259.2 |

- *f* è la frequenza dichiarata dal vendor, non un'Fmax: per entrambi gli IP le frequenze non sono le massime ottenibili.
- CAST SHA-3: il datasheet dichiara fino a 50 Mbit/MHz con una permutazione per ciclo, ma non i cicli per blocco: TP non calcolabile.
- CAST ASCON-F: TP* = 5.3 bit/ciclo × f, esclusi padding e inizializzazione.
- Device e speed grade di ogni riga sono nei commenti di cella dell'`.xlsx`.

---

## 3. Confronto in area equivalente (eq. 10 di [40])

Le sezioni precedenti riportano l'area nell'unità dichiarata dagli autori, e TP/area è confrontabile solo dentro la stessa famiglia e la stessa unità. Gran parte della letteratura SHA-3, però, dichiara solo slice (§2.2), mentre il nostro acceleratore e i core risintetizzati sono misurati in LUT e CLB sulla xck26. Questa sezione porta le due misure su una scala comune con la formula (10) di Rubattu et al. [40] e con la sua inversa. I calcoli sono nei fogli *Area equivalente* e *Parametri vendor* di `stato_arte_fpga.xlsx`, con formule vive.

### 3.1 Metodo

**Formula diretta.** Converte l'area di un lavoro in un'unica grandezza nell'unità della propria famiglia (slice, CLB, LE, ALM), includendo la memoria a blocchi come LUT-RAM equivalente:

$$\text{area}_{eq} = s + \frac{b_{mem}}{2^{in} \cdot lut_s}$$

- *s*: unità occupate dalla logica (slice, CLB, LE, ALM, ALUT), come dichiarate dagli autori o, per i core sulla xck26, come riportate da Vivado;
- *b_mem*: bit dei blocchi di memoria usati (BRAM, M20K);
- *in*: ingressi del LUT, per cui 2^in sono i bit di una LUT-RAM (64 per un LUT6, 16 per un LUT4);
- *lut_s*: LUT per unità d'area.

**Formula inversa.** Esprime la stessa area in LUT equivalenti:

$$\text{LUT}_{eq} = \text{area}_{eq} \cdot lut_s = s \cdot lut_s + \frac{b_{mem}}{2^{in}}$$

**A chi si applica.** Si convertono solo i lavori che non dichiarano LUT e FF e, nella direzione opposta, il nostro acceleratore:
- lavori AMD in slice, sia sul fronte (§2.2) sia dominati nel proprio gruppo (Appendice C.1): formula diretta e inversa;
- lavori Intel in LE, ALM o ALUT: stessa formula con i parametri Intel, come contesto;
- nostro acceleratore e core risintetizzati sulla xck26: formula diretta a partire dai CLB (= slice su UltraScale+), poi inversa, così che il confronto con i lavori in slice avvenga con la stessa ipotesi da entrambe le parti;
- i lavori che dichiarano già LUT (§2.1, §2.4, §2.5) restano nella loro unità: il confronto con il nostro acceleratore avviene sui LUT riportati.

**Parametri.** *lut_s* e *in* sono quelli documentati dai vendor per ciascuna famiglia (Tabella 10). I blocchi di memoria sono contati con la capacità nominale (K = 1024): 18 432 bit per un blocco da 18 Kb, 36 864 per uno da 36 Kb, 20 480 per un M20K.

**Tabella 10 — Parametri per famiglia (dati dei vendor)**

| Classe | Unità | Famiglie | lut_s | in | Registri/unità | LUT eq. | Fonte |
|---|---|---|---|---|---|---|---|
| AMD slice LUT4 | slice | Spartan-3, Virtex-4 | 2 | 4 | 2 | LUT4 | [49], [50] |
| AMD slice Virtex-5 | slice | Virtex-5 | 4 | 6 | 4 | LUT6 | [51] |
| AMD slice 6/7-series | slice | Spartan-6, Virtex-6, Artix-7, Kintex-7, Virtex-7 | 4 | 6 | 8 | LUT6 | [52], [53], [54] |
| AMD CLB UltraScale+ | CLB (= slice) | UltraScale, UltraScale+ (xck26) | 8 | 6 | 16 | LUT6 | [55] |
| Intel LE | LE | Cyclone II–IV, Cyclone 10 LP, MAX 10 | 1 | 4 | 1 | LUT4 | [56], [57] |
| Intel ALM | ALM | Cyclone V, Arria II, Arria 10, Stratix II–V | 2 | 6 | 2–4 | ALUT | [58], [59] |
| Intel ALUT | ALUT | Stratix III (area dichiarata in ALUT) | 1 | 6 | – | ALUT | [58] |

**Limiti dichiarati.**
- **LUT eq. è un limite superiore.** La formula inversa assume unità piene, mentre il tool impacchetta LUT e FF in modo parziale. Sulla xck26 lo si misura direttamente: i LUT riportati sono l'86.6 % (K01), l'81.7 % (K02) e l'84.8 % (K03) di CLB × 8 nei core RTL, ma solo il 58.3 % (ibrido), il 60.1 % (SHA-3) e il 65.4 % (Ascon) nel nostro acceleratore, il cui netlist HLS occupa le CLB in modo meno denso. Per questo il nostro acceleratore e i core sulla xck26 sono convertiti a partire dai CLB, con la stessa ipotesi applicata ai lavori in slice, e non a partire dai LUT.
- **LUT4, LUT6 e ALUT restano grandezze diverse.** Un LUT6 vale più di un LUT4, e un ALUT Intel implementa funzioni fino a 6 ingressi ma con vincoli di condivisione. I fronti si calcolano quindi per tipo di LUT equivalente, senza ulteriori fattori di conversione: per lo stesso RTL il rapporto tra vendor varia da 1.43 a 4.29 (Tabella 6).
- **L'area equivalente non normalizza la tecnologia.** Fmax, e quindi TP, dipendono dal nodo di processo: un Virtex-5 (65 nm) e una xck26 (16 nm) restano diversi anche a parità di LUT6 eq.
- **La memoria conta.** Dove un lavoro usa blocchi di memoria, l'area equivalente cambia in modo sensibile. Esempi: Kundi et al. [28] (SB2, AES + SHA-3) passa da 1250 slice a 3554 slice eq. con 16 BRAM da 36 Kb; gli autori riportano 3298 slice eq. con la stessa formula e 32 Kb per BRAM. Il kernel HLS di Bensalem et al. [31] (H04) usa 787 M20K e arriva a circa 363 000 ALUT eq.

### 3.2 SHA3-256 su famiglie AMD a LUT6

Tutti i lavori AMD in slice su Virtex-5, Spartan-6, Virtex-6 e 7-series, compresi quelli dominati nel proprio gruppo, convertiti in LUT6 eq.; insieme a loro il core risintetizzato K03 e il nostro acceleratore. Fronte di Pareto (TP massimo, LUT6 eq. minimo) calcolato su tutte le famiglie a LUT6.

**Tabella 11 — Fronte di Pareto in LUT6 eq. (SHA3-256, AMD)**

| ID | Lavoro | Famiglia | Architettura | slice | Memoria (bit) | Area eq. (slice) | LUT6 eq. | Fmax (MHz) | c | TP (Mbps) | TP/LUT6 eq. (kbps) | Crit. (1) |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| S42 | Sundal & Chaves [15] | Virtex-5 | ripiegato FF=4 | 476 | – | 476 | 1904 | 200 | 96 | 2266.7* | 1190.5 | ✓ |
| S90 | Sideris et al. [20] | Virtex-5 | 1 r/c | 868 | – | 868 | 3472 | 347.49 | 24 | 15752.9* | 4537.1 | ✓ |
| SA0 | Sideris et al. [21] | Virtex-5 | unrolling + pipelining | 1186 | – | 1186 | 4744 | 272.41 | n.d. | 24699.0 † | 5206.4 | (1) |
| S76 | Kaps et al. [18] | Virtex-6 | compatto, solo logica | 106 | – | 106 | 424 | 299.4* | n.d. | 136.0 † | 320.8 | ✓ |
| S92 | Sideris et al. [20] | Virtex-6 | 1 r/c | 946 | – | 946 | 3784 | 438.49 | 24 | 19878.2* | 5253.2 | ✓ |
| S93 | Sideris et al. [20] | Virtex-6 | 2 r/c (unrolling ×2) | 1287 | – | 1287 | 5148 | 347.84 | 12 | 31537.5* | 6126.2 | (1) |
| S96 | Sideris et al. [20] | Artix-7 | 1 r/c | 902 | – | 902 | 3608 | 397.41 | 24 | 18015.9* | 4993.3 | ✓ |
| S97 | Sideris et al. [20] | Artix-7 | 2 r/c (unrolling ×2) | 1184 | – | 1184 | 4736 | 254.46 | 12 | 23071.0* | 4871.4 | (1) |
| S94 | Sideris et al. [20] | Virtex-7 | 1 r/c | 1094 | – | 1094 | 4376 | 498.27 | 24 | 22588.2* | 5161.8 | ✓ |
| S95 | Sideris et al. [20] | Virtex-7 | 2 r/c (unrolling ×2) | 1375 | – | 1375 | 5500 | 378.73 | 12 | 34338.2* | 6243.3 | (1) |
| SA2 | Sideris et al. [21] | Virtex-7 | unrolling + pipelining | 1452 | – | 1452 | 5808 | 396.28 | n.d. | 35929.0 † | 6186.1 | (1) |

**Tabella 12 — Core sulla xck26 nella stessa scala (SHA3-256)**

| ID | Core | CLB | Memoria (bit) | Area eq. (CLB) | LUT6 eq. | LUT dal report | Riempimento | Fmax (MHz) | c | TP (Mbps) | TP/LUT6 eq. (kbps) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| K03 | Keccak team high-speed v3.1 [34] | 655 | – | 655 | 5240 | 4444 | 84.8 % | 401.6 | 24 | 18205.9* | 3474.4 |
| K06 | Nostro: SHA-3 standalone (b04, ib) | 511 | – | 511 | 4088 | 2456 | 60.1 % | 370 | 3266 | 123.3* | 30.2 |
| K07 | **Nostro: ibrido, modo SHA3-256 (b04, ib)** | **744** | – | **744** | **5952** | 3468 | 58.3 % | 310 | 3290 | 102.5* | **17.2** |

- Criterio (1) di §5: architetture iterative, al più 1 round per ciclo, senza unrolling né pipelining. Il criterio (3) sulla famiglia non si applica qui, perché la conversione serve proprio a confrontare famiglie diverse; il nodo di processo resta però un limite (§3.1).
- K03 non è sul fronte: è dominato, tra gli altri, da S92 e S94. La differenza riflette le due ipotesi diverse della formula inversa: per i lavori in slice il riempimento reale non è noto, per K03 sì (84.8 %).
- **Posizione del nostro acceleratore.** In LUT6 eq. l'ibrido in modo SHA3-256 vale 17.2 kbps e lo SHA-3 standalone 30.2 kbps, contro 4537–5253 kbps dei punti 1 r/c del fronte: un distacco tra circa 150 e 300 volte. Entrambi sono dominati già dal core ripiegato di Sundal & Chaves (S42: 1904 LUT6 eq., 2266.7 Mbps).
- **Ibrido contro standalone.** In area equivalente l'ibrido in modo SHA3-256 è dominato anche dal nostro SHA-3 standalone: 5952 contro 4088 LUT6 eq., 102.5 contro 123.3 Mbps. Il datapath condiviso costa il 46 % di area equivalente in più e il 16 % di Fmax in meno.
- Il distacco viene dai cicli per blocco, non dall'area: 3290 cicli contro 24 per i core a 1 round per ciclo (§2.6).

### 3.3 SHA3-256 su famiglie AMD a LUT4

Spartan-3 e Virtex-4 hanno LUT a 4 ingressi: i loro LUT eq. non sono confrontabili con i LUT6 della Tabella 11.

**Tabella 13 — Lavori in slice su Spartan-3 e Virtex-4, in LUT4 eq. (SHA3-256)**

| ID | Lavoro | Famiglia | Architettura | slice | Memoria (bit) | Area eq. (slice) | LUT4 eq. | Fmax (MHz) | c | TP (Mbps) | TP/LUT4 eq. (kbps) | Fronte |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| S10 | Honda et al. [11] | Spartan-3 | 1 r/c + interfaccia 64 bit | 3632 | – | 3632 | 7264 | 95.45 | 41 | 2532.9* | 348.7 | no |
| S70 | Kaps et al. [18] | Spartan-3 | compatto, solo logica | 766 | – | 766 | 1532 | 101.73* | n.d. | 46.2 † | 30.2 | sì |
| S71 | Kaps et al. [18] | Spartan-3 | compatto, BRAM | 627 | 18432 | 1203 | 2406 | 112.36* | n.d. | 32.5 † | 13.5 | no |
| S11 | Honda et al. [11] | Virtex-4 | 1 r/c + interfaccia 64 bit | 3622 | – | 3622 | 7244 | 185.05 | 41 | 4910.6* | 677.9 | no |
| S30 | Ioannou et al. [13] | Virtex-4 | 1 r/c, senza pipeline | 2365 | – | 2365 | 4730 | 273 | 24 | 12376.0* | 2616.5 | sì |
| S31 | Ioannou et al. [13] | Virtex-4 | 1 r/c, pipeline esterna a 2 stadi | 5494 | – | 5494 | 10988 | 269 | 24 | 12194.7* † | 1109.8 | no |

- Con la memoria convertita, il core compatto con BRAM di Kaps et al. (S71) occupa più area equivalente della versione solo logica (S70) ed è dominato da essa.

### 3.4 Ascon-Hash

Nessun lavoro AMD su Ascon-Hash dichiara l'area in slice: il confronto con la letteratura resta in LUT (§2.1). L'area equivalente serve qui a portare nella stessa scala i core sulla xck26 e a contare la memoria del nostro acceleratore.

**Tabella 14 — Core Ascon-Hash sulla xck26 in LUT6 eq.**

| ID | Core | CLB | Memoria (bit) | Area eq. (CLB) | LUT6 eq. | LUT dal report | Riempimento | Fmax (MHz) | c | TP (Mbps) | TP/LUT6 eq. (kbps) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| K01 | ascon-verilog v4, solo hash [32] | 192 | – | 192 | 1536 | 1330 | 86.6 % | 547.3 | 13 | 2694.4* | 1754.2 |
| K02 | GMU2 Ascon-128 x1 [33] | 203 | – | 203 | 1624 | 1327 | 81.7 % | 535.3 † | 13 | 2635.3* | 1622.7 |
| K05 | Nostro: Ascon standalone (b04, ib) | 198 | 73728 | 342 | 2736 | 1036 | 65.4 % | 390 | 24 | 1040.0* | 380.1 |
| K08 | **Nostro: ibrido, modo Ascon (b04, ib)** | **744** | – | **744** | **5952** | 3468 | 58.3 % | 310 | 449 | 44.2* | **7.4** |

- La memoria dell'Ascon standalone (2 RAMB36, 73 728 bit) vale 1152 LUT6 eq., quasi quanto la logica (198 CLB = 1584 LUT6 eq.). Con la memoria lo standalone arriva a 2736 LUT6 eq., sopra i due core di riferimento, e il suo TP/LUT6 eq. (380.1 kbps) è 4.6 volte inferiore a quello di ascon-verilog; senza memoria sarebbe 656.6 kbps. In area equivalente è dominato da K01 e K02.
- L'ibrido in modo Ascon ha TP/LUT6 eq. di 7.4 kbps contro 1754.2 di ascon-verilog, ed è dominato da K01, K02 e dal nostro Ascon standalone (2736 contro 5952 LUT6 eq., 1040.0 contro 44.2 Mbps): anche qui il distacco viene dai cicli (449 contro 13) e dall'area del datapath condiviso, contata per intero in entrambe le modalità. In LUT6 eq. GMU2 (K02) è dominato da ascon-verilog (K01).

### 3.5 Intel (contesto)

I lavori Intel convertiti restano in LUT4 eq. (famiglie a LE) e in ALUT eq. (famiglie ad ALM): non sono confrontabili con i LUT6 AMD. Qui solo i punti del fronte; l'elenco completo è nel foglio *Area equivalente*.

**Tabella 15 — Punti del fronte in area equivalente, Intel**

| ID | Alg. | Lavoro | Famiglia | Architettura | Area dichiarata | Memoria (bit) | LUT eq. | Fmax (MHz) | c | TP (Mbps) | TP/LUT eq. (kbps) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| G10 | Ascon-Hash | GMU Round 2 [1] | Cyclone 10 LP | 1 r/c, include AEAD (GMU2-v1h) | 2415 LE | – | 2415 LUT4 | 175.6 | 13 | 864.5* | 358.0 |
| G11 | Ascon-Hash | GMU Round 2 [1] | Cyclone 10 LP | 2 r/c, include AEAD (GMU2-v2h) | 3215 LE | – | 3215 LUT4 | 134.8 | 7 | 1232.5* | 383.3 |
| I20 | SHA3-256 | Kaps et al. [18] | Cyclone II | compatto, BRAM | 996 LE | 8192 | 1508 LUT4 | 182.48* | n.d. | 52.7 † | 34.9 |
| G19 | SHA3-256 | GMU Round 2 [1] | Cyclone 10 LP | ripiegato ×8, senza padding (SHA3-v1) | 5417 LE | – | 5417 LUT4 | 84.5 | 233 | 394.6* | 72.8 |
| I01 | SHA3-256 | Honda et al. [11] | Cyclone III | 1 r/c + interfaccia 64 bit | 5636 LE | – | 5636 LUT4 | 53.23 | 41 | 1412.5* | 250.6 |
| I12 | SHA3-256 | Gholipour & Mirzakuchaki [12] | Cyclone III | 1 r/c | 5761 LE | – | 5761 LUT4 | 137.51 | 24 | 6233.8* † | 1082.1 |
| A20 | Ascon-Hash | Rezvani et al. [6] | Cyclone V | 1 r/c, include AEAD | 1064 ALM | – | 2128 ALUT | 210.5 | 15 | 898.1* | 422.1 |
| I11 | SHA3-256 | Gholipour & Mirzakuchaki [12] | Stratix III | 1 r/c | 4304 ALUT | – | 4304 ALUT | 230.57 | 24 | 10452.5* † | 2428.6 |
| I30 | SHA3-256 | Maache & Kalache [30] | Cyclone V | 1 r/c, ingresso 128 bit/ciclo | 3415 ALM | – | 6830 ALUT | 271.69 | n.d. | 11000.0 † | 1610.5 |
| I10 | SHA3-256 | Gholipour & Mirzakuchaki [12] | Stratix III | 3 round in 2 cicli, srotolato | 14402 ALUT | – | 14402 ALUT | 212.49 | 16 | 14449.3* † | 1003.3 |
| H04 | SHA3-256 | Bensalem et al. [31] | Arria 10 | HLS (OpenCL), kernel VLU | 55536 ALM | 16117760 | 362912 ALUT | 312 | n.d. | 22360.0 † | 61.6 |

- I lavori di Sideris et al. su Arria 10 (I40–I44) non sono convertibili: dichiarano l'area in "slice", unità che su Intel non esiste, per cui *lut_s* non è ricavabile dai dati del vendor.
- H04 resta sul fronte solo perché ha il TP più alto del gruppo SHA3-256: con la memoria convertita il suo TP/area (61.6 kbps/ALUT eq.) è tra i più bassi, sopra solo a H05, dello stesso lavoro.

### 3.6 Sintesi

- La conversione rimette nel confronto i 51 lavori AMD in slice, compresi i 30 dominati nel proprio gruppo, e 27 lavori Intel; restano esclusi solo i 5 lavori Intel in "slice" non definite.
- Sulle famiglie AMD a LUT6, il fronte SHA3-256 in area equivalente è formato da 11 punti, 6 dei quali (S42, S76, S90, S92, S94, S96) sono della stessa classe del nostro core.
- Per il nostro acceleratore la conversione non cambia la conclusione di §2.6, anzi la accentua: il basso riempimento delle CLB (58–65 % contro 82–87 % dei core RTL) pesa in LUT6 eq. Il TP/area è inferiore di oltre due ordini di grandezza a quello dei core a 1 round per ciclo, e il distacco viene dai cicli per blocco.
- Allo stato attuale (b04, prima delle ottimizzazioni logiche) l'ibrido è dominato dalle varianti standalone in entrambe le modalità: in modo SHA3-256 dallo SHA-3 standalone (4088 contro 5952 LUT6 eq.), in modo Ascon dall'Ascon standalone (2736 contro 5952 LUT6 eq.). La somma delle due standalone (6824 LUT6 eq.) supera l'ibrido del 15 %: il vantaggio d'area della condivisione c'è, ma oggi non compensa la perdita di TP.

---

## 4. Cosa offre la letteratura

La letteratura abbonda di implementazioni di SHA-3 su famiglie Virtex-5/6, con l'area espressa solo in slice: in §3 sono riportate in area equivalente. Per Ascon prevalgono le implementazioni AEAD, e i dati più solidi vengono dai benchmark delle competizioni (SHA-3, CAESAR, NIST LWC).

Fuori da AMD il quadro è più povero. Su Intel i dati sono numerosi ma per lo più su famiglie anteriori ai 28 nm (Cyclone II–IV, Stratix II–IV): i punti di confronto diretto sono quattro, su Cyclone V e Stratix V. Su Arria 10 l'unico gruppo di lavori (Sideris et al.) usa pipeline e un'unità d'area non definita. Su Lattice e Microchip l'unica fonte con dati completi è il benchmark GMU Round 2 su ECP5 [1]; gli IP commerciali dichiarano solo l'area. Lo stesso RTL misurato su tre famiglie (Tabella 6) mostra rapporti d'area e di TP che cambiano da design a design.

Scarseggiano invece i lavori su SHA-3 con area in LUT su famiglie 7-series e UltraScale+, i core dedicati al solo Ascon-Hash (quasi sempre integrato in un core AEAD), i lavori su Ascon-Hash256 secondo SP 800-232, standardizzato solo nell'agosto 2025, e le implementazioni HLS curate. Mancano del tutto un datapath condiviso Keccak-f / Ascon-p per l'hash e un'implementazione HLS di Ascon-Hash.

Su più punti la letteratura è poco convincente. Il throughput è definito in modi diversi, e in diversi lavori il TP dichiarato non corrisponde a r · f / c; spesso non è dichiarato se i valori siano di sintesi o post-route, e in alcuni lavori la frequenza di funzionamento viene presentata come se fosse un'Fmax (Crypto-RV, RECO-ASCON, *Unified SHA-3/SHAKE*). Alcuni lavori su FPGA Intel riportano l'area in "slice", unità non definita per quel vendor. Alcuni lavori, infine, sono incoerenti tra abstract, testo e tabelle, e una survey attribuisce all'FPGA dati ASIC (RECO-HCON) (Appendice A).

## 5. Metodologia

**Area.** In §2 l'area è riportata nell'unità nativa dichiarata dagli autori: LUT o slice per AMD, ALM, ALUT o LE per Intel, LUT4 per Lattice e Microchip. I blocchi di memoria non entrano nell'area e sono indicati nelle note.
- Per confrontare unità diverse, in particolare i lavori in slice con il nostro acceleratore, §3 applica la formula (10) di [40] e la sua inversa. La conversione riguarda solo i lavori che non dichiarano LUT e FF e, nella direzione opposta, il nostro acceleratore e i core sulla xck26, convertiti a partire dai CLB. I lavori in LUT restano nella loro unità.
- I parametri della formula (LUT per unità, ingressi del LUT, bit per blocco di memoria) sono quelli documentati dai vendor per ciascuna famiglia (Tabella 10, Appendice E).
- La conversione non elimina tre limiti: i LUT equivalenti presuppongono unità piene; LUT4, LUT6 e ALUT restano grandezze diverse; il nodo di processo continua a pesare su Fmax e TP. Il rapporto tra unità di vendor diversi dipende comunque dal design: per lo stesso RTL va da 1.43 a 4.29 (Tabella 6).
- Si preferiscono i valori post-route, indicando il tipo di dato quando è dichiarato.
- I lavori con dati discordanti restano inclusi ma sono marcati †.

**SHA-3.** Il confronto usa solo SHA3-256. SHA3-256 e SHA3-512 usano la stessa permutazione: con lo stesso *c*, TP SHA3-512 = TP SHA3-256 × 576 / 1088. Nei dati raccolti *c* è uguale per le due varianti in tutti i lavori tranne Honda et al. [11]: 41 cicli per SHA3-256 e 33 per SHA3-512, perché il blocco è caricato su 64 bit. I lavori che dichiarano solo SHA3-512 sono esclusi (Appendice C), salvo Urbano-Molano & Velasco-Medina [9] (Tabella 4).

**Fronte di Pareto.** Tra i valori pubblicati restano solo i punti non dominati all'interno del proprio gruppo. In area equivalente (§3) il gruppo è definito dall'algoritmo e dal tipo di LUT equivalente (LUT6, LUT4, ALUT), su tutte le famiglie, e l'area è misurata in LUT eq.
- Un gruppo riunisce i punti con stesso metodo (RTL o HLS), stesso algoritmo, stessa famiglia FPGA e stessa unità d'area. Zynq-7000 conta come Artix-7 (stessa logica programmabile).
- Un punto è dominato se un altro punto del gruppo ha area minore o uguale e TP maggiore o uguale, con almeno una delle due differenze stretta.
- I lavori senza TP su messaggi lunghi non sono collocabili sul fronte e sono esclusi (Appendice C).
- Il filtro non si applica alle risintesi sulla xck26, al nostro acceleratore e agli IP commerciali, riportati per intero.

**Confronto diretto.** Tra i punti del fronte, il testo riporta solo quelli che soddisfano i criteri seguenti. Gli altri punti del fronte sono in Appendice B.
1. **Stessa classe del nostro core:** architetture iterative, al più 1 round per ciclo, senza unrolling né pipelining.
2. **Una sola edizione per benchmark ripetuto:** GMU Round 2, che dichiara *c*; Sideris et al. *JCEN* 2024.
3. **Famiglia vicina alla xck26.** Il criterio non si applica ai LUT AMD; per gli altri gruppi:
   - slice AMD: solo 7-series;
   - Intel: solo 28 nm o più recenti (Cyclone V, Stratix V, Arria 10);
   - HLS: famiglia dichiarata, 7-series / 28 nm o più recente.

**Riferimenti standard.** Come riferimenti standard usiamo i benchmark del Cryptographic Engineering Research Group della George Mason University (GMU) e i core dei progettisti.
- I benchmark GMU valutano in modo uniforme i candidati delle competizioni NIST: stessa FPGA e stesso tool per tutti, frequenza ottimizzata automaticamente (strumenti Minerva e Xeda), valori post-route e TP su messaggi lunghi.
- Per Ascon usiamo il Round 2 [1] e i finalisti [2]. Il Round 2 riporta lo stesso RTL su Artix-7, Cyclone 10 LP ed ECP5 (Appendice A di [1]).
- Il benchmark SHA-3 (ePrint 2012/368) è in attesa di lettura (Appendice D).
- I core dei progettisti sono implementazioni di riferimento pubbliche, conformi alla specifica e della stessa classe architetturale del nostro acceleratore (iterativa, 1 round per ciclo). Non sono necessariamente i più efficienti, ma sono verificabili.

**Risintesi sulla xck26.** Tutti i riferimenti disponibili come sorgente sono implementati con Vivado 2025.1.1 sul part `xck26-sfvc784-2LV-c` (KV260), out-of-context, con valori post-route.
- Periodi di clock da 10 a 2.0 ns, per Ascon fino a 1.4 ns. In nessuna passata ci sono violazioni di hold o di larghezza d'impulso del clock.
- **Ascon-Hash256:** ascon-verilog (variante v4, bus a 64 bit, 1 round per ciclo) del progettista R. Primas [32]. Il core è ridotto al solo hash fissando la modalità a `M_HASH256` e collegando a costanti gli ingressi AEAD; permutazione e controllo restano invariati. I FF scendono a 336 già dopo la sintesi, a conferma che il registro della chiave AEAD (128 bit) viene rimosso.
- **SHA-3:** high-speed core del Keccak team (v3.1, 1 round per ciclo) [34], con rate e lunghezza del digest resi parametrici e round, stato e controllo invariati. Verificato in simulazione con GHDL contro `hashlib`, dà 45/45 digest corretti per ciascuna variante.
- **GMU2:** sintetizzato dal Verilog generato pubblicato in BlueLight [33], senza modifiche.

## 6. Ibridi e crypto-agili esistenti

Le soluzioni crypto-agili trovate seguono quattro strade. La più semplice affianca core separati selezionati da un multiplexer: Elomda et al. [46] combinano AES, Ascon e Keccak con un buffer condiviso, ma validano Ascon e Keccak solo in simulazione. Più comune è l'unificazione dentro la stessa famiglia di algoritmi: Crypto-RV [42] unifica SHA-3/SHAKE, SHA-2/SM3 e AES/Haraka, *Unified SHA-3/SHAKE* [44] copre tutte le modalità Keccak, RECO-HCON [5] unisce AEAD e hash di Ascon, RECO-ASCON [4] supporta Hash e Hasha, e ascon-verilog [32] tutte le modalità di SP 800-232. Kundi et al. [28] condividono invece il datapath tra primitive diverse, AES e SHA-3; su Virtex-7 il loro core unificato (1250 slice più 16 BRAM per le tabelle AES) è dominato da un core SHA-3 dedicato della stessa famiglia (S94, 1094 slice; Appendice C). Infine, Ascon-Keccak AEAD [8][47] inserisce la permutazione Keccak dentro la modalità Ascon: usa una sola permutazione e non è un hash duale.

Non è stato trovato un datapath condiviso Keccak-f / Ascon-p per l'hash, con l'algoritmo selezionabile a runtime. L'equivalenza affine tra la S-box di Ascon e il χ di Keccak è dichiarata nella specifica di Ascon [48], ma non risulta sfruttata in hardware.

---

## Appendice A — Incoerenze rilevate

| Fonte | Incoerenza |
|---|---|
| RECO-HCON [5] | Il TP ASIC a 667 MHz (3.16 Gbps) viene attribuito all'FPGA da una survey (arXiv 2304.06222) |
| Choudhary et al. [8] | TP calcolato sull'intero stato (1600 bit), non sul rate |
| Khan et al. [3] | TP misurato su un messaggio fisso di 256 bit |
| Kandi et al. [41] | Ascon-Hash descritto con b = 6 round, contro i 12 della specifica |
| Urbano-Molano & Velasco-Medina [9] | Riduzioni di area incoerenti tra testo e Tab. III |
| Sideris et al. [21] (*Information* 2023) | TP nell'abstract doppio rispetto al testo |
| Abdulsamad & Répás (*Computers* 2026) | Numero di BRAM incoerente tra le tabelle |
| Kaps et al. [18] | r · f / c con il *c* di Tab. 1 (3696 / 2328 cicli) non riproduce il TP dichiarato |
| Gholipour & Mirzakuchaki [12] | r · f / c con r = 1024 dà 4767 Mbps, non i 4670 dichiarati |
| Baldwin et al. [16] | TP per variante in Tab. IV non corrispondenti a r · f / c (8518 Mbps attribuito a Keccak-512) |
| Sundal & Chaves [15] | TP di Tab. I (7.80 Gbps) non corrispondente a r · f / c |
| Sideris et al. [22] (ICM 2020) | Contatore fino a 48 cicli (pipeline a 2 stadi), ma TP dichiarato con 24 |
| Sideris et al. [23] (*JENRS* 2022) | 18 e 14 cicli per 24 round non spiegati; r · f / c = 26112 Mbps contro 25507 dichiarati; il testo indica un aumento dei cicli del 12.85 %, ma passano da 18 a 14 |
| Sideris et al. [22][23][24] | Area in "slice" su FPGA Intel, unità non definita per quel vendor |
| Khan, Lee, Hwang (TRONSHOW 2022) | LUT dichiarati oltre la capacità dei device |

## Appendice B — Punti del fronte non usati per il confronto diretto

Punti non dominati nel proprio gruppo che non soddisfano almeno un criterio di §5. Ultima colonna: criteri non soddisfatti.

**B.1 — AMD, area in LUT**

| ID | Alg. | Lavoro | Famiglia | Architettura | LUT | Fmax (MHz) | c | TP (Mbps) | TP/LUT | Crit. |
|---|---|---|---|---|---|---|---|---|---|---|
| A02 | Ascon-Hash | GMU finalisti, GMU2-x1 [2] | Artix-7 | 1 r/c, include AEAD | 1315 | 253 | n.d. | 1247 | 948.3 | (2) |
| A04 | Ascon-Hash | GMU finalisti, GMU2-x2 [2] | Artix-7 | 2 r/c, include AEAD | 2082 | 220 | n.d. | 2009 | 964.9 | (1)(2) |
| A05 | Ascon-Hash | GMU Round 2, GMU2-v2h [1] | Artix-7 | 2 r/c, include AEAD | 2126 | 234 | 7 | 2139.4* | 1006.3 | (1) |
| A07 | Ascon-Hash | Khan et al. [3] | Virtex-7 | 2 r/c, solo hash | 1290 | 224.56 | 6* | 2395.3* † | 1856.8 | (1) |
| A08 | Ascon-Hash | Khan et al. [3] | Virtex-7 | 4 r/c, solo hash | 2550 | 162.68 | 3* | 3470.5* † | 1361.0 | (1) |

- GMU finalisti: *c* non dichiarato; da TP e Fmax si ricavano 13 (x1) e 7 (x2). Il benchmark usa un device diverso dal Round 2: xc7a100t-2, contro xc7a12t-3.
- † Khan et al.: TP pubblicato su un singolo messaggio di 256 bit (1108.2 / 1488.4 Mbps); vedi Tabella 1.

**B.2 — AMD, area in slice (SHA3-256)**

| ID | Lavoro | Famiglia | Architettura | slice | Fmax (MHz) | c | TP (Mbps) | TP/slice | Crit. |
|---|---|---|---|---|---|---|---|---|---|
| S71 | Kaps et al. [18] | Spartan-3 | compatto, BRAM | 627 | 112.4* | n.d. | 32.5 † | 51.8 | (3) |
| S70 | Kaps et al. [18] | Spartan-3 | compatto, solo logica | 766 | 101.7* | n.d. | 46.2 † | 60.3 | (3) |
| S10 | Honda et al. [11] | Spartan-3 | 1 r/c + interfaccia 64 bit | 3632 | 95.45 | 41 | 2532.9* | 697.4 | (3) |
| S30 | Ioannou et al. [13] | Virtex-4 | 1 r/c, senza pipeline | 2365 | 273 | 24 | 12376.0* | 5233.0 | (3) |
| S75 | Kaps et al. [18] | Virtex-5 | compatto, BRAM | 159 | 247.5* | n.d. | 71.6 † | 450.3 | (3) |
| S74 | Kaps et al. [18] | Virtex-5 | compatto, solo logica | 275 | 259.7* | n.d. | 118.1 † | 429.5 | (3) |
| S42 | Sundal & Chaves [15] | Virtex-5 | ripiegato FF = 4 | 476 | 200 | 96 | 2266.7* | 4761.9 | (3) |
| S90 | Sideris et al. [20] | Virtex-5 | 1 r/c | 868 | 347.49 | 24 | 15752.9* | 18148.5 | (3) |
| S91 | Sideris et al. [20] | Virtex-5 | 2 r/c | 1112 | 203.28 | 12 | 18430.7* | 16574.4 | (1)(3) |
| SA0 | Sideris et al. [21] | Virtex-5 | unrolling + pipelining | 1186 | 272.41 | n.d. | 24699 † | 20825.5 | (1)(2)(3) |
| S72 | Kaps et al. [18] | Spartan-6 | compatto, solo logica | 113 | 202.0* | n.d. | 91.8 † | 812.4 | (3) |
| SD2 | Rao et al. [29] | Spartan-6 | 1 r/c (LUT6 con INIT condiviso) | 1162 | 111.73 | 24 | 5065.1* | 4358.9 | (3) |
| S76 | Kaps et al. [18] | Virtex-6 | compatto, solo logica | 106 | 299.4* | n.d. | 136 † | 1283.0 | (3) |
| S92 | Sideris et al. [20] | Virtex-6 | 1 r/c | 946 | 438.49 | 24 | 19878.2* | 21012.9 | (3) |
| S93 | Sideris et al. [20] | Virtex-6 | 2 r/c | 1287 | 347.84 | 12 | 31537.5* | 24504.7 | (1)(3) |
| S97 | Sideris et al. [20] | Artix-7 | 2 r/c | 1184 | 254.46 | 12 | 23071.0* | 19485.7 | (1) |
| S95 | Sideris et al. [20] | Virtex-7 | 2 r/c | 1375 | 378.73 | 12 | 34338.2* | 24973.2 | (1) |
| SA2 | Sideris et al. [21] | Virtex-7 | unrolling + pipelining | 1452 | 396.28 | n.d. | 35929 † | 24744.5 | (1)(2) |

- † Kaps et al.:
  - Fmax è ricavata dal ritardo massimo dichiarato.
  - r · f / c con il *c* di Tab. 1 non riproduce il TP dichiarato, che è quello usato.
  - Gli autori riportano solo Keccak-256.
  - Memoria esclusa dall'area: 1 BRAM nelle varianti "BRAM".
- Honda et al.: *c* include i cicli di ingresso del messaggio.
- † Sideris et al. [21]: cicli per blocco non dichiarati (circa 12 ricavati dal TP); usato il TP dichiarato.

**B.3 — Intel**

| ID | Alg. | Lavoro | Famiglia | Architettura | Area | Unità | Fmax (MHz) | c | TP (Mbps) | TP/area | Crit. |
|---|---|---|---|---|---|---|---|---|---|---|---|
| G10 | Ascon-Hash | GMU Round 2, GMU2-v1h [1] | Cyclone 10 LP | 1 r/c, include AEAD | 2415 | LE | 175.6 | 13 | 864.5* | 358.0 | (3) |
| G11 | Ascon-Hash | GMU Round 2, GMU2-v2h [1] | Cyclone 10 LP | 2 r/c, include AEAD | 3215 | LE | 134.8 | 7 | 1232.5* | 383.3 | (1)(3) |
| I20 | SHA3-256 | Kaps et al. [18] | Cyclone II | compatto, BRAM | 996 | LE | 182.5* | n.d. | 52.7 † | 52.9 | (3) |
| I21 | SHA3-256 | Kaps et al. [18] | Cyclone II | compatto, solo logica | 6247 | LE | 117.8* | n.d. | 53.5 | 8.6 | (3) |
| I01 | SHA3-256 | Honda et al. [11] | Cyclone III | 1 r/c + interfaccia 64 bit | 5636 | LE | 53.23 | 41 | 1412.5* | 250.6 | (3) |
| I12 | SHA3-256 | Gholipour & Mirzakuchaki [12] | Cyclone III | 1 r/c | 5761 | LE | 137.51 | 24 | 6233.8* † | 1082.1 | (3) |
| I02 | SHA3-256 | Honda et al. [11] | Cyclone IV | 1 r/c + interfaccia 64 bit | 5636 | LE | 51.76 | 41 | 1373.5* | 243.7 | (3) |
| G19 | SHA3-256 | GMU Round 2, SHA3-v1 [1] | Cyclone 10 LP | ripiegato ×8, senza padding | 5417 | LE | 84.5 | 233 | 394.6* | 72.8 | (3) |
| I00 | SHA3-256 | Honda et al. [11] | Arria II | 1 r/c + interfaccia 64 bit | 2980 | ALM | 211.24 | 41 | 5605.6* | 1881.1 | (3) |
| I40 | SHA3-256 | Sideris et al. [22] | Arria 10 | pipeline a 2 stadi | 1422 | slice (n.d.) | 498.62 | 48 | 11302.1* † | 7948.0 | (1) |
| I41 | SHA3-256 | Sideris et al. [23] | Arria 10 | pipeline a 2 stadi | 2682 | slice (n.d.) | 432 | 18 | 26112.0* † | 9736.0 | (1) |
| I42 | SHA3-256 | Sideris et al. [23] | Arria 10 | pipeline a 2 stadi, con FPH-2 | 2764 | slice (n.d.) | 472 | 14 | 36681.1* † | 13271.0 | (1) |
| I04 | SHA3-256 | Honda et al. [11] | Stratix II | 1 r/c + interfaccia 64 bit | 3732 | ALM | 86.96 | 41 | 2307.6* | 618.3 | (3) |
| I05 | SHA3-256 | Honda et al. [11] | Stratix III | 1 r/c + interfaccia 64 bit | 3738 | ALM | 261.85 | 41 | 6948.6* | 1858.9 | (3) |
| I11 | SHA3-256 | Gholipour & Mirzakuchaki [12] | Stratix III | 1 r/c | 4304 | ALUT | 230.57 | 24 | 10452.5* † | 2428.6 | (3) |
| I10 | SHA3-256 | Gholipour & Mirzakuchaki [12] | Stratix III | 3 round in 2 cicli, srotolato | 14402 | ALUT | 212.49 | 16 | 14449.3* † | 1003.3 | (1)(3) |
| I06 | SHA3-256 | Honda et al. [11] | Stratix IV | 1 r/c + interfaccia 64 bit | 3675 | ALM | 278.47 | 41 | 7389.6* | 2010.8 | (3) |

- La Cyclone 10 LP non soddisfa (3): stessa architettura LE della Cyclone IV.
- † Kaps et al. (I20): la Cyclone II non ha RAM distribuita. Memoria esclusa dall'area: 8192 bit.
- † Gholipour & Mirzakuchaki: Keccak pre-FIPS 202 con r = 1024, TP ricalcolato con r = 1088. La versione srotolata non entra nel device Cyclone III.
- † Sideris et al. su Arria 10:
  - Area in "slice", unità non definita su Intel; sintesi Quartus 18.x.
  - [22]: per messaggio singolo *c* = 48, mentre il TP dichiarato usa 24.
  - [23]: 18 e 14 cicli per 24 round non spiegati (Appendice A).

**B.4 — HLS**

| ID | Alg. | Lavoro | Famiglia | Architettura | Area | Unità | FF | Fmax (MHz) | c | TP (Mbps) | TP/area | Crit. |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| H04 | SHA3-256 | Bensalem et al. [31] | Arria 10 | OpenCL, dati in memoria locale (kernel VLU) | 55536* | ALM | n.d. | 312 | n.d. | 22360 † | 402.6 | (1) non verificabile |
| H02 | SHA3-256 | AMD Vitis Security Library [10] | n.d. † | C++, libreria vendor | 44975 | LUT | 36787 | 306.65 † | 1104 | 302.2* | 6.7 | (3) non verificabile |

- † Bensalem et al.:
  - Area dichiarata solo in percentuale: ALM = 13 % × 427 200 ALM dell'Arria 10 GX 1150.
  - TP misurato come dati / tempo del kernel su 10–100 KB, variante SHA-3 non specificata.
  - Memoria esclusa dall'area: 787 M20K.
- † AMD: device non dichiarato (progetto di test configurato per vck190, Versal). Non è dichiarato se il periodo sia stima di sintesi o post-route.

**B.5 — Lattice ECP5**

| ID | Alg. | Lavoro | Architettura | LUT4 | Fmax (MHz) | c | TP (Mbps) | TP/LUT4 | Crit. |
|---|---|---|---|---|---|---|---|---|---|
| L11 | Ascon-Hash | GMU Round 2, GMU2-v2h [1] | 2 r/c, include AEAD | 3764 | 89.2 | 7 | 815.5* | 216.7 | (1) |

## Appendice C — Lavori esclusi

**C.1 — Punti dominati.** 50 punti (17 Ascon-Hash, 33 SHA3-256) sono dominati nel proprio gruppo. Sono elencati nel foglio *Esclusi* di `stato_arte_fpga.xlsx`, con l'ID dei punti che li dominano. I 30 punti in slice e gli 8 punti Intel in LE o ALM tra questi rientrano nel confronto in area equivalente (§3, foglio *Area equivalente*), dove il fronte è ricalcolato. Tra questi:
- RECO-HCON [5] su Artix-7, dominato da A02 e A03;
- il core unificato AES/SHA-3 di Kundi et al. [28] su Virtex-7, dominato da S94.
- tutte le varianti con pipeline a 2 stadi nel round di Athanasiou et al. [17] (Virtex-5, -6, -7).

**C.2 — Esclusi per altri motivi**

| Alg. | Lavoro | Famiglia | Motivo |
|---|---|---|---|
| SHA-3 | Kermiche et al. [14] | Virtex-5 / Virtex-6 | TP solo multi-messaggio (5 messaggi nella pipeline a 5 stadi); *c* per messaggio singolo non dichiarato |
| SHA-3 | Assad et al. [19], pipeline a 2, 3, 4, 6 stadi | Virtex-5 / Virtex-6 | TP multi-messaggio; per messaggio singolo *c* resta 24 con area maggiore della versione a 1 stadio (S80, S81), a sua volta dominata da S90 e S92 |
| SHA-3 | Honda et al. [11], 2/3/4/6 round per ciclo | 14 famiglie | Valori numerici non tabulati, solo grafici |
| SHA-3 | Sideris et al. 2022 (Springer, *Image hashing*) | Arria 10 | Solo da fonte secondaria ([23], Tab. 8); inoltre dominato da I42 |
| SHA-3 | Keccak team v1.2 (tabella eHash) | Cyclone III / Stratix III | Keccak v1.x a 18 round: permutazione diversa da FIPS 202; fonte secondaria |
| SHA-3 | Strömbergson (tabella eHash) | Cyclone III / Stratix III | Keccak a 18 round; fonte primaria non trovata |
| SHA-3 | JRC 2014, *FPGA performances in cryptography* | Stratix V | Kernel OpenCL per attacchi a dizionario; risorse solo stimate dal compilatore |
| SHA-3 | Abdulsamad & Répás (*Computers* 2026) | n.d. | Area solo in percentuale; BRAM incoerenti tra le tabelle |
| SHA-3 | Crypto-RV [42] | UltraScale+ (ZCU102) | Frequenza di funzionamento, non Fmax; TP su messaggi lunghi non dichiarato |
| SHA-3 | *Unified SHA-3/SHAKE* [44] | Virtex-7 | Solo area; TP non dichiarato |
| SHA-3 | Gavrilan et al. [43] | Artix-7 | TP su messaggi lunghi non dichiarato; originale non ancora letto ⏳ |
| SHA-3 | Sravani & Durai [25], Dual-f e Cascade-P | Virtex-7 | Solo SHA3-512, senza Fmax e *c*: TP SHA3-256 non ricalcolabile |
| SHA-3 | AMD Vitis Security Library [10], SHA3-512 | n.d. | Solo SHA3-512; la versione SHA3-256 è in Appendice B.4 (H02) |
| Ascon-Hash | Kandi et al. [41] | Kintex-7 | TP non dichiarato; Ascon-Hash descritto con 6 round |
| Ascon-Hash | Khan, Lee, Hwang (TRONSHOW 2022) | Virtex-7 / Virtex-4 / Spartan-6 | Solo AEAD; LUT dichiarati oltre la capacità dei device |
| Ascon-Hash | Alharbi et al. (*IEEE Access* 2024) | 7-series | Solo AEAD |
| Ascon-Hash | Raphael et al. (*Sensors* 2025) | – | Ascon in software su Arduino |

## Appendice D — Fonti in attesa ⏳

| Fonte | Dati mancanti | Perché serve |
|---|---|---|
| Gaj et al., ePrint 2012/368 | Keccak-256 su Altera (ALUT; Stratix III/IV, Cyclone) e Xilinx (slice) | Benchmark canonico SHA-3; PDF non leggibile per intero dal web |
| Wong et al. [26] | Le altre 4 varianti (871 / 1393 / 2145 / 1416 slice, secondo Sideris et al. 2024) | La variante a 871 slice potrebbe stare sul fronte Virtex-6 a bassa area |
| El Moumni et al. [27] | Varianti Virtex-5 e a 12 cicli | Possibili punti sul fronte Virtex-5 |
| Homsirikamol & Gaj [45] | Area, Fmax e cicli delle versioni HLS e RTL di Keccak | Riga HLS su Virtex-6 |
| Jacinto et al. (MWSCAS 2017) | Area (LUT / slice) e Fmax su Zynq-7000 | Riga HLS su Zynq-7000 |
| Core compatti citati da Sundal & Chaves (Tab. I): Jungk, San & At, Winderickx, Pereira, Akin | Valori primari (oggi solo da fonte secondaria) | Potrebbero spostare il fronte Virtex-5 a bassa area |
| Gavrilan et al. [43] | Lettura dell'originale | Verifica dell'esclusione |
| GMU ATHENa, sorgenti RTL SHA-3 (Round 3) | Sorgenti momentaneamente non disponibili | Risintesi sulla xck26 |

## Appendice E — Fonti

| # | Riferimento | Stato |
|---|---|---|
| [1] | K. Mohajerani et al., *FPGA Benchmarking of Round 2 Candidates in the NIST Lightweight Cryptography Standardization Process*, ePrint 2020/1207 | ✔ |
| [2] | K. Mohajerani et al., *SCA Evaluation and Benchmarking of Finalists in the NIST LWC Standardization Process*, ePrint 2023/484 | ✔ |
| [3] | S. Khan et al., *Area–Time Efficient Implementation of NIST Lightweight Hash Functions Targeting IoT Applications*, IEEE IoT-J 10(9), 2023 | ✔ |
| [4] | M. El-Hadedy et al., *RECO-ASCON: Reconfigurable ASCON hash functions for IoT applications*, Integration 93, 2023 | ✔ |
| [5] | X. Wei et al., *RECO-HCON: A High-Throughput Reconfigurable Compact ASCON Processor for Trusted IoT*, IEEE SOCC 2022 | ✔ |
| [6] | B. Rezvani, F. Coleman, S. Sachin, W. Diehl, *Hardware Implementations of NIST Lightweight Cryptographic Candidates: A First Look*, ePrint 2019/824 (rev. 2020) | ✔ |
| [7] | S. Kerckhof et al., *Compact FPGA Implementations of the Five SHA-3 Finalists*, CARDIS 2011 | ✔ |
| [8] | R. Choudhary et al., *ASCON-KECCAK AEAD: A Novel Hardware Architecture for Cryptographic Processing*, TechRxiv, 2026 (preprint) | ✔ |
| [9] | F. A. Urbano-Molano, J. Velasco-Medina, *SHA-3 Implementation for Post-Quantum Cryptography using High-Level Synthesis*, SPL 2023 | ✔ |
| [10] | AMD, *Vitis Security Library — SHA-3*, docs v2020.1 / v2026.1 | ✔ |
| [11] | T. Honda, H. Guntur, A. Satoh, *FPGA Implementation of New Standard Hash Function Keccak*, IEEE GCCE 2014, pp. 275–279 | ✔ |
| [12] | A. Gholipour, S. Mirzakuchaki, *Throughput Optimum Architecture of KECCAK Hash Function*, IJCEE 4(6), 2012 | ✔ |
| [13] | L. Ioannou, H. E. Michail, A. G. Voyiatzis, *High Performance Pipelined FPGA Implementation of the SHA-3 Hash Algorithm*, MECO 2015, pp. 68–71 | ✔ |
| [14] | A. Kermiche, M. Saoudi, A. Drouiche, *High throughput pipelined implementation of SHA3 hash algorithm on FPGA*, J. Cryptogr. Eng. 15:15, 2025 | ✔ |
| [15] | M. Sundal, R. Chaves, *Efficient FPGA Implementation of the SHA-3 Hash Function*, IEEE ISVLSI 2017 | ✔ |
| [16] | B. Baldwin et al., *FPGA Implementations of the Round Two SHA-3 Candidates*, FPL 2010 | ✔ |
| [17] | G. S. Athanasiou, G.-P. Makkas, G. Theodoridis, *High Throughput Pipelined FPGA Implementation of the New SHA-3 Cryptographic Hash Algorithm*, ISCCSP 2014, pp. 538–541 | ✔ |
| [18] | J.-P. Kaps et al., *Lightweight Implementations of SHA-3 Finalists on FPGAs* (GMU; sede e anno non riportati nel PDF) | ✔ |
| [19] | F. Assad, M. Fettach, F. El Otmani, A. Tragha, *High-performance FPGA implementation of the secure hash algorithm 3 for single and multi-message processing*, IJECE 12(2):1324–1333, 2022 | ✔ |
| [20] | A. Sideris, T. Sanida, M. Dasygenis, *Hardware acceleration design of the SHA-3 for high throughput and low area on FPGA*, J. Cryptogr. Eng. 14:193–205, 2024 | ✔ |
| [21] | A. Sideris, T. Sanida, M. Dasygenis, *A Novel Hardware Architecture for Enhancing the Keccak Hash Function in FPGA Devices*, Information 14(9):475, 2023 | ✔ |
| [22] | A. Sideris, T. Sanida, M. Dasygenis, *High Throughput Pipelined Implementation of the SHA-3 Cryptoprocessor*, ICM 2020 | ✔ |
| [23] | A. Sideris et al., *Acceleration of Image Processing with SHA-3 (Keccak) Algorithm using FPGA*, JENRS 1(7):20–28, 2022 | ✔ |
| [24] | A. Sideris, T. Sanida, M. Dasygenis, *High Throughput Implementation of the Keccak Hash Function Using the Nios-II Processor*, Technologies 8(1):15, 2020 | ✔ |
| [25] | M. M. Sravani, S. A. Durai, *On Efficiency Enhancement of SHA-3 for FPGA-Based Multimodal Biometric Authentication*, IEEE TVLSI, 2022 | ✔ |
| [26] | M. M. Wong, J. Haj-Yahya, S. Sau, A. Chattopadhyay, *A New High Throughput and Area Efficient SHA-3 Implementation*, ISCAS 2018 | ✔ parziale |
| [27] | S. El Moumni, M. Fettach, A. Tragha, *High throughput implementation of SHA3 hash algorithm on FPGA*, Microelectronics J. 93:104615, 2019 | ✔ parziale |
| [28] | D. Kundi et al., *Resource-Shared Crypto-Coprocessor of AES Enc/Dec With SHA-3*, IEEE TCAS-I 67(12), 2020 | ✔ |
| [29] | M. Rao, T. Newe, I. Grout, *Secure Hash Algorithm-3 (SHA-3) implementation on Xilinx FPGAs, Suitable for IoT Applications*, IJSSIS, 2019 | ✔ |
| [30] | A. Maache, A. Kalache, *Design and Implementation of a flexible Multi-purpose Cryptographic System on low cost FPGA*, IJECES 14(1):45–58, 2023 | ✔ |
| [31] | H. Bensalem, Y. Blaquière, Y. Savaria, *An Efficient OpenCL-Based Implementation of a SHA-3 Co-Processor on an FPGA-Centric Platform*, IEEE TCAS-II 70(3):1144–1148, 2023 | ✔ |
| [32] | R. Primas, *ascon-verilog* (SP 800-232), github.com/rprimas/ascon-verilog | ✔ |
| [33] | K. Mohajerani, *BlueLight* (Bluespec LWC implementations), github.com/kammoh/bluelight | ✔ |
| [34] | Keccak team, *Keccak hardware implementations* v3.1 (high-speed core) | ✔ |
| [35] | Questo lavoro: ascon-sha3-hybrid-hls (design b04: LOG-015, LOG-016; report in `results/hls/b04/` e `results/fmax/b04/`) | ✔ |
| [36] | CAST Inc., *SHA-3 Secure Hash Crypto Engine*, product brief AMD / Intel | ✔ |
| [37] | CAST Inc., *ASCON-F*, implementation results | ✔ |
| [38] | Xiphera, *XIP3030C Compact SHA-3*, pagine prodotto Lattice e Microchip | ✔ |
| [39] | Xiphera, *XIP2201B Balanced Ascon*, pagina prodotto Lattice | ✔ |
| [40] | C. Rubattu, A. Ledda, F. Ratto, C. Jugade, D. Goswami, F. Palumbo, *Integrating FPGA-Based Acceleration in Industrial Motion Control System*, IEEE OJIES 6, 2025 | ✔ |
| [41] | A. Kandi et al., *Side-Channel and Fault Resistant ASCON Implementation*, IEEE ISVLSI 2024 (ePrint 2024/984) | ✔ |
| [42] | A. K. Pham et al., *Crypto-RV: High-Efficiency FPGA-Based RISC-V Cryptographic Co-Processor for IoT Security*, arXiv 2602.04415, 2026 | ✔ |
| [43] | I. Gavrilan et al., *Impeccable Keccak: Towards Fault Resilient SPHINCS+ Implementations*, TCHES 2024(2) | ⏳ |
| [44] | *Lightweight Unified Sha-3/Shake Architecture with a Fault-Resilient State*, arXiv 2512.03616, 2025 | ✔ |
| [45] | E. Homsirikamol, K. Gaj, *Hardware Benchmarking of Cryptographic Algorithms Using High-Level Synthesis Tools: The SHA-3 Contest Case Study*, ARC 2015 | ✔ parziale |
| [46] | M. Elomda et al., *Crypto-Agile FPGA Architecture with Single-Cycle Switching for OFDM-Based Vehicular Networks*, Signals 7(2), 2026 | ✔ |
| [47] | S. Müller, *Ascon-Keccak AEAD Algorithm*, ePrint 2024/858 | ✔ |
| [48] | C. Dobraunig et al., *Ascon v1.2: Lightweight Authenticated Encryption and Hashing*, J. Cryptology 34, 2021 | ✔ |
| [49] | AMD (Xilinx), *Spartan-3 FPGA Family Data Sheet*, DS099 (v3.1), 2013 — CLB di 4 slice, 8 logic cell (LUT4 + FF) per CLB; blocchi RAM da 18 Kbit (K = 1024) | ✔ |
| [50] | AMD (Xilinx), *Virtex-4 FPGA User Guide*, UG070 (v2.6), 2008, cap. 5 — 2 LUT4 e 2 elementi di memoria per slice | ✔ |
| [51] | AMD (Xilinx), *Virtex-5 Family Overview*, DS100 (v5.0), 2009, Tab. 1 note 1 e 3 — 4 LUT6 e 4 FF per slice; blocchi RAM da 36 Kbit | ✔ |
| [52] | AMD (Xilinx), *Spartan-6 Family Overview*, DS160 — 4 LUT6 e 8 FF per slice; blocchi RAM da 18 Kbit | ✔ |
| [53] | AMD (Xilinx), *Virtex-6 Family Overview*, DS150 — 4 LUT6 e 8 FF per slice | ✔ |
| [54] | AMD, *7 Series FPGAs Configurable Logic Block User Guide*, UG474 (v1.9), 2025 — 4 LUT6 e 8 FF per slice, 2 slice per CLB | ✔ |
| [55] | AMD, *UltraScale Architecture Configurable Logic Block User Guide*, UG574 (v1.6), 2025 — 1 slice per CLB, 8 LUT6 e 16 FF | ✔ |
| [56] | Altera (Intel), *Cyclone IV Device Handbook*, vol. 1, cap. 2 — LE = LUT a 4 ingressi + 1 registro | ✔ |
| [57] | Intel, *Cyclone 10 LP Core Fabric and General Purpose I/Os Handbook* (683777), 2023 | ✔ |
| [58] | Intel, *Quartus Prime Standard Edition User Guide: Design Optimization* (683230), 2018, §7.5.2 — 2 ALUT per ALM, qualsiasi funzione fino a 6 ingressi | ✔ |
| [59] | Intel, *Arria 10 Core Fabric and General Purpose I/Os Handbook* (683461), 2025 — ALM con 4 registri; blocchi M20K | ✔ |
| – | GMU ATHENa, sorgenti RTL SHA-3 (Round 3) | ⏳ |
