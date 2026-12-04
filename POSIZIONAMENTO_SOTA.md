# Posizionamento rispetto allo stato dell'arte

Acceleratori hardware su FPGA per **Ascon-Hash256** (NIST SP 800-232) e **SHA3-256** (FIPS 202), confrontati con il nostro acceleratore ibrido e con le sue varianti standalone.

*Stato al 4 dicembre 2026 · nostro acceleratore ai design b04 (LOG-015, LOG-016) e B-13 S2 (LOG-017) · dati completi in `STATO_ARTE_FPGA.xlsx`*

Il documento riporta solo il sottoinsieme di lavori scelto per il confronto diretto (§1.3). `STATO_ARTE_FPGA.xlsx` contiene tutti i lavori raccolti, con tutte le metriche, le formule e le note di cella: fronti di Pareto completi, punti dominati, esclusi e area equivalente di ogni lavoro. Gli ID delle tabelle (A09, S96, K11, …) sono quelli dell'Excel; i numeri tra parentesi quadre rimandano al foglio *Fonti* e alla bibliografia in fondo.

---

## 1. Legenda e metodo

### 1.1 Simboli

- `*` valore **calcolato da noi** (TP = r · f / c, Fmax = 1000 / T, rapporti), non dichiarato dagli autori. Nell'Excel corrisponde allo sfondo giallo.
- † dato da usare **con cautela**; il motivo è nella nota sotto la tabella.
- n.d. dato **non dichiarato** dalla fonte.
- ⏳ dato **da aggiornare**.
- **r/c** round per ciclo; ***c*** cicli per blocco; **TP** throughput su messaggi lunghi.

### 1.2 Definizioni

- **Rate *r*:** bit di messaggio per blocco: 64 per Ascon-Hash256, 1088 per SHA3-256.
- **Cicli per blocco *c*:** cicli tra l'assorbimento di due blocchi consecutivi dello stesso messaggio, a regime.
- **TP** = r · f / c, con *f* = Fmax (definizione dei benchmark GMU). Se *f* o *c* non sono dichiarati si usa il TP dichiarato.
- **Fmax:** frequenza massima con timing rispettato. Per i nostri design e per le risintesi è post-route, out-of-context (OOC), cercata in Vivado.
- **Unità d'area:** LUT (LUT6 AMD); slice (7-series: 4 LUT6 e 8 FF); CLB (UltraScale+, = una slice da 8 LUT6 e 16 FF); ALM e LE (Intel); LUT4 (Lattice, Microchip).
- **TP/area** in kbps per unità d'area, confrontabile solo tra lavori con la stessa unità. La memoria a blocchi non entra in TP/LUT.
- **Area equivalente** (formula (10) di Rubattu et al. [40]): area eq. = s + b_mem / (2^in · lut_s), nell'unità della famiglia, con la memoria a blocchi convertita in LUT-RAM. **LUT6 eq.** = area eq. · lut_s. Parametri *lut_s* e *in* dai documenti dei vendor (foglio *Parametri vendor*). LUT6 eq. presuppone unità piene ed è un limite superiore: si usa per confrontare i lavori che dichiarano solo slice con il nostro acceleratore, convertito anch'esso a partire dai CLB.

### 1.3 Quali lavori sono nel testo

Tra i valori pubblicati restano solo i punti non dominati nel proprio gruppo (stesso metodo RTL/HLS, algoritmo, famiglia e unità d'area). Tra questi, il testo riporta solo quelli che soddisfano i criteri di **confronto diretto** (colonna *Confronto diretto* nell'Excel):
1. **stessa classe del nostro core:** architetture iterative, al più 1 round per ciclo, senza unrolling né pipelining;
2. **una sola edizione per benchmark ripetuto:** GMU Round 2 [1], che dichiara *c*; Sideris et al. solo *JCEN* 2024 [20];
3. **famiglia vicina alla xck26:** slice AMD solo 7-series; Intel solo 28 nm o più recenti; HLS con famiglia dichiarata, 7-series o più recente. Non si applica ai lavori AMD in LUT.

Sono sempre riportati per intero, senza filtro: le risintesi dei core di riferimento sulla xck26 e il nostro acceleratore. Gli altri vendor (Intel, Lattice) e gli IP commerciali compaiono come contesto, perché le loro unità d'area non sono confrontabili con i LUT6 AMD.

### 1.4 Riferimenti misurati da noi sulla xck26

