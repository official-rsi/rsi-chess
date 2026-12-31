# Iteration 0: version 11 of the loop

[Front page](README.md) · [Iteration 1](it1.md) · [All details, tables and data](it0-details.md)

Stockfish [`081a29c1`](https://github.com/official-stockfish/Stockfish/commit/081a29c11188417690398143f650d58d10aa2cf4) (25 December 2026) plus [one commit](https://github.com/official-rsi/rsi-chess/commit/605a356e34687e1315534107b9da2d8012f599c2) with everything the loop had found by then. It stays on the branch [`it0-overview`](https://github.com/official-rsi/rsi-chess/tree/it0-overview), and as 29 separate patches on the branches below.

## Result

20,000 games each on Fishtest against `081a29c1`:

| Test | Time control | Elo (95 %) |
| --- | --- | --- |
| [STC](https://tests.stockfishchess.org/tests/view/6b2e5ffff71068189eef2803) | 10+0.1, 1 thread | **+21.1 ± 2.3** |
| [LTC](https://tests.stockfishchess.org/tests/view/6b2e64eef71068189eef2809) | 60+0.6, 1 thread | **+12.7 ± 2.2** |
| [VVLTC](https://tests.stockfishchess.org/tests/view/6b2e6501f71068189eef280b) | 60+0.6, 8 threads | **+17.8 ± 1.9** |

By our estimate about 9 of the 17.8 Elo come from speed and 3 from the four networks.

## Where every patch stands (31 December 2026)

**In Stockfish:**

| Patch | What | Pull request |
| --- | --- | --- |
| [it0-patch0](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch0) | One function for all updates of an accumulator | [#7525](https://github.com/official-stockfish/Stockfish/pull/7525) |
| [it0-patch2](https://github.com/official-rsi/rsi-chess/compare/it0-patch0...it0-patch2) | Weight rows in memory by what is on the board | [#7534](https://github.com/official-stockfish/Stockfish/pull/7534) |
| [it0-patch6](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch6) | Pins and check squares only when asked for | [#7533](https://github.com/official-stockfish/Stockfish/pull/7533) |
| [it0-patch9](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch9) | A position state in four cache lines | [#7533](https://github.com/official-stockfish/Stockfish/pull/7533), [#7545](https://github.com/official-stockfish/Stockfish/pull/7545) |
| [it0-patch5](https://github.com/official-rsi/rsi-chess/compare/it0-patch0...it0-patch5) | Fewer updates of the accumulator, second half | [#7533](https://github.com/official-stockfish/Stockfish/pull/7533) |
| [it0-patch7](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch7) | Fixes 1 and 2 of four: sharing of the network | [#7546](https://github.com/official-stockfish/Stockfish/pull/7546), [#7547](https://github.com/official-stockfish/Stockfish/pull/7547) |
| [it0-patch7](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch7) | Fix 4: AVX-512 ICL on AMD under Windows, by Bush3ro | [#7321](https://github.com/official-stockfish/Stockfish/pull/7321) |
| [it0-patch28](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch28) | No position independent executable on Linux, by vsnehank | [#7541](https://github.com/official-stockfish/Stockfish/pull/7541) |

**Open.** "Fits" means that it merges into Stockfish master of today without a conflict. A patch without a figure showed nothing above the error of our games (± 1.5 Elo).

| Patch | What | Measured (95 %) | State |
| --- | --- | --- | --- |
| [it0-patch1](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch1) | Four networks in turn from four threads on | +3.7 ± 1.5 Elo with 8 threads | **[Proposed](https://github.com/official-rsi/rsi-chess/pull/3)**, on today's master |
| [it0-patch4](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch4) | AVX2 without VNNI: fewer multiplications in the first layer | +3.5 ± 0.9 % on Intel, +0.5 to +1.5 % on AMD Zen 1 to 3 | **[Proposed](https://github.com/official-rsi/rsi-chess/pull/2)**, on today's master |
| [it0-patch15](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch15) | Correction histories learn from a best capture that loses material (Viridithas) | +2.0 ± 1.5 Elo with 8 threads | Next in line, fits |
| [it0-patch3](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch3) | Quiet moves picked by key, not sorted | +1.3 ± 0.3 % on Fishtest's mix of machines | Has to be adapted to the newest move picker |
| [it0-patch5](https://github.com/official-rsi/rsi-chess/compare/it0-patch0...it0-patch5) | Fewer updates of the accumulator, first half | Speed, to be measured anew | Has to be adapted |
| [it0-patch7](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch7) | Fix 3: a main line that ends in a stalemate is a draw also for Syzygy | A fix | Has to be reviewed |
| [it0-patch8](https://github.com/official-rsi/rsi-chess/compare/it0-patch7...it0-patch8) | A thread that is not bound reads the network of its own memory node | +7.6 ± 0.6 % for a process on the second socket | Has to be adapted |
| [it0-patch10](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch10) | More than eight threads: a continuation history for every two threads | +15 ± 3 % with 96 threads | Fits. A like patch failed with 8 threads, so test it with 16 and more |
| [it0-patch11](https://github.com/official-rsi/rsi-chess/compare/it0-patch10...it0-patch11) | Eight threads: histories of moves by halves of the L3 caches | +3.8 ± 1.6 % on a Ryzen 9 5900X | Builds on it0-patch10 |
| [it0-patch12](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch12) | ARM: first layer in fewer instructions | +1.4 ± 0.2 % on Neoverse-V3 | Fits |
| [it0-patch13](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch13) | Network on huge pages also when many processes start at once | +4.4 ± 1.3 % when memory is short | Fits |
| [it0-patch14](https://github.com/official-rsi/rsi-chess/compare/it0-patch0...it0-patch14) | The avx512 build without VNNI takes the 256-bit code | +2.5 ± 0.9 % on Skylake with 8 threads | Two lines of the Makefile, has to be rebased |
| [it0-patch16](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch16) | Leave an old first move when another thread has proved a better one | – | Fits |
| [it0-patch17](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch17) | Less reduction if the hash entry holds a lower bound | – | Fits |
| [it0-patch18](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch18) | More time while the threads disagree | – | Fits |
| [it0-patch19](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch19) | Capture history learns from the static evaluation | – | Fits |
| [it0-patch20](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch20) | One continuation correction history for a memory node (maximmasiutin) | – | Fits |
| [it0-patch21](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch21) | Singular extensions, six steps (AliceRoselia, ergodice, FauziAkram, Jochengehtab) | – | Has to be adapted |
| [it0-patch22](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch22) | The hash move is always reduced less (shawnxu) | – | Fits |
| [it0-patch23](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch23) | ProbCut, two steps (ergodice, feeling4vibes) | – | Fits |
| [it0-patch24](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch24) | Bonus of the best move, two steps (sg) | – | Fits |
| [it0-patch25](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch25) | Child futility: smaller margin without a hash move (kevlu8) | – | Fits |
| [it0-patch26](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch26) | Singular margins by the size of the excluded search (tsoj) | – | Its [VVLTC test](https://tests.stockfishchess.org/tests/view/6b1e938d9d928429d7ec58e9) ended without a decision |

**Dropped:**

| Patch | What | Why |
| --- | --- | --- |
| [it0-patch27](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch27) | Hindsight: the ply given back grows with the reduction before (CoderProandTester) | Failed [LTC](https://tests.stockfishchess.org/tests/view/6b1eac8d9d928429d7ec5915) |
