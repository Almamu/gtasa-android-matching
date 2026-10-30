# A switch's float constants in another literal pool order

Family: 4.1

**Symptom:** a function matches but for the order of its literal pool's float constants, which the cases of a small
`switch` add to a value (`+= HALFPI`, `+= PI`, `+= -HALFPI`); reordering the cases moves the code instead, and
writing a constant another way changes nothing.

**Try:** an empty `case 0: break;` first, when the line table leaves room for it (the case bodies on lines 8904,
8907 and 8910 of `Ped.cpp`, three lines apart, with two lines between the `switch` and the first).
`CPed::PositionAttachedPed` matched with it.
