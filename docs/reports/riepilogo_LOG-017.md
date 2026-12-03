# Riepilogo B-13 / LOG-017 — core ibrido a un round per ciclo

*27 novembre 2026 · branch `b13-round-per-cycle` · dati: `results/fmax/b13_compare_Hybrid-Test-ib.txt`, LOG-016, `docs/reports/posizionamento_sota.md`*

## Cosa abbiamo fatto

- **Partenza.** In b04 il limite erano i cicli per blocco, non la frequenza: SHA3-256 3292 cicli, Ascon 449, contro 24 e 13 dei core RTL di riferimento.
- **Architettura scelta su base bibliografica.** È quella dei core high-speed (round combinatorio, registro di stato, buffer di rate), portata in HLS come una FSM in un solo loop `PIPELINE II=1`, con il χ condiviso.
- **Quattro ottimizzazioni, misurate una alla volta**, ciascuna con l'intero flusso: csim, csynth, cosim KAT e di throughput, Vivado OOC, ricerca della Fmax. Il run è stato non presidiato e parallelo.
- **Verifica funzionale indipendente:** 7010 casi per build, con bolle del DMA casuali.
- **Una correzione di metodo:** la formula dei cicli per blocco nella versione `ib` era sbagliata. Ora è corretta, b04 è ricalcolato e B-11 è chiuso.

## Ottimizzazioni provate

| Step | Ottimizzazione | Effetto misurato | Esito |
|---|---|---|---|
| S1 | 1 round/ciclo, stato in registri, χ condiviso, buffer, padding per word | SHA3-256 da 3292 a 42 cicli, ×77 di throughput (TP) rispetto a b04 | ✅ il salto principale |
| S2 | Overlap tra caricamento e permutazione | Da 42 a 25 cicli (−40 %), +1 % di LUT, Fmax invariata | ✅ **configurazione scelta** |
| S3 | Stato iniziale Ascon precalcolato | −11 cicli di latenza per messaggio Ascon, +208 LUT, −30 MHz (probabilmente rumore di Vivado) | ⏸ da decidere (B-18) |
| S4 | XOR di absorb fuso nel round 0 | −4 % di cicli, ma −26 % di Fmax e +35 % di LUT | ❌ scartato |

## Cosa abbiamo imparato

1. **Il problema era architetturale.** Con lo stesso clock di csynth (10 ns) e la stessa Fmax (310 MHz), il throughput SHA3-256 passa da 102 Mbps a 13.5 Gbps.
2. **In HLS si arriva vicino all'RTL solo scrivendo il C++ come un circuito.** Servono stato in registri, un solo loop II=1, letture non bloccanti e un solo punto di accesso per stream. HLS rispetta questa struttura: II = 1 al primo tentativo.
3. **Il buffer con overlap è l'ottimizzazione che rende di più dopo l'architettura**, ed è coerente con i dati del Keccak team.
4. **Accorciare i cicli allungando il percorso critico non conviene (S4).** L'absorb deve restare fuori dal percorso del round.
5. **In S2 la Fmax è limitata dal controllo, non dal datapath**: contatori e comparatori a 32 bit, registro del beat di uscita. È il prossimo margine (B-15).
6. **Le stime di csynth non servono per l'area.** Danno circa 20 000 LUT stimate contro 5500 reali (3.6 volte di troppo) e 184 MHz stimati contro 310 reali.
7. **Metodo.** Con l'overlap i cicli per blocco vanno misurati a regime. La cosim `ap_ctrl_none` conta la seconda transazione dal suo arrivo (formula corretta). Ogni design conserva il proprio testbench, così resta rianalizzabile.
8. **Densità.** Il riempimento dei CLB sale dal 58 % al 71 %, ma resta sotto i core RTL (82–87 %).

## Come siamo posizionati

- **SHA3-256** (13.5 Gbps): stesso ordine di grandezza di K03 (18.2 Gbps), al 60 % del suo TP/LUT. Rispetto all'unico lavoro HLS di SHA3-256 in letteratura, il throughput è 3.7 volte più alto con meno LUT, ma su una famiglia più recente.
- **Ascon** (1.53 Gbps): il 57 % di K01. In letteratura non abbiamo trovato altre implementazioni HLS di Ascon-Hash.
- Il rapporto di TP/LUT tra K03 e S2 è 1.67. È vicino al divario RTL/HLS citato per Keccak (1.84), e l'ibrido in più fa anche Ascon.
- **Area.** In LUT l'ibrido (5495) sta sotto K01 + K03 (5774). In area equivalente calcolata dai CLB sta sopra (7752 contro 6776 LUT6 eq., +14 %), a causa del riempimento più basso.
- **Domanda di tesi ancora aperta:** il confronto ibrido contro standalone con la stessa architettura richiede le standalone B-13 (B-17).

---

## SOLO IP a 10 ns

Vivado OOC post-route, vincolo 100 MHz.

| Variante | Versione | LUT | FF | BRAM18 | DSP | SRL | CLB |
|---|---|---:|---:|---:|---:|---:|---:|
| Hybrid b04 | lite | 3665 | 3244 | 0 | 0 | 0 | 730 |
| Hybrid b04 | ib | 3423 | 3078 | 0 | 0 | 0 | 694 |
| **Hybrid S2** | **ib** | **5458** | **3613** | **0** | **0** | **0** | **1019** |
| SHA-3 b04 | lite | 2527 | 2613 | 0 | 0 | 0 | 561 |
| SHA-3 b04 | ib | 2434 | 2466 | 0 | 0 | 0 | 537 |
| Ascon b04 | lite | 1103 | 1270 | 4 | 0 | 0 | 208 |
| Ascon b04 | ib | 1033 | 1219 | 4 | 0 | 0 | 193 |

