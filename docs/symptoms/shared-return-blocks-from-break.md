**Symptom:** a function whose cases each end in a `return` comes out with every case duplicating its own
`movs r0, #1; pop` (or an `itt ne; movne; popne` pair), where the original has one shared "return true" block and one
"return false" block that all cases branch to; or a search loop is unrolled into separate returns where the original
keeps one exit. The difference often only shows once the function is inlined into a caller.

**Try:** make the cases fall out of the switch and return once after it: `case 0: if (bad) return false; break;`
... `default: return false;` then `return true;` (`CAEPedSpeechAudioEntity::CanPedSayGlobalContext` and its inlined
copy in `CanPedHoldConversation`). For a search loop, `for (i = 0; i < 5; i++) { slot = ...; if (free) break; }` then
`if (i == 5) return -1;` matched where a sentinel `FreeSlot = -1` did not (`CanWePlayScriptedSpeech`,
`CanWePlayGlobalSpeechContext`).
