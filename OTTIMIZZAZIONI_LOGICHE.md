# Ottimizzazioni logiche — ascon-sha3-hybrid-hls

Questo documento raccoglie le modifiche alla logica del codice HLS rispetto alla baseline, provate e proposte.

Sono incluse solo le modifiche al codice HLS (permutazioni, stato, infrastruttura). Le pragma sono descritte in `PRAGMA_REPORT.md`. Il dettaglio di ogni intervento (file toccati, verifica, commit) è nella voce del `LOGBOOK.md` indicata.

---

## 1. Legenda

- **Area:** LUT, FF e BRAM post-route di Vivado, out-of-context (OOC), dell'IP da solo. Le stime di C Synthesis sono indicate esplicitamente come tali e non vanno confrontate con i valori post-route.
- **Frequenza:** fino a b04 compreso, con target HLS di 10 ns, si riporta la frequenza post-route ottenuta con quel vincolo (*f @ 10 ns*), che è solo indicativa. Da LOG-016 si riporta la **Fmax**, cercata in Vivado su ogni RTL fissato.
- **Cicli per blocco (C_blk):** dalla co-sim RTL in modalità throughput, come differenza di latenza tra due messaggi che differiscono di *k* blocchi di rate (LOG-011, formula corretta in LOG-017).
- **Throughput:** TP = r · 8 · f / C_blk, con rate r = 136 B (SHA3-256), 72 B (SHA3-512), 8 B (Ascon-Hash256). Efficienza: TP/kLUT.
- **Varianti:** Hybrid (SHA-3 + Ascon con `mode` a runtime), SHA-3 standalone, Ascon standalone. Le standalone sono il riferimento con cui si giudica il costo della crypto-agility.

---

## 2. Baseline

La baseline è il codice di `reference/original-hybrid-code/` , derivato da `tiny_sha3` di M.-J. O. Saarinen ed esteso ad Ascon-Hash con un'unica permutazione selezionata da `mode`.

**Ristrutturazione HLS**

Il codice originale è stato poi scomposto in funzioni foglia (`theta`, `rho_pi`, `chi`, `iota`, `diffusion`) con etichette assegnate ad esse e ai loop. La funzione `hash_top` è stata creata come interfaccia con array a dimensione fissa per poter sintetizzare il codice.

Dopodiché sono stati estrapolati i due rami SHA-3 e Ascon con la stessa struttura della variante ibrida, in modo da avere un riferimento architetturale per valutare il costo della cryptoagility.

**Limiti**
Lo stato è una `union { uint8_t b[200]; uint64_t q[25]; }` dentro `hash_ctx_t`. Questo significa due modi di indirizzare e accedere alla stessa area di memoria. Questo forza lo stato ad andare in memoria senza possibilità di essere partizionato dal tool HLS.
Inoltre i round (i cicli interni di permutazione di uno stesso blocco) non sono srotolati e ogni passo legge e scrive lo stato creando un grosso collo di bottiglia.
Le funzioni di Absorb e squeeze lavorano un byte alla volta anzichè processare lo stato tutto insieme.

**Prestazioni**

| Variante | LUT | FF | BRAM | f [MHz] | C_blk SHA3-256 / SHA3-512 / Ascon | TP [Mbps] SHA3-256 / SHA3-512 / Ascon | TP/kLUT |
|---|---:|---:|---:|---:|---|---|---|
| Hybrid | 3281 | 2215 | 10 | 162.1 | 3922 / 3602 / 486 | 44.97 / 25.92 / 21.35 | 13.71 / 7.90 / 6.51 |
| SHA-3 | 2214 | 1551 | 10 | 166.0 | 3898 / 3578 / – | 46.33 / 26.72 / – | 20.93 / 12.07 / – |
| Ascon | 1148 | 1020 | 4 | 211.2 | – / – / 61 | – / – / 221.6 | 193.0 |

---

## 3. Ottimizzazioni

### B-01 — Rimozione della `union` sullo stato