I core di riferimento disponibili come sorgente sono risintetizzati con Vivado 2025.1.1 sulla `xck26-sfvc784-2LV-c` (KV260), out-of-context, post-route:
- **ascon-verilog** [32] del progettista R. Primas (variante v4, 1 r/c), ridotto al solo hash;
- **GMU2 Ascon-128** [33] (BlueLight), con AEAD, senza modifiche;
- **Keccak team high-speed core v3.1** [34] (1 r/c), con rate e digest parametrici; padding a carico dell'host.

Il nostro acceleratore usa lo stesso part e lo stesso metodo: Vitis HLS 2025.1 con clock target 10 ns, Fmax cercata in Vivado a bisezione (risoluzione 5 MHz), *c* dalla co-simulazione RTL di throughput. Versione `ib`: AXI4-Stream con parametri nel primo beat, nessun registro AXI4-Lite.

---

## 2. Ascon-Hash256

### 2.1 Core sulla xck26

**Tabella 1 — Ascon-Hash256 sulla xck26 (post-route OOC, alla Fmax)**

| ID | Core | LUT | FF | CLB | RAMB18 | Fmax (MHz) | c | TP (Mbps) | TP/LUT (kbps) | LUT6 eq. | TP/LUT6 eq. (kbps) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| K01 | ascon-verilog v4, solo hash [32] | 1330 | 336 | 192 | 0 | 547.3 | 13 | 2694.4* | 2025.9 | 1536 | 1754.2 |
| K02 | GMU2 Ascon-128 x1, con AEAD [33] | 1327 | 839 | 203 | 0 | 535.3 † | 13 | 2635.3* | 1985.9 | 1624 | 1622.7 |
| K05 | Nostro: Ascon standalone (b04) | 1036 | 1219 | 198 | 4 | 390 | 24 | 1040.0* | 1003.9 | 2736 | 380.1 |
| K08 | Nostro: ibrido b04, modo Ascon | 3468 | 3078 | 744 | 0 | 310 | 449 | 44.2* | 12.7 | 5952 | 7.4 |
| **K12** | **Nostro: ibrido B-13 S2, modo Ascon** | **5495** | **3614** | **969** | **0** | **310** | **13** | **1526.2*** | **277.7** | **7752** | **196.9** |

- † GMU2: ricerca fermata a 1.8 ns con slack appena negativo (−0.068 ns); include l'AEAD.
- ascon-verilog: percorso critico nella logica di controllo (FSM → contatore), non nella permutazione; *c* = 13 dai cicli pubblicati dal progettista.
- K05: le 4 RAMB18 (2 RAMB36, 73 728 bit) valgono 1152 LUT6 eq., quasi quanto la logica; senza memoria il TP/LUT6 eq. sarebbe 656.6 kbps. *c* = 24 (23.9 nella cosim della ricerca di Fmax).
- K08 e K12: l'area dell'ibrido serve anche SHA3-256 ed è contata per intero in entrambe le modalità.

### 2.2 Letteratura AMD in LUT

**Tabella 2 — Confronto diretto, AMD con area in LUT**

| ID | Lavoro | Famiglia | Architettura | LUT | FF | Fmax (MHz) | c | TP (Mbps) | TP/LUT (kbps) |
|---|---|---|---|---|---|---|---|---|---|
| A09 | Rezvani et al. [6] | Spartan-6 | 1 r/c, include AEAD | 2188 | n.d. | 158.9 | 15 | 678.0* | 309.9 |
| A01 | RECO-ASCON [4] | Artix-7 | Hash + Hasha | 1083 | 681 | 200 † | 25 | 512.0* | 472.8 |
| A03 | GMU Round 2, GMU2-v1h [1] | Artix-7 | 1 r/c, include AEAD | 1375 | 862 | 276 | 13 | 1358.8* | 988.2 |
| A06 | Khan et al. [3] | Virtex-7 | 1 r/c, solo hash | 773 | n.d. | 272.03 | 12* | 1450.8* † | 1876.9 |

- † RECO-ASCON: 200 MHz è la frequenza di funzionamento sulla PYNQ, non un'Fmax.
- † Khan et al.: il TP pubblicato (697.5 Mbps) è su un singolo messaggio di 256 bit; *c* ricavato dalla formula di latenza degli autori.
- Nessun lavoro AMD su Ascon-Hash dichiara l'area in slice, e non risultano implementazioni HLS di Ascon-Hash.

