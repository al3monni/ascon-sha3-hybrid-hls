# Test differenziale B-13 / B-15 (LOG-017, LOG-020)

Verifica **funzionale** della FSM a 1 round/ciclo di `Hybrid-Test/hash.cpp`, per i quattro step
(`B13_STEP` = 1…4), Ascon a 1 o 2 round/ciclo (`ASCON_RPC`, B-15), buffer gestito con maschere
di lane o con indici a 5 bit (`B15_BUF_IDX`, B-15b) e le due versioni (`ib`, `lite`):
32 build, ciascuna eseguita senza e con bolle in ingresso / contropressione in uscita, con `g++`
e senza Vitis.

```
bash tests/b13_diff/run.sh
```

- **Riferimento indipendente** (`gen_ref.py`): `hashlib` per SHA3-224/256/384/512; Ascon-Hash256
  scritto da NIST SP 800-232, che prima di stampare si controlla sui KAT di `main.cpp`
  (messaggio vuoto e messaggio da 23 byte). Riproduce anche `tests/equivalence/golden.txt`
  (generato con pyascon).
- **Casi** (`harness.cpp`): tutte le lunghezze 0–700 byte, due messaggi diversi, quattro digest
  SHA-3 e Ascon (7010 casi per build); stessa prova con bolle casuali del DMA in ingresso
  (`read_nb` che fallisce con p = 0.4) e contropressione in uscita (`write_nb` che fallisce con
  p = 0.4, B-15); due messaggi consecutivi sullo stesso stream; `mdlen` non supportato.
- **Cicli**: una copia di `hash.cpp` conta le iterazioni di `fsm_loop`, cioè i cicli di clock
  della FSM. Stampa i cicli per blocco a regime e la latenza di un messaggio da 64 byte.
- `shim/` contiene versioni minime di `hls_stream.h`, `ap_axi_sdata.h` e `ap_int.h` (B-15): bastano
  per il C, non valutano pragma né timing. La verifica dell'RTL resta la cosim di Vitis, che usa
  gli header veri.