Lo stato diventa `uint64_t st[25]` e la vista a byte è ricostruita con shift e mask da due helper (`st_get_byte`, `st_xor_byte`). Il byte `idx` sta nella word `idx >> 3`, alla lane `idx & 7`.
La versione standalone di ascon usa uno stato di sole 5 word `uint64_t st[5]` eliminando la parte di stato condivisa con sha che rimaneva inutilizzata. La versione standalone di sha mantiene solo la vista a word senza maschere.

**Prestazioni**

| Variante | Design | LUT | FF | BRAM | f @ 10 ns [MHz] | C_blk | TP [Mbps] | TP/kLUT |
|---|---|---:|---:|---:|---:|---|---|---|
| Hybrid | baseline | 3281 | 2215 | 10 | 162.1 | 3922 / 3602 / 486 | 44.97 / 25.92 / 21.35 | 13.71 / 7.90 / 6.51 |
| | b01 | 3183 | 2606 | 0 | 150.3 | 3650 / 3458 / 470 | 44.80 / 25.04 / 20.47 | 14.08 / 7.87 / 6.43 |
| SHA-3 | baseline | 2214 | 1551 | 10 | 166.0 | 3898 / 3578 | 46.33 / 26.72 | 20.93 / 12.07 |
| | b01 | 2101 | 1950 | 0 | 192.0 | 3626 / 3434 | 57.61 / 32.21 | 27.42 / 15.33 |
| Ascon | baseline | 1148 | 1020 | 4 | 211.2 | 61 | 221.6 | 193.0 |
| | b01 | 983 | 975 | 4 | 300.1 | 45 | 426.8 | 434.2 |

- **Area:** Le BRAM che tenevano lo stato nella variante ibrida e SHA3 standalone spariscono e sono assorbite in Flip-Flop

- **Throughput:** invariato nella configurazione ibrida e aumentato in quelle standalone, soprattutto grazie all'aumento di `f_max`.

- **Frequenza** da capire perché la frequenza della variante ibrida non sale, bisogna controllare il percorso critico e dare una risposta.

Da precisare che è stato necessario attivare `AUTO_PARTITION=off`, altrimenti il tool partizionava da solo peggiorando area e prestazioni. Da qua in poi è sempre attivo.


### B-03 — AXI4-Stream + AXI4-Lite

Per permettere all'IP di interfacciarsi con l'hardware. 
AXI4-Stream a 64 bit (dati) input e output + AXI4-Lite (parametri) con TLAST a chiudere il trasferimento.
Ogni beat è una word di stato.

Modificate le funzioni di absorbing e squeezing che lavorano a word e non a byte. Aggiunta robustezza, lo stream viene consumato tutto sino a TLAST e viene segnalato un errore in `ap_return` se TLAST e `inlen` non coincidono.

Il codice passa da C a C++.


**Prestazioni**

| Variante | Design | LUT | FF | BRAM | f @ 10 ns [MHz] | C_blk | TP [Mbps] | TP/kLUT |
|---|---|---:|---:|---:|---:|---|---|---|
| Hybrid | b01 | 3183 | 2606 | 0 | 150.3 | 3650 / 3458 / 470 | 44.80 / 25.04 / 20.47 | 14.08 / 7.87 / 6.43 |
| | b03 | 3665 | 3244 | 0 | 187.8 | 3293 / 3269 / 449 | 62.05 / 33.09 / 26.77 | 16.93 / 9.03 / 7.30 |
| SHA-3 | b03 | 2527 | 2613 | 0 | 200.0 | 3269 / 3245 | 66.56 / 35.50 | 26.34 / 14.05 |
| Ascon | b03 | 1103 | 1270 | 4 | 257.7 | 24 | 687.20 | 623.03 |

- **C_blk:**La fase di assorbimento passa da 3 cicli per byte a circa 3 cicli per word e il costo per blocco è quasi tutto nella funzione di permutazione condivisa.
 
- **Throughput:** Aumenta a livello generale e in rapporto all'area.

- **Area:** Aumenta ma è giustificata.

**Hybrid vs Standalone**