### 2.3 Altri vendor e IP commerciali (contesto)

**Tabella 3 — Ascon-Hash fuori da AMD-LUT**

| ID | Lavoro | Famiglia | Architettura | Area | Fmax (MHz) | c | TP (Mbps) | TP/area (kbps) |
|---|---|---|---|---|---|---|---|---|
| A20 | Rezvani et al. [6] | Intel Cyclone V | 1 r/c, include AEAD | 1064 ALM (2128 ALUT eq.) | 210.5 | 15 | 898.1* | 844.1 /ALM |
| L10 | GMU Round 2, GMU2-v1h [1] | Lattice ECP5 | 1 r/c, include AEAD | 2928 LUT4 | 110.1 | 13 | 542.0* | 185.1 /LUT4 |
| C13 | CAST ASCON-F [37] | AMD UltraScale+ | AEAD + Hash | 1211 LUT | 900 (vendor) | – | 4770.0* | 3938.9 /LUT |

- CAST ASCON-F: dato di datasheet, non peer-reviewed; *f* è la frequenza dichiarata dal vendor, TP = 5.3 bit/ciclo × f, esclusi padding e inizializzazione.
- Lo stesso RTL GMU2-v1h su Artix-7, Cyclone 10 LP ed ECP5 dà rapporti d'area e di TP diversi da design a design (Excel, foglio *Altre architetture*): non esiste un fattore di conversione unico tra vendor.

### 2.4 Posizione dei nostri design (Ascon-Hash256)

- **b04.** L'ibrido in modo Ascon (K08) è lontano da tutti i riferimenti: 449 cicli per blocco contro 13, TP/LUT 12.7 contro 2025.9 kbps di ascon-verilog. Anche l'Ascon standalone b04 (K05) è dominato in area equivalente da K01 e K02, per la memoria e per i 24 cicli per blocco.
- **B-13 S2.** Con un round per ciclo l'ibrido scende a 13 cicli per blocco, come ascon-verilog e GMU2, e passa a 1526.2 Mbps (× 34.5 rispetto a b04*). Il TP resta al 57 %* di ascon-verilog per la Fmax (310 contro 547 MHz), che in S2 è limitata dalla logica di controllo (B-15).
- **In area equivalente** S2 in modo Ascon (7752 LUT6 eq., 196.9 kbps/LUT6 eq.) è dominato da K01 e K02, come i design b04.
- **In area il confronto con un core solo Ascon penalizza l'ibrido:** i suoi 5495 LUT servono anche SHA3-256. Il confronto equo è con la coppia di core dedicati (§4).
- Rispetto alla letteratura AMD in LUT, S2 in modo Ascon ha TP più alto di tutti i lavori della Tabella 2 (1526.2 contro al più 1450.8 Mbps), ma TP/LUT inferiore, sempre per l'area condivisa.

---

## 3. SHA3-256

### 3.1 Core sulla xck26

**Tabella 4 — SHA3-256 sulla xck26 (post-route OOC, alla Fmax)**

| ID | Core | LUT | FF | CLB | Fmax (MHz) | c | TP (Mbps) | TP/LUT (kbps) | LUT6 eq. | TP/LUT6 eq. (kbps) |
|---|---|---|---|---|---|---|---|---|---|---|
| K03 | Keccak team high-speed v3.1 [34] | 4444 | 2708 | 655 | 401.6 | 24 | 18205.9* | 4096.7 | 5240 | 3474.4 |
| K06 | Nostro: SHA-3 standalone (b04) | 2456 | 2466 | 511 | 370 | 3266 | 123.3* | 50.2 | 4088 | 30.2 |
| K07 | Nostro: ibrido b04, modo SHA3-256 | 3468 | 3078 | 744 | 310 | 3290 | 102.5* | 29.6 | 5952 | 17.2 |
| **K11** | **Nostro: ibrido B-13 S2, modo SHA3-256** | **5495** | **3614** | **969** | **310** | **25** | **13491.2*** | **2455.2** | **7752** | **1740.4** |

- Keccak team: il timing non chiude da 2.5 ns in giù, l'Fmax è il miglior valore stimato tra le passate; percorso critico in un round della permutazione. Il padding è a carico dell'host, mentre i nostri design lo fanno in hardware.
- Nessuna memoria a blocchi in queste righe: LUT6 eq. = CLB × 8. Il riempimento delle CLB (LUT / (CLB × 8)) è 84.8 % per K03, tra 58 % e 60 % per b04 e 70.9 % per B-13 S2: un netlist HLS occupa le CLB in modo meno denso, e in LUT6 eq. questo pesa.