Rispetto a b04 `ib`, S2 ha il 59 % di LUT, il 17 % di FF e il 47 % di CLB in più. La versione `lite` di S2 non è misurata (B-12).

## BLOCCO COMPLETO a 100 MHz

Per S2 non è misurato. L'IP va reimpacchettato con la versione 2.0 e il block design va rifatto (B-04 su b13).

---

## Posizionamento rispetto ai core di riferimento

xck26; ogni core alla propria Fmax, area al probe di Fmax.

| Core | LUT | FF | BRAM18 | Fmax (MHz) | c | TP (Mbps) | TP/LUT (kbps/LUT) |
|---|---:|---:|---:|---:|---:|---:|---:|
| **Ascon-Hash** | | | | | | | |
| K01 ascon-verilog (RTL) | 1330 | 336 | 0 | 547.3 | 13 | 2694 | 2026 |
| K02 GMU2 (RTL, con AEAD) | 1327 | 839 | 0 | 535.3 | 13 | 2635 | 1986 |
| CAST ASCON-F, UltraScale+ (datasheet, AEAD + Hash) | 1211 | n.d. | n.d. | 900 (dichiarati) | — | 4770 | 3939 |
| Nostro Ascon b04 ib | 1036 | 1219 | 4 | 390 | 24 | 1041 | 1005 |
| Nostro Hybrid b04 ib, modo Ascon | 3468 | 3078 | 0 | 310 | 449 | 44.2 | 12.7 |
| **Nostro Hybrid S2 ib, modo Ascon** | **5495** | **3614** | **0** | **310** | **13** | **1526** | **278** |
| **SHA3-256** | | | | | | | |
| K03 Keccak team (RTL) | 4444 | 2708 | 0 | 401.6 | 24 | 18206 | 4097 |
| CAST SHA-3, UltraScale+ (datasheet, 1 r/c) | 4808 | n.d. | n.d. | 375 (dichiarati) | n.d. | n.d. | n.d. |
| Nostro SHA-3 b04 ib | 2456 | 2466 | 0 | 370 | 3268 | 123.2 | 50.2 |
| Nostro Hybrid b04 ib, modo SHA3-256 | 3468 | 3078 | 0 | 310 | 3292 | 102.5 | 29.5 |
| **Nostro Hybrid S2 ib, modo SHA3-256** | **5495** | **3614** | **0** | **310** | **25** | **13491** | **2455** |

Da b04 a S2:
- SHA3-256: TP ×132, TP/LUT ×83.
- Ascon: TP ×35, TP/LUT ×22.

Nell'ibrido l'area è condivisa e contata per intero in entrambe le modalità. I valori b04 sono quelli alla Fmax di LOG-016, con la formula corretta.

## Area equivalente

LUT6 eq. = CLB × 8, come nel documento SOTA.

| Core | CLB | LUT6 eq. | Riempimento | TP/LUT6 eq. (kbps) |
|---|---:|---:|---:|---|
| K01 | 192 | 1536 | 86.6 % | 1754 (Ascon) |
| K03 | 655 | 5240 | 84.8 % | 3474 (SHA3-256) |
| Hybrid b04 | 744 | 5952 | 58.3 % | 17.2 / 7.4 |
| **Hybrid S2** | **969** | **7752** | **70.9 %** | **1740 / 197** |

## Altri lavori

Famiglie diverse: confronto solo indicativo, area come dichiarata dagli autori.

| Lavoro | Famiglia | Architettura | Area | Fmax (MHz) | c | TP (Mbps) | TP/area (kbps) |
|---|---|---|---|---:|---:|---:|---:|
| Sideris et al. (S90–S94) | Virtex-5/6/7 | SHA-3, 1 r/c | 3472–4376 LUT6 eq. | 347–498 | 24 | 15 753–22 588 | 4537–5253 |
| Choudhary et al. (S04) | Kintex-7 | SHA-3, 1 r/c, solo permutazione | 2970 LUT | 313.5 | 25 | 13 642 | 4593 |
| Urbano-Molano et al. (H01) | Virtex-7 | **SHA-3, HLS** | 6234 LUT | 162.3 | 49 | 3604 | 578 |
| Khan et al. (A06) | Virtex-7 | Ascon, 1 r/c, solo hash | 773 LUT | 272 | 12 | 1451 | 1877 |
| GMU2 (A03) | Artix-7 | Ascon, 1 r/c, con AEAD | 1375 LUT | 276 | 13 | 1359 | 988 |

In area equivalente S2 è dominato dai punti 1 r/c di Sideris: hanno più throughput con meno della metà dell'area, ma sono core solo SHA-3 in RTL. Rispetto al lavoro HLS, S2 ha un TP/LUT 4.2 volte più alto.

## Cosa manca per chiudere il quadro

- Standalone con l'architettura B-13 (B-17).
- Percorsi di controllo per alzare la Fmax (B-15).
- Variabilità di Vivado tra S2 e S3 (B-18).
- Versione `lite` (B-12).
- Block design e prova su scheda con S2.
