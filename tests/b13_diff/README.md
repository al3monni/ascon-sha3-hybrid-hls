# Test differenziale B-13 (LOG-017)

Verifica **funzionale** della FSM a 1 round/ciclo di `Hybrid-Test/hash.cpp`, per i quattro step
(`B13_STEP` = 1…4) e le due versioni (`ib`, `lite`), con `g++` e senza Vitis.

```
bash tests/b13_diff/run.sh
```

- **Riferimento indipendente** (`gen_ref.py`): `hashlib` per SHA3-224/256/384/512; Ascon-Hash256
  scritto da NIST SP 800-232, che prima di stampare si controlla sui KAT di `main.cpp`
  (messaggio vuoto e messaggio da 23 byte). Riproduce anche `tests/equivalence/golden.txt`
  (generato con pyascon).
- **Casi** (`harness.cpp`): tutte le lunghezze 0–700 byte, due messaggi diversi, quattro digest
  SHA-3 e Ascon (7010 casi per build); stessa prova con bolle casuali del DMA (`read_nb` che
  fallisce con p = 0.4); due messaggi consecutivi sullo stesso stream; `mdlen` non supportato.
- **Cicli**: una copia di `hash.cpp` conta le iterazioni di `fsm_loop`, cioè i cicli di clock
  della FSM. Stampa i cicli per blocco a regime e la latenza di un messaggio da 64 byte.
- `shim/` contiene versioni minime di `hls_stream.h` e `ap_axi_sdata.h`: bastano per il C, non
  valutano pragma né timing. La verifica dell'RTL resta la cosim di Vitis.
