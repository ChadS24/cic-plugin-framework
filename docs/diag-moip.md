# MOIP diagnosis (read-only)

Transport for querying ECUs from the CIC through its own MOIP service
(`127.0.0.1:10200`), without HSFZ, cable or TAS.

## Car evidence

| Date | Build | Target | Result |
|---|---|---|---|
| 2026-12-20 | MOIP-IOC-USB 1.6 | JBE `00` | `1A80` -> `5A80...` (18 bytes, ~1.8 s); `22F150` -> `7F2212` |
| 2026-12-20 | MOIP-IOC-USB 1.7 | DDE `12` | no reply (1A80, 22 s) |
| 2026-12-20 | 1.8 (`moipq`) | JBE `00`, CAS `40`, KOMBI `60` | `1A80` positive in 49/82/162 ms; `22F150` NRC 12; two requests per session OK |
| 2026-12-20 | 1.8 (`moipq`) | DDE `12` (x2), EGS `18`, DSC `29` | timeout 3 s on both requests: PT-CAN not reached with F4 |
| 2026-12-20 | 1.10 (`moipq -t`) | DDE `12` | **F7 and FA reach it**: `1A80` positive (~100 ms), `22F150` NRC 12 (DDE is KWP). EF/EE/EC/DF: no reply even from JBE. Default tester is now F7 |

## Protocol

1. Client -> server: version offer `0008 06DB 0001 0002`, then `0004 0109` (DevDeviceRegReady).
2. Wait for: server version 1.x, registry snapshot (FB 02, FktID 0A01, op 0C) containing `06/F4`, network not off.
3. Client: REG_MODEL `0008 0100 0506 F400`. Settle 2 s (as 1.6).
4. Request: `len 02DB 0000 06 F4 0050 00 00 | F4 ecu service...` (FktID 0050, OpType 0 Start).
5. Reply: `... 06 F4 0050 0C 00 | ecu F4 response...`. `0B/0A` = processing; `0F`/`09` = MOST error.

## API

`include/cicfw/diag.h`. `cicfw_moip_send/receive/close` have the shape of
`N57TransportOps`, so N57 Monitor attaches it with `n57_session_attach`
and keeps its profile, job steps and decoding. `cicfw_diag_query` is the
simple path (pending 78, NRC, timeouts). Blocking: never on the HMI thread.

Allowlist: `1A`, `21`, `22`, `17`, `18`, `19 01/02/04/06/0A`, `3E`, `2C 01/03` on `F2xx/F3xx`.
Everything else (`10`, `11`, `14`, `27`, `2E`, `2F`, `30`, `31`, `34`-`37`, `3B`, `85`) is refused before the wire.

## Experimental tester instance

`cicfw_moip_open_as` / `moipq -t XX` register as `06/XX` and put `XX` as
tester in the payload. Only F4 is car-proven. 1.10 sweeps F4, EF, EE, EC,
DF (MOST testers accepted by the CIC router), F7, FA (other registry models)
against JBE and DDE.

## Jobs from PRG

Not interpreted on the CIC. PRG -> job table is generated on the PC
(`cic-n57-monitor/tools/diag_catalog.py`, contrasted with EdiabasLib).

## Open

- PT-CAN (DDE/EGS/DSC) not reached: JBE gateway table likely forwards only other testers. Concurrency with BMW's own diagnosis users.
- Export in runtime.so / SDK once the DDE answers.
