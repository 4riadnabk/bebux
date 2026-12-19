# Felucca's engines in Bebux

FM6, DRUM, PHYS and VOICE, from [Felucca](https://github.com/hugelton/Felucca) v1.8.5 (`firmware/src`), by Leo
Kuroshita (Hügelton Instruments), GPL-3.0-only, copied as they are. `fe.c` hosts them with the six MIT engines of
`../fe` (Felucca-Engines) and defines the few things of Felucca's core they reach for (`P_ROOT`, `P_VOICE`, the
drum lanes' levels, `rng`, ...).

- `fm6_core.c`: msfa's FM core as Felucca ported it (Apache-2.0).
- `phys_dsp.c`: DaisySP's physical models as Felucca ported them (MIT).
- `felucca_tables.h`: Felucca's `tools/gen_tables.py`; `felucca_fm6.h`: its `tools/gen_fm6_patches.py`.