### 3.2 Letteratura AMD in LUT e HLS

**Tabella 5 — Confronto diretto, AMD con area in LUT (RTL e HLS)**

| ID | Lavoro | Famiglia | Architettura | LUT | FF | Fmax (MHz) | c | TP (Mbps) | TP/LUT (kbps) |
|---|---|---|---|---|---|---|---|---|---|
| S01 | Kerckhof et al. [7] | Virtex-6 | compatto, per lane | 519 | 429 | 250 | 2137 | 127.3* † | 245.2 |
| S02 | GMU Round 2, SHA3-v1 [1] | Artix-7 | ripiegato ×8, senza padding | 1263 | 277 | 195 | 233 | 910.6* | 720.9 |
| S03 | Choudhary et al. [8] | Artix-7 | 1 r/c, solo permutazione | 2970 | 1607 | 244.31 | 25* | 10632.4* † | 3579.9 |
| S04 | Choudhary et al. [8] | Kintex-7 | 1 r/c, solo permutazione | 2970 | 1607 | 313.47 | 25* | 13642.2* † | 4593.3 |
| H01 | Urbano-Molano & Velasco-Medina [9] | Virtex-7 | HLS (C) | 6234 | 2597 | 162.31 | 49 | 3603.9* † | 578.1 |

- † Kerckhof et al.: post-route non dichiarato; Fmax con l'opzione di sintesi "area".
- † Choudhary et al.: sola permutazione Keccak-p[1600,24] dentro un AEAD Ascon-Keccak, senza padding né I/O; *c* ricavato dal TP dichiarato.
- † Urbano-Molano & Velasco-Medina: gli autori dichiarano solo SHA3-512; *c* di SHA3-256 assunto uguale (49 cicli). Per Keccak su Virtex-6 un core RTL scritto a mano supera la stessa architettura in HLS di 1.84 volte in throughput/area [45].

### 3.3 Letteratura AMD in slice, in area equivalente

Gran parte della letteratura SHA-3 dichiara solo slice. Convertiti in LUT6 eq. con la formula (10), questi lavori si confrontano con i core sulla xck26 convertiti dai CLB con la stessa ipotesi. Sono riportati i punti del fronte in LUT6 eq. che soddisfano il criterio (1); il criterio sulla famiglia non si applica, perché la conversione serve proprio a confrontare famiglie diverse.

**Tabella 6 — SHA3-256, lavori AMD in slice convertiti in LUT6 eq.**

| ID | Lavoro | Famiglia | Architettura | slice | LUT6 eq. | Fmax (MHz) | c | TP (Mbps) | TP/LUT6 eq. (kbps) |
|---|---|---|---|---|---|---|---|---|---|
| S42 | Sundal & Chaves [15] | Virtex-5 | ripiegato, FF = 4 | 476 | 1904 | 200 | 96 | 2266.7* | 1190.5 |
| S90 | Sideris et al. [20] | Virtex-5 | 1 r/c | 868 | 3472 | 347.49 | 24 | 15752.9* | 4537.1 |
| S76 | Kaps et al. [18] | Virtex-6 | compatto, solo logica | 106 | 424 | 299.4* | n.d. | 136.0 † | 320.8 |
| S92 | Sideris et al. [20] | Virtex-6 | 1 r/c | 946 | 3784 | 438.49 | 24 | 19878.2* | 5253.2 |
| S96 | Sideris et al. [20] | Artix-7 | 1 r/c | 902 | 3608 | 397.41 | 24 | 18015.9* | 4993.3 |
| S94 | Sideris et al. [20] | Virtex-7 | 1 r/c | 1094 | 4376 | 498.27 | 24 | 22588.2* | 5161.8 |

- Sideris et al. [20]: device e tipo di dato (sintesi o post-route) non dichiarati.
- † Kaps et al.: TP dichiarato, *c* non dichiarato.
- L'area equivalente non normalizza la tecnologia: un Virtex-5 (65 nm) e la xck26 (16 nm) restano diversi anche a parità di LUT6 eq.
- Sulle 7-series il confronto diretto in slice comprende anche Rao et al. [29] (SD3, Kintex-7, 1185 slice, 9663.7* Mbps), dominato in LUT6 eq. da S96 e S94.

