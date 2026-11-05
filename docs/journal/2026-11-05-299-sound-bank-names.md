# Audio initialization bank and slot names

Part of #299, clean main49519172. Replaced bank/slot literals in12 LoadSoundBank calls,2 LoadSound calls and the frontend bullet-pass bank assignment using existing SoundBanks/SoundBankSlots headers.25 distinct name/value pairs confirmed in both original DWARFs. Loading-track sounds keep their original sound-index arithmetic and reuse the original numeric slots under their existing enum names. No header changes.

Windows NDK r15c:19/19 emitted functions match both ABIs (3574 ARMv7 bytes;3940 ARM64 bytes). All allocated sections identical before/after:4 ARMv7,6 ARM64. Formatting21 and whitespace checks pass. Full-library CI pending.
