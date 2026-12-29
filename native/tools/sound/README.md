# How the sounds are made

The workshop, kept so that it can be done again. Python 3 with numpy, scipy, soundfile, soxr, librosa, pyloudnorm and [earshot](https://github.com/Leonxlnx/earshot) with its `listen` extra. Everything is worked on in `work/`, which is not kept.

1. `q.py`, `needs.py`, `more.py`: what the game wants to hear, looked up in the titles, tags and descriptions of FSD50K (Freesound). Only CC0 and CC BY.
2. `seg.py` cuts every candidate into the moments it holds and measures them. `hear.py` asks earshot how well each is what was asked for. `pick.py` chooses.
3. `make_all.py`, `final.py`, `bank.py`: trimmed, levelled, creatures and beds. `hand.py`: choices made by hand, and what nobody has recorded (a rockfall from stones, a lake that sings from its own cracks).
4. `inst.py`, `band.py`, `songs.py`, `war.py`: the music, played by VSCO 2 CE and VCSL (CC0).
5. `table.py` says what each event in the game is made of, `credit.py` writes `CREDITS-AUDIO.md` and `data/sounds.json`. `tools/sounds.mjs` packs it all.
6. `seq.py` and `judge.py` listen to the result.
