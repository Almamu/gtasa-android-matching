# A test that looks repeated is on another object

Family: 4.2

**Symptom:** the original seems to test the same thing twice (two lane-count sums against 4); written twice, ours
merges them into one test and is shorter.

**Try:** the second test reads another object. `CCarCtrl::DealWithBend_Racing` tests `pLink2->LanesTo +
pLink2->LanesFro >= 4 && pLink1->LanesTo + pLink1->LanesFro >= 4`; check each load's base register before assuming a
redundant test.