### 3.4 Altri vendor e IP commerciali (contesto)

**Tabella 7 — SHA3-256 fuori da AMD**

| ID | Lavoro | Famiglia | Architettura | Area | Fmax (MHz) | c | TP (Mbps) | TP/area (kbps) |
|---|---|---|---|---|---|---|---|---|
| I03 | Honda et al. [11] | Intel Cyclone V | 1 r/c + interfaccia 64 bit | 2679 ALM | 60.11 | 41 | 1595.1* | 595.4 /ALM |
| I30 | Maache & Kalache [30] | Intel Cyclone V | 1 r/c, ingresso 128 bit/ciclo | 3415 ALM | 271.69 | n.d. | 11000 † | 3221.1 /ALM |
| I07 | Honda et al. [11] | Intel Stratix V | 1 r/c + interfaccia 64 bit | 3647 ALM | 328.62 | 41 | 8720.5* | 2391.1 /ALM |
| L20 | GMU Round 2, SHA3-v1 [1] | Lattice ECP5 | ripiegato ×8, senza padding | 1804 LUT4 | 90.3 | 233 | 421.7* | 233.7 /LUT4 |
| C03 | CAST SHA-3 [36] | AMD UltraScale+ | 64 bit, 1 r/c, 1 buffer | 4808 LUT | 375 (vendor) | n.d. | n.d. | n.d. |

- Honda et al.: *c* include i cicli di ingresso del messaggio (41 per r = 1088).
- † Maache & Kalache: *c* non dichiarato, usato il TP dichiarato; core Keccak dentro un sistema AES + Keccak.
- CAST SHA-3: dato di datasheet; il vendor non dichiara i cicli per blocco, quindi il TP non è calcolabile.

### 3.5 Posizione dei nostri design (SHA3-256)

- **b04.** L'ibrido in modo SHA3-256 (K07) e lo standalone (K06) fanno più di 3000 cicli per blocco: TP/LUT6 eq. tra 17 e 30 kbps, contro 4537–5253 dei core 1 r/c della Tabella 6, cioè un distacco di 150–300 volte. Entrambi sono dominati anche dal core ripiegato di Sundal & Chaves (S42).
- **B-13 S2.** Con 25 cicli per blocco l'ibrido arriva a 13491.2 Mbps (× 132 rispetto a b04) e a 2455.2 kbps/LUT, il 60 %* del TP/LUT del core del Keccak team (K03). Il TP è il 74 %* di K03: lo scarto viene dalla Fmax (310 contro 401.6 MHz), limitata dalla logica di controllo, non dal round (B-15).
- **In area equivalente** S2 (7752 LUT6 eq., 1740.4 kbps/LUT6 eq.) è dominato da K03 e da tutti i core 1 r/c della Tabella 6 (S90, S92, S94, S96), che hanno meno LUT6 eq. e più TP. Il distacco in TP/LUT6 eq. è di 2.6–3.0 volte*, contro 1.3–1.5 volte* per K03: pesano la Fmax e il riempimento più basso delle CLB (70.9 % contro 84.8 %). S2 supera invece in TP e in TP/LUT6 eq. i core ripiegati e compatti (S42, S76), che restano più piccoli.
- Rispetto alla letteratura AMD in LUT (Tabella 5), S2 è superato in TP/LUT solo dalla sola permutazione di Choudhary et al. (S03, S04), e in TP solo da S04 (13642.2* Mbps su Kintex-7). Quel lavoro non include padding, I/O né Ascon.

---

## 4. Ibrido contro standalone: il costo della crypto-agilità

L'ibrido offre i due algoritmi con un solo datapath. Il confronto equo non è con un core che fa un solo algoritmo, ma con la **coppia di core dedicati** che offre le stesse funzioni.

**Tabella 8 — Ibrido contro coppia di core dedicati**

| Confronto | Area ibrido | Area coppia | Δ area* | TP ibrido / dedicato, SHA3-256* | TP ibrido / dedicato, Ascon* |
|---|---|---|---|---|---|
| b04: ibrido contro le nostre standalone b04 | 3468 LUT · 5952 LUT6 eq. | 3492 LUT · 6824 LUT6 eq. | −0.7 % LUT · −12.8 % LUT6 eq. | 0.83 | 0.04 |
| B-13 S2: ibrido contro core RTL di riferimento (K03 + K01) | 5495 LUT · 7752 LUT6 eq. | 5774 LUT · 6776 LUT6 eq. | −4.8 % LUT · +14.4 % LUT6 eq. | 0.74 | 0.57 |

