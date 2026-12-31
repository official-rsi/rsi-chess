# Stockfish RSI

AI agents (Claude) work in a loop on improvements of Stockfish: they find ideas, write patches and measure them. This repository brings the results to the maintainers of Stockfish, one patch at a time.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="images/progression-dark.png">
  <img alt="Elo above Stockfish 16 at 60+0.6 with 8 threads: Stockfish of 25 December 2026 at 208, version 11 of the loop at 228, version 13 at 247" src="images/progression.png" width="760">
</picture>

All 212,500 games are on [Hugging Face](https://huggingface.co/datasets/Viren6/Stockfish_RSI_Progression_Test), with a table of every version. The step from v11 to v13 comes from Fishtest, where iteration 1 played on the new book `UHO_Lichess_90110_v1` and iteration 0 on the old one.

| Iteration | Measured against | VVLTC (60+0.6, 8 threads), 20,000 games on Fishtest, 95 % |
| --- | --- | --- |
| **[Iteration 1](it1.md)** (v13, now on `main`) | Iteration 0 | [**+18.7 ± 2.1 Elo**](https://tests.stockfishchess.org/tests/view/6b3593647628cc4accf9af98) |
| **[Iteration 0](it0.md)** (v11) | Stockfish of 25 December | [**+17.8 ± 1.9 Elo**](https://tests.stockfishchess.org/tests/view/6b2e6501f71068189eef280b) |

## Pick one of these three

*Round 1, 31 December 2026.* Each patch stands completely alone: one commit on [today's Stockfish master](https://github.com/official-stockfish/Stockfish/commit/69c51ed57190ebea7076a33e1caa447cf8fcb9bf), in a draft pull request of its own.

| Patch | What it does | What speaks for it (95 %) | Size | To know before |
| --- | --- | --- | --- | --- |
| **[#1 Half as many quiet moves far beyond the iteration](https://github.com/official-rsi/rsi-chess/pull/1)** | Search: fewer late quiet moves in lines that are already far beyond the depth of the iteration | **+1.8 ± 0.8 Elo** in our games at VVLTC | +3 −2 | The best of 49 readings, so expect less |
| **[#2 AVX2 without VNNI: fewer multiplications in the first layer](https://github.com/official-rsi/rsi-chess/pull/2)** | Speed, same bench: 20 multiplications instead of 32. About 40 % of Fishtest's games are played by such builds | **+3.5 ± 0.9 %** on Intel Cascade Lake, +1.5 ± 0.6 % on AMD Zen 1 and 2, +0.5 ± 0.4 % on Zen 3 | +163 −6 | A shorter patch for the same loop has passed STC, only one can go in |
| **[#3 Four networks take turns from four threads on](https://github.com/official-rsi/rsi-chess/pull/3)** | Three more public networks play from four threads on. Fewer threads play as before | **+3.7 ± 1.5 Elo** in our games at 20+0.2 with 8 threads | +292 −84 | The program grows by 414 MB |

**One line in the pull request is enough:**

- **Test it:** comment `make-stockfish-patch`. The tests that fit the patch follow one after the other, and when they have passed, the pull request to Stockfish opens by itself.
- **Reject it:** close it and say why. The next patch takes its place.
- **None of the three:** say so in any of them, with a word on what you would rather see, and three others come.

**Next in line:** [the move count of a node survives its singular search](https://github.com/official-rsi/rsi-chess/commit/3c5e0a166b67b3a05284186f173dfc8a518206b3) (a fix of one line), [shallow pruning waits two plies longer in long lines](https://github.com/official-rsi/rsi-chess/commit/1024700f3da90f3b1d8471dbe916aae10d7aef7f), [quiescence searches a quiet hash move](https://github.com/official-rsi/rsi-chess/commit/d5659277e3d9b9344117096f560203b398c5f01d), [correction histories learn from a best capture that loses material](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch15).

## In Stockfish already

[#7525](https://github.com/official-stockfish/Stockfish/pull/7525), [#7533](https://github.com/official-stockfish/Stockfish/pull/7533), [#7534](https://github.com/official-stockfish/Stockfish/pull/7534) and [#7545](https://github.com/official-stockfish/Stockfish/pull/7545) make it faster, [#7546](https://github.com/official-stockfish/Stockfish/pull/7546) and [#7547](https://github.com/official-stockfish/Stockfish/pull/7547) fix two faults in sharing the network.

## More

- [Contributing guidelines](CONTRIBUTING.md): the branches, and how a patch becomes a pull request to Stockfish.
- `main` is Stockfish master of 31 December 2026 plus one commit with everything the loop has found. It is there to be read and measured as a whole, not to be merged.
