# Sound environment flag visibility

Part of #298, clean main 02378a57. Moved the existing SOUND_* enum from AESoundManager.cpp to its owning header, retaining every value and explicitly marking names ours/unconfirmed. Water cannon uses SOUND_REQUEST_UPDATES instead of 4; twin-loop initialization uses REQUEST_UPDATES | START_PERCENTAGE instead of 0x24. No type or layout changes.

All three affected units compiled with Windows NDK r15c: combined 75/75 functions match both ABIs (ARMv7 9,468 bytes; ARM64 11,092 bytes). All allocated sections are identical before/after in all three units on both targets. Formatting and whitespace checks pass. Full-library/header CI is pending. Independent of the virtual-capacity PR.
