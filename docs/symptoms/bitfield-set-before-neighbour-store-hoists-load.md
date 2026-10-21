**Symptom:** two branches both set a bitfield and store a neighbouring byte (`strb #4, [rN, #6]` and the flags byte
at `#7`); the original loads the flags byte once, before the branch (`ldrb r1, [rN, #7]; cbz r0, ...`), ours loads it
in each branch after the other store. Same size.

**Try:** set the bitfield before the neighbouring member in both branches:
`pColData->m_useDisksNotLines = true; pColData->m_nNoOfDisks = 4;` (`CMonsterTruck::SetupSuspensionLines`).