- **b04:** la condivisione fa risparmiare area in LUT6 eq., ma il ramo Ascon dell'ibrido passa per il datapath di Keccak (449 cicli contro 24): l'ibrido non è giustificato in throughput/area.
- **B-13 S2:** l'ibrido usa il 4.8 % di LUT in meno della coppia ascon-verilog + Keccak team, con interfaccia AXI-Stream e padding in hardware inclusi, e raggiunge il 74 % e il 57 % del loro TP. In LUT6 eq. è invece il 14.4 % più grande: il netlist HLS riempie le CLB al 70.9 %, la coppia RTL all'85.2 %*. Il χ è un unico blocco combinatorio condiviso; il costo dell'agilità nel round è lo strato lineare di Ascon e due mux sulla riga 0 dello stato (`OTTIMIZZAZIONI_LOGICHE.md`, B-13).
- **Manca il confronto alla pari:** le nostre standalone sono ancora alla struttura b04. Con la stessa architettura B-13 (B-17) il confronto ibrido contro standalone isolerà il costo della condivisione a parità di metodo HLS.
- **Limite dichiarato:** se servono i due algoritmi contemporaneamente, due core affiancati offrono il doppio del throughput aggregato.

**Ibridi e crypto-agili in letteratura.** Le soluzioni trovate seguono quattro strade:
- core separati selezionati da un multiplexer: Elomda et al. [46] (AES, Ascon, Keccak con buffer condiviso; Ascon e Keccak validati solo in simulazione);
- unificazione dentro la stessa famiglia di algoritmi: Crypto-RV [42], *Unified SHA-3/SHAKE* [44], RECO-HCON [5], RECO-ASCON [4], ascon-verilog [32];
- datapath condiviso tra primitive diverse: Kundi et al. [28], AES + SHA-3; su Virtex-7 il loro core unificato (1250 slice più 16 BRAM) è dominato da un core SHA-3 dedicato (S94, 1094 slice). Confrontano il core flessibile con la somma dei core dedicati, come la Tabella 8;
- permutazione Keccak dentro la modalità Ascon: Ascon-Keccak AEAD [8][47], che usa una sola permutazione e non è un hash duale.

Non risulta un datapath condiviso Keccak-f / Ascon-p per l'hash con l'algoritmo selezionabile a runtime. L'equivalenza affine tra la S-box di Ascon e il χ di Keccak è dichiarata nella specifica di Ascon [48], ma non risulta sfruttata in hardware prima di questo lavoro.

---

## 5. Limiti e lavoro aperto

- **Standalone con l'architettura B-13 (B-17):** necessarie per il confronto ibrido contro standalone alla pari.
- **Fmax del controllo (B-15):** in S2 i percorsi critici sono nei contatori e nei comparatori a 32 bit, non nel round; il riferimento Keccak arriva a 401.6 MHz.
- **Potenza ed energia:** non ancora misurate (nessuno script le calcola); in letteratura sono riportate da RECO-ASCON, RECO-HCON e Kundi et al.
- **Latenza e messaggi corti:** il confronto usa il TP su messaggi lunghi; la latenza su messaggi corti (16, 64, 1536 B) non è ancora calcolata.
- **Area equivalente:** LUT6 eq. è un limite superiore e non normalizza il nodo tecnologico; per i lavori in slice il riempimento reale delle unità non è noto.
- **Letteratura povera dove serve di più:** pochi lavori SHA-3 con area in LUT su 7-series e UltraScale+, quasi nessun core solo Ascon-Hash (di solito dentro un core AEAD), nessuna implementazione HLS di Ascon-Hash; Ascon-Hash256 secondo SP 800-232 è standard solo da agosto 2025.

---

## Fonti