L'acceleratore ibrido non fa risparmiare area rispetto ai due separati perché con i loop arrotolati la parte condivisa è poca rispetto al controllo aggiunto per gestire i due flussi. Inoltre il throughput è molto peggiore.

### B-04 — Solo AXI4-Stream

Per permettere l'integrazione con il driver `uniss_dma`. tutti i parametri viaggiano sullo stream di ingresso (nel primo beat) e un eventuale errore è segnalato nell'ultimo stream di uscita.  

**Prestazioni**

| Variante | `lite` LUT / FF | `ib` LUT / FF | Δ LUT / Δ FF |
|---|---|---|---|
| Hybrid | 3665 / 3244 | 3423 / 3078 | −242 (−6.6 %) / −166 (−5.1 %) |
| SHA-3 | 2527 / 2613 | 2434 / 2466 | −93 (−3.7 %) / −147 (−5.6 %) |
| Ascon | 1103 / 1270 | 1033 / 1219 | −70 (−6.3 %) / −51 (−4.0 %) |

Il throughput non cambia perché la logica interna è la stessa e cambia solo l'interfaccia. L'area si riduce perché si rimuove l'AXI4-Lite

### B-13 — Input Buffer + Round/Ciclo = 1 + χ condiviso

Buffer in ingresso che sfrutta il DMA in parallelo alla permutazione.

Replica della struttura usata dal core RTL dei progettisti di SHA (e dagli altri design allo stato dell'arte) in modo ogni round (cicli di permutazione di interna per ogni blocco) impieghi un ciclo di clock. Srotolamento dei loop interni.

Prima la funzione di permutazione non era srotolabile internamente perché il percorso dipendeva runtime da mode (ascon o sha) limitando l'obiettivo di un round per ciclo, che limitava a sua volta il throughput.

La funzione χ (chi), ovvero il layer nonlineare, ora viene condivisa totalmente dai due algoritmi, in modalità SHA si usano tutte e 5 le lane mentre ascon è mappato per usare solo la riga y=0 dello stato con dei mux in ingresso. 

Lo stato può essere mappato completamente nei registri srotolando tutti i loop.

Prima la condivisione del χ era solo concettuale e non faceva risparmiare area mentre ora è un unico blocco combinatorio usato da entrambi gli algoritmi. Il costo della flessibilità nel round si riduce allo strato lineare di Ascon e a due mux sulla riga 0.


**Prestazioni** design incrementale

| Design | Ottimizzazione | Fmax [MHz] | LUT | FF | C_blk SHA3-256 / SHA3-512 / Ascon | TP [Mbps] SHA3-256 / SHA3-512 / Ascon | Media geom. TP/kLUT |
|---|---|---:|---:|---:|---|---|---:|
| b04 | — (riferimento) | 310 | 3468 | 3078 | 3292 / 3268.7 / 449.0 | 102.5 / 54.6 / 44.2 | 18.1 |
| S1 | 1 round/ciclo, χ condiviso, buffer di rate, padding a word | 305 | 5438 | 3613 | 42 / 34 / 14 | 7901 / 5167 / 1394 | 707.4 |
| **S2** | **+ buffer overlap: caricamento del blocco successivo durante la permutazione** | **310** | **5495** | **3614** | **25 / 25 / 13** | **13491 / 7142 / 1526** | **960.6** |

S2 è la configurazione migliore. Aumentano area, throughput e il loro rapporto. Ci si avvicina alle prestazioni sui core di riferimento sintetizzati da me per la stessa FPGA. Inoltre ora la variante ibrida usa meno area della somma delle due versioni RTL di riferimento. Da sintetizzare i core standalone con stessa architettura derivati dall'ibrido.
La `f_max` è limitata dalla logica di controllo (dimensione dei dati) e non dal datapath dei round.

---

## 4. Modifiche aperte

| ID | Proposta |
|---|---|
| B-17 | Sintetizzare le versioni standalone parallele all'ultima architettura ibrida |
| B-15 | Ottimizzare il controllo |
| B-14 | Aumentare ascon a 2 round per ciclo sfruttando la permutazione condivisa con sha che ha round doppi | 