| # | Riferimento |
|---|---|
| [1] | K. Mohajerani et al., *FPGA Benchmarking of Round 2 Candidates in the NIST Lightweight Cryptography Standardization Process*, ePrint 2020/1207 |
| [3] | S. Khan et al., *Area–Time Efficient Implementation of NIST Lightweight Hash Functions Targeting IoT Applications*, IEEE IoT-J 10(9), 2023 |
| [4] | M. El-Hadedy et al., *RECO-ASCON: Reconfigurable ASCON hash functions for IoT applications*, Integration 93, 2023 |
| [5] | X. Wei et al., *RECO-HCON: A High-Throughput Reconfigurable Compact ASCON Processor for Trusted IoT*, IEEE SOCC 2022 |
| [6] | B. Rezvani, F. Coleman, S. Sachin, W. Diehl, *Hardware Implementations of NIST Lightweight Cryptographic Candidates: A First Look*, ePrint 2019/824 |
| [7] | S. Kerckhof et al., *Compact FPGA Implementations of the Five SHA-3 Finalists*, CARDIS 2011 |
| [8] | R. Choudhary et al., *ASCON-KECCAK AEAD: A Novel Hardware Architecture for Cryptographic Processing*, TechRxiv, 2026 (preprint) |
| [9] | F. A. Urbano-Molano, J. Velasco-Medina, *SHA-3 Implementation for Post-Quantum Cryptography using High-Level Synthesis*, SPL 2023 |
| [11] | T. Honda, H. Guntur, A. Satoh, *FPGA Implementation of New Standard Hash Function Keccak*, IEEE GCCE 2014 |
| [15] | M. Sundal, R. Chaves, *Efficient FPGA Implementation of the SHA-3 Hash Function*, IEEE ISVLSI 2017 |
| [18] | J.-P. Kaps et al., *Lightweight Implementations of SHA-3 Finalists on FPGAs* (GMU) |
| [20] | A. Sideris, T. Sanida, M. Dasygenis, *Hardware acceleration design of the SHA-3 for high throughput and low area on FPGA*, J. Cryptogr. Eng. 14:193–205, 2024 |
| [28] | D. Kundi et al., *Resource-Shared Crypto-Coprocessor of AES Enc/Dec With SHA-3*, IEEE TCAS-I 67(12), 2020 |
| [29] | M. Rao, T. Newe, I. Grout, *Secure Hash Algorithm-3 (SHA-3) implementation on Xilinx FPGAs, Suitable for IoT Applications*, IJSSIS, 2019 |
| [30] | A. Maache, A. Kalache, *Design and Implementation of a flexible Multi-purpose Cryptographic System on low cost FPGA*, IJECES 14(1), 2023 |
| [32] | R. Primas, *ascon-verilog* (SP 800-232), github.com/rprimas/ascon-verilog |
| [33] | K. Mohajerani, *BlueLight* (Bluespec LWC implementations), github.com/kammoh/bluelight |
| [34] | Keccak team, *Keccak hardware implementations* v3.1 (high-speed core) |
| [35] | Questo lavoro: ascon-sha3-hybrid-hls (b04: LOG-015, LOG-016; B-13: LOG-017) |
| [36] | CAST Inc., *SHA-3 Secure Hash Crypto Engine*, product brief AMD / Intel |
| [37] | CAST Inc., *ASCON-F*, implementation results |
| [40] | C. Rubattu, A. Ledda, F. Ratto, C. Jugade, D. Goswami, F. Palumbo, *Integrating FPGA-Based Acceleration in Industrial Motion Control System*, IEEE OJIES 6, 2025 |
| [42] | A. K. Pham et al., *Crypto-RV: High-Efficiency FPGA-Based RISC-V Cryptographic Co-Processor for IoT Security*, arXiv 2602.04415, 2026 |
| [44] | *Lightweight Unified Sha-3/Shake Architecture with a Fault-Resilient State*, arXiv 2512.03616, 2025 |
| [45] | E. Homsirikamol, K. Gaj, *Hardware Benchmarking of Cryptographic Algorithms Using High-Level Synthesis Tools: The SHA-3 Contest Case Study*, ARC 2015 |
| [46] | M. Elomda et al., *Crypto-Agile FPGA Architecture with Single-Cycle Switching for OFDM-Based Vehicular Networks*, Signals 7(2), 2026 |
| [47] | S. Müller, *Ascon-Keccak AEAD Algorithm*, ePrint 2024/858 |
| [48] | C. Dobraunig et al., *Ascon v1.2: Lightweight Authenticated Encryption and Hashing*, J. Cryptology 34, 2021 |

I parametri dei vendor usati per l'area equivalente (UG474, UG574, DS099, DS100 e manuali Intel) e le altre fonti sono nel foglio *Fonti* di `STATO_ARTE_FPGA.xlsx`.
