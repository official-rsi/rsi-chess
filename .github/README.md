# Stockfish RSI, iteration 0

AI agents (Claude) worked in a loop on improvements of Stockfish: they took ideas from the code, from public tests and from other engines, wrote patches and measured them. This is the result of the first iteration. The authors of patches and networks that are not ours are named at each place.

`main` is Stockfish [`081a29c1`](https://github.com/official-stockfish/Stockfish/commit/081a29c11188417690398143f650d58d10aa2cf4) (25 December 2026) plus [one commit](https://github.com/official-rsi/rsi-chess/commit/605a356e34687e1315534107b9da2d8012f599c2) with everything the loop has found. That commit is exactly the code that fishtest has tested. A [later commit](https://github.com/official-rsi/rsi-chess/commit/7f6c6d2191ae8a96ebed9a2f7febbe09e98ebc85) refits the [WDL model](#wdl-model) and changes no move. The branches `it0-patch0` to `it0-patch28` hold the same work as separate patches, ready to be tested and merged one by one. They stand on [`2ff5946d`](https://github.com/official-stockfish/Stockfish/commit/2ff5946d54275183b5b32224ff5ecad22d325ebd) (26 December 2026): two commits later, without functional change. `stockfish-main` keeps following Stockfish.

> [!NOTE]
> A test result does not always seem to match the priority of a patch, or the fact that the patch is included. This can be due to other context, or to intuition that the LLM gathered during the loop.

**Already in Stockfish:**

- [it0-patch0](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch0), merged on 27 December ([#7525](https://github.com/official-stockfish/Stockfish/pull/7525)). Independent speed tests read +1.6 % (Torom) and +2.5 % (Disservin).
- [it0-patch2](https://github.com/official-rsi/rsi-chess/compare/it0-patch0...it0-patch2), merged on 28 December ([#7534](https://github.com/official-stockfish/Stockfish/pull/7534)). Disservin measured +1.9 % with GCC and +1.4 % with Clang on Zen 3, Torom +1.0 % on Zen 5.
- [it0-patch6](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch6), the exact key after a move from [it0-patch9](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch9), and the accumulators that are kept from [it0-patch5](https://github.com/official-rsi/rsi-chess/compare/it0-patch0...it0-patch5): merged together on 28 December ([#7533](https://github.com/official-stockfish/Stockfish/pull/7533)). Torom measured +1.1 % on Zen 5.
- The smaller position state of [it0-patch9](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch9), and no history entries at a bonus of zero: merged on 29 December ([#7545](https://github.com/official-stockfish/Stockfish/pull/7545)).
- The first two fixes of [it0-patch7](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch7), merged on 30 December ([#7546](https://github.com/official-stockfish/Stockfish/pull/7546), [#7547](https://github.com/official-stockfish/Stockfish/pull/7547)).

## Result

20,000 games each on fishtest against `081a29c1`.

| Test | Time control | Elo (95 %) |
| --- | --- | --- |
| [STC](https://tests.stockfishchess.org/tests/view/6b2e5ffff71068189eef2803) | 10+0.1, 1 thread | **+21.1 ± 2.3** |
| [LTC](https://tests.stockfishchess.org/tests/view/6b2e64eef71068189eef2809) | 60+0.6, 1 thread | **+12.7 ± 2.2** |
| [VVLTC](https://tests.stockfishchess.org/tests/view/6b2e6501f71068189eef280b) | 60+0.6, 8 threads | **+17.8 ± 1.9** |

The loop optimised for the last line. By our estimate about 9 of these Elo come from speed (`main` is 11 % faster with 8 threads on an EPYC 9654, and 1 % is worth about 0.8 Elo) and 3 from the four networks. The rest should come from the small changes to threads and search, but our own games are too few to confirm it.

**Speed of `main`** against `081a29c1`: the row `main` in the [speed table](#speed) below has the ordinary computers. On GitHub's machines, built as a fishtest worker builds (95 %: ± 0.4 points with one thread, ± 0.8 with four):

| Processor | Build | Compiler | 1 thread | 4 threads |
| --- | --- | --- | --- | --- |
| AMD EPYC 7763 (Zen 3) | bmi2 | GCC 13 | +13.4 % | +10.7 % |
| | | GCC 15 | +12.2 % | +9.7 % |
| Intel Xeon 8573C | avx512icl | GCC 15 | +11.6 % | +8.9 % |
| AMD EPYC 9V45 (Zen 5) | avx512icl | GCC 13 | +10.0 % | +8.3 % |
| | | GCC 15 | +8.0 % | +6.2 % |
| Intel Xeon 6975P | avx512icl | GCC 13 | +9.8 % | +8.1 % |
| Intel Xeon 6975P, 6973P | avx512icl | GCC 15 | +7.3 % | +6.0 % |
| AMD EPYC 9V74 (Zen 4) | avx512icl | GCC 15 | +7.6 % | +6.7 % |
| Apple M1 (virtual) | apple-silicon | clang | +8.1 % | +7.4 % (3 threads) |
| ARM Neoverse-N2 | armv8-dotprod | GCC 13 | +6.2 % | +5.4 % |

With GCC 15 Stockfish itself is about 2 % faster and leaves less to gain. From four threads on the four networks play in turn, which costs 0.7 to 1.3 % on an EPYC 9654 and more on Intel servers.

### WDL model

`main` prints its scores with a model that was fitted with the official [WDL_model](https://github.com/official-stockfish/WDL_model) to games at 60+0.6: half of the weight comes from LTC (one thread), half from VVLTC (eight threads), and the positions of both sides count. The normalizing constant goes from 304 to **276**, so today's 91cp become 100cp. Moves and bench stay the same.

| Games | Number | Largest gap between the played win rate and the model's, evals 0.50 to 1.50 |
| --- | --- | --- |
| LTC: this version against itself | 200,333 | 2.6 points |
| VVLTC: 19,961 from [the test above](https://tests.stockfishchess.org/tests/view/6b2e6501f71068189eef280b), the others are our own | 27,906 | 4.5 points |

The size of a pawn is nearly the same at both time controls, but the change from draw to win is steeper with eight threads. So the model lies between the two. A fit to LTC alone is off by 0.8 points at LTC and by 7.6 points at VVLTC.

## How to use this

- **The number of a branch is its priority over all sections.** The tables below are sorted by it.
- **The branches belong to the maintainers from here on:** change, split, merge or drop them as you like.
- **Our own work comes first**, by expected gain and effort of review, because nobody is testing it yet. Then patches of other authors that are not in Stockfish. Last what already runs on fishtest.
- **Every patch stands alone** on `stockfish-main`, with one commit for each idea. The few that build on another patch say so.
- **All patches together give `main` back**: the merge of all of them has the bench 2939432 of `main`, and with 2, 4, 8 and 16 threads that run in a fixed order it gives the same output line by line. Two details are different on purpose and were set aside for this comparison: [it0-patch16](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch16) also ends a stopped search at once, and [it0-patch11](https://github.com/official-rsi/rsi-chess/compare/it0-patch10...it0-patch11) begins with eight threads instead of two. Two more change no move: the first commit of [it0-patch7](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch7) is a smaller cure than the one in `main`, and [it0-patch1](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch1) no longer keeps a missing network in memory. The new WDL model is only on `main`.
- A branch name links to the diff. The commit messages hold reasons, data and authors.
- **To test a patch and make a PR of it, put a tag on its branch and push:** `git commit --allow-empty -m "make-stockfish-patch"`. Claude then has the tests run one after the other and opens the PR when they have passed. The [contributing guidelines](CONTRIBUTING.md) have the options.

## Where to start

| Step | Branches | Test | Why |
| --- | --- | --- | --- |
| 1 | [it0-patch3](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch3) and [it0-patch4](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch4) | STC [0, 2] each | [it0-patch3](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch3): +1.3 % on fishtest's mix of machines. [it0-patch4](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch4): +3.7 % on Intel Xeons with the bmi2 build, +0.5 to +1.3 % on Zen 1 to 3, nothing with VNNI. A gain of 1 % needs about 110,000 games |
| 2 | [it0-patch15](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch15) | VVLTC [0, 2], then VVLTC [0.5, 2.5] | The small patch that reads best in our games with 8 threads (+2.0 ± 1.5 Elo) |
| 3 | [it0-patch1](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch1) | First a decision, then LTC SMP and VVLTC (`tests=ltc-smp,vvltc`) | The largest gain in our games with 8 threads (+3.7 ± 1.5 Elo). Are 414 MB more in the program acceptable? |
| 4 | [it0-patch7](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch7) | Review | The last two of its four fixes: a main line that ends in a stalemate is a draw also for Syzygy, and AMD Zen 4 and Zen 5 get the avx512icl build on Windows |

What is left of [it0-patch5](https://github.com/official-rsi/rsi-chess/compare/it0-patch0...it0-patch5) joins two moves into one update of the accumulator. It has to be measured anew on top of the newest Stockfish.

Speedups below 0.5 % cannot pass such a test reliably. [it0-patch9](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch9) is one of them and has to be judged by its speed and its code.

In the tables below, the last column names the tests. Where Claude would choose others by itself, the option for the tag stands beside them.

## Speed

All of these search the same tree as Stockfish: bench 2753196, and the same 18,697,482 nodes with `bench 64 1 17`. The speed is that of the patch alone on `081a29c1`. By our measurements 1 % of speed is worth about 0.8 Elo at 60+0.6.

| Branch | Patch | Speed alone, or over the branch it builds on (95 %) | Lines | Test it with |
| --- | --- | --- | --- | --- |
| **[it0-patch0](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch0)** | **One function for all updates of an accumulator**. *In Stockfish since 27 December.* The changed features write the addresses of their weight rows into one list, and one function goes through it for every kind of update. The weights are stored with an offset, so that two rows are added with one unpack and one multiplication whatever their signs are. The machine code of the updates shrinks to half. | +3.4 ± 0.4 % | +471 −662 | – |
| **[it0-patch2](https://github.com/official-rsi/rsi-chess/compare/it0-patch0...it0-patch2)** | **Weight rows in memory by what is on the board**. *In Stockfish since 28 December.* Rows that are used together lie together, and the list for Black is the one for White with one or two bits of each address changed. The network file stays the same. *Builds on [it0-patch0](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch0).* | +2.1 ± 0.7 % | +316 −236 | STC [0, 2] |
| **[it0-patch3](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch3)** | **Quiet moves picked by key, not sorted**. A quiet move becomes one number, 256 × score − its place in the list, when it is generated. The next move is the largest number below the last one. Of the 25 quiet moves of a list about 8 are asked for on average. The order is the same as before. | +1.3 ± 0.3 % | +564 −503 | STC [0, 2] |
| **[it0-patch4](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch4)** | **AVX2 without VNNI: fewer multiplications in the first layer**. Every second multiplication only widened sums from 16 to 32 bits. Now four chunks are added up in 16 bits and widened once: 20 multiplications instead of 32. A test of the inputs keeps this exact for any network. The output of the feature transformer stays at one place in memory. | +0.7 ± 0.4 % | +176 −12 | STC [0, 2] |
| **[it0-patch5](https://github.com/official-rsi/rsi-chess/compare/it0-patch0...it0-patch5)** | **Fewer updates of the accumulator**. *The second half is in Stockfish since 28 December.* Two moves become one update if the second takes the piece of the first. An accumulator that is still right, because the same move is searched again, is kept. *Builds on [it0-patch0](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch0).* | +0.8 ± 0.4 % | +194 −53 | STC [0, 2] |
| **[it0-patch6](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch6)** | **Pins and check squares only when asked for**. *In Stockfish since 28 December.* More than half of the nodes return before they look at a move and never need them. `gives_check()` answers its common case at the place of the call. Alone it hardly shows, on top of the other speed patches it brings +0.9 ± 0.4 %. | +0.2 ± 0.3 % | +57 −18 | STC [0, 2] |
| **[it0-patch8](https://github.com/official-rsi/rsi-chess/compare/it0-patch7...it0-patch8)** | **A thread that is not bound reads the network of its own memory node**. So far it read the copy of the first node, wherever it ran. That is every process with one thread, as on fishtest. *Builds on [it0-patch7](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch7).* | A process on the second socket of two EPYC 9654: +7.6 ± 0.6 %. No change with one memory node | +80 −27 | Speed on two sockets (`tests=none`) |
| **[it0-patch9](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch9)** | **A position state in four cache lines**. *In Stockfish since 28 and 29 December.* The placement of the pieces is no longer stored with every state. The exact repetition check takes moves back on a copy of the board instead, so nothing is less strict, and in 96 % of the nodes the test of one bit shows that there is no repetition to look for. States start at a cache line. | +0.4 ± 0.3 % | +120 −75 | STC [0, 2] |
| **[it0-patch12](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch12)** | **ARM: first layer of the network in fewer instructions**. The non-zero chunks are found for eight vectors at once instead of two, and a column of weights takes fewer instructions. | Neoverse-V3: +1.4 ± 0.2 %. Apple silicon still has to be measured on a real machine | +82 −63 | Speed on ARM (`tests=none`) |
| **[it0-patch13](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch13)** | **Network on huge pages also when many processes start at once**. One large request fails if memory is short at that moment, and all of the network stayed on small pages for the whole match. | Seven engines of each program started at once on an Intel Haswell with 23 GB, Linux 6.8: all of the network was on small pages in 13 of 14 starts, now nothing in 19 of 20. Speed in this state: +4.4 ± 1.3 %. No change with much free memory. Needs Linux 6.1 | +40 −16 | Speed under a match runner (`tests=none`) |
| **[it0-patch14](https://github.com/official-rsi/rsi-chess/compare/it0-patch0...it0-patch14)** | **The avx512 build without VNNI takes the 256-bit code**. Its only CPUs, Skylake servers and Skylake-X, lower their clock when 512-bit vectors and multiplications mix. This build played 31 % of the games of the VVLTC test above. Two lines of the Makefile, to be tested after [it0-patch0](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch0), [it0-patch2](https://github.com/official-rsi/rsi-chess/compare/it0-patch0...it0-patch2), [it0-patch3](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch3) and [it0-patch5](https://github.com/official-rsi/rsi-chess/compare/it0-patch0...it0-patch5). *Builds on [it0-patch0](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch0).* | Xeon Platinum 8124M (Skylake), one process with 8 threads, with all speed patches in both programs: +2.5 ± 0.9 %. Without the other speed patches our measurements do not agree yet, so it should come after them | +2 −1 | Speed on fishtest's workers with this build (`tests=none`) |

Speed of each patch alone on ordinary computers (number of them in brackets), one thread a process and all cores busy, built by the computers themselves with GCC 15. The last column weighs the kinds by the games they played in the VVLTC test above: avx512 31 %, bmi2 27 % (counted as half AMD, half Intel), avx2 15 %, avxvnni 11 %, avx512icl 10 %. The two Xeons are of the Cascade Lake generation, a stand-in for the Skylake servers and older Intel processors that run these builds on fishtest. **A reading below zero in this table is not a loss:** all of them lie within their error, so we saw no difference there.

| Per cent of speed (95 %) | AMD Zen 1 and 2, avx2 (9) | AMD Zen 3, bmi2 (7) | Intel Xeon, bmi2 (2) | Intel Core 13th, 14th, avxvnni (2) | Zen 4, Zen 5, Rocket Lake, avx512icl (3) | Intel Xeon, avx512 (2) | Mix of fishtest's machines |
| --- | --- | --- | --- | --- | --- | --- | --- |
| [it0-patch0](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch0) accumulator | +4.1 ± 1.4 | +3.6 ± 1.4 | +5.4 ± 0.6 | +4.7 ± 1.8 | +0.7 ± 0.8 | +2.5 ± 0.7 | +3.4 ± 0.4 |
| [it0-patch2](https://github.com/official-rsi/rsi-chess/compare/it0-patch0...it0-patch2) row order | +2.2 ± 0.9 | +1.2 ± 0.8 | +1.9 ± 1.5 | +0.8 ± 0.8 | +3.9 ± 5.3 | +2.3 ± 0.7 | +2.1 ± 0.7 |
| [it0-patch3](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch3) move picker | +0.5 ± 0.5 | +0.8 ± 0.6 | +1.9 ± 1.0 | +1.3 ± 0.6 | −0.1 ± 1.3 | +2.1 ± 0.7 | +1.3 ± 0.3 |
| [it0-patch4](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch4) first layer | +1.3 ± 0.7 | +0.5 ± 0.7 | +3.7 ± 0.7 | −0.3 ± 0.9 | +0.3 ± 0.6 | −0.1 ± 0.9 | +0.7 ± 0.4 |
| [it0-patch5](https://github.com/official-rsi/rsi-chess/compare/it0-patch0...it0-patch5) fewer updates | +1.3 ± 0.5 | +1.1 ± 0.6 | +0.9 ± 0.6 | +0.9 ± 0.5 | +1.3 ± 0.9 | +0.2 ± 1.1 | +0.8 ± 0.4 |
| [it0-patch6](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch6) check info | −0.0 ± 0.6 | +0.1 ± 0.6 | – | +0.2 ± 1.0 | −0.0 ± 0.7 | +0.5 ± 0.7 | +0.2 ± 0.3 |
| [it0-patch9](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch9) position | +0.3 ± 0.5 | +0.1 ± 0.7 | +0.4 ± 0.6 | +0.4 ± 0.6 | +0.3 ± 0.6 | +0.6 ± 0.8 | +0.4 ± 0.3 |
| [it0-patch13](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch13) huge pages | −0.2 ± 0.5 | −0.2 ± 0.5 | – | −0.2 ± 0.7 | −0.2 ± 0.7 | −0.1 ± 0.7 | −0.2 ± 0.3 |
| [it0-patch14](https://github.com/official-rsi/rsi-chess/compare/it0-patch0...it0-patch14) avx512 build | – | – | – | – | – | +0.6 ± 5.6 | – |
| [it0-patch28](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch28) no PIE | +0.4 ± 0.5 | +1.0 ± 0.9 | +0.7 ± 0.8 | +0.5 ± 0.6 | +0.6 ± 0.5 | +0.7 ± 0.7 | +0.7 ± 0.3 |
| All speed branches together, without [it0-patch6](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch6) | +13.1 ± 1.7 | +10.8 ± 1.3 | +15.2 ± 0.8 | +9.9 ± 1.1 | +8.0 ± 3.5 | +13.4 ± 7.3 | +12.2 ± 2.4 |
| `main` | +16.3 ± 1.3 | +13.2 ± 1.0 | +21.8 ± 0.8 | +13.7 ± 0.7 | +9.5 ± 1.5 | +19.8 ± 3.2 | +16.7 ± 1.1 |
| Control: a second build of the base | −0.3 ± 0.5 | −0.1 ± 0.5 | – | −0.1 ± 0.6 | −0.2 ± 0.6 | +0.1 ± 0.9 | −0.1 ± 0.4 |

**Together the branches still lack about 4 % of the speed of `main`.** We have found no single large piece that is missing. It is spread over many small ones, each of which shows less than 1 %: most of [the list below](#in-main-but-not-proposed-on-its-own), and what the shorter form of a patch gave up. We measure these pieces on top of the branches. What pays comes as further commits: the first is the early request of the histories in [it0-patch3](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch3) (+0.7 ± 0.5 % with 8 threads, not yet in the table), the lists of changed features in [it0-patch0](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch0) are next.

## Several threads

They change nothing with one thread. [it0-patch1](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch1) and [it0-patch16](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch16) begin at four threads. Strength was measured with 8 threads. With 64 threads a side there are only 498 games of `main` at 10+0.1, and they read 0 ± 13 Elo.

| Branch | Patch | Data (95 %) | Our games, 20+0.2, 8 threads (95 %) | Lines | Test it with |
| --- | --- | --- | --- | --- | --- |
| **[it0-patch1](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch1)** | **Four networks in turn from four threads on**. All threads evaluate with the same network and change it together every 65,536 nodes of the main thread. The mistakes of separate trainings partly cancel. They are the default network, `nn-c4ea7c94357a` (JackYuanWhiteBox), `nn-f40090073e75` (uploaded by Disservin) and `nn-891665d6141b` (uploaded by JackYuanWhiteBox). **Price:** the program grows by 138 MB for each network. | 8 threads at equal nodes: +3.3 ± 2.7 Elo in 10,620 games. Costs 0.7 to 1.3 % of speed | +3.7 ± 1.5 | +291 −82 | LTC SMP and VVLTC (`tests=ltc-smp,vvltc`), if the size is acceptable |
| **[it0-patch10](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch10)** | **More than eight threads: a continuation history for every two threads**. The most used entries are the same for all threads, so their cache lines travel between the cores all the time. The next step after [`f9b002cf`](https://github.com/official-stockfish/Stockfish/commit/f9b002cf). | Speed on two EPYC 9654: +7.2 ± 2.1 % with 32 threads, +15 ± 3 % with 96, +23 ± 6 % with 384. **The price: threads learn less from each other.** With 8 threads a like patch by Bartosz Paprzycki, one table for two threads, passed STC SMP ([+1.5 ± 1.1](https://tests.stockfishchess.org/tests/view/6a3d610c3036e45021aeb7cd)) and then **failed LTC SMP ([−2.9 ± 2.0](https://tests.stockfishchess.org/tests/view/6a40fafc3036e45021aebc22))**. Sharing one table among all threads passed with 8, 16 and 64 threads (`f9b002cf`) although it was slower | No change with 8 threads | +17 −9 | By hand (`tests=none`), not with 8 threads, where it changes nothing. 64 threads at 10+0.1, then a longer time control, because the like patch failed only there: 16 threads at 20+0.2, both [0.5, 2.5]. One table for every eight threads (`threadCount / 8` in `history.h`) keeps more of the sharing and +9.7 ± 4.4 % of the speed with 96 threads: worth testing first |
| **[it0-patch11](https://github.com/official-rsi/rsi-chess/compare/it0-patch10...it0-patch11)** | **Eight threads: histories of moves by halves of the L3 caches**. Threads on different halves of the L3 caches have histories of moves of their own. *Builds on [it0-patch10](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch10).* | 8 threads: +3.8 ± 1.6 % speed on a Ryzen 9 5900X, +0.8 to +1.7 % on an EPYC 9654. One L3 cache: no change. The price: threads learn less from each other, at equal nodes two sets read −1.2 ± 1.8 Elo. With four sets by thread number, a patch by Bartosz Paprzycki failed LTC SMP ([−2.9 ± 2.0](https://tests.stockfishchess.org/tests/view/6a40fafc3036e45021aebc22)) | No change on their CPUs | +124 −35 | LTC SMP, then VVLTC (`tests=ltc-smp,vvltc`): the price of less sharing shows at longer time controls. Workers with one L3 cache play the same as master |
| **[it0-patch16](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch16)** | **Leave an old first move when another thread has proved a better one**. A thread inside the first move of a PV node looks every 64 nodes whether the hash table holds a better move from a search at least as deep, and starts the node anew with it. | 6 ± 6 % fewer nodes to the same depth with 8 threads. It happens 27 times in a million nodes; in 60 % of the cases the proved move stays the best | +0.5 ± 1.5 | +95 −4 | LTC SMP and VVLTC (`tests=ltc-smp,vvltc`) |
| **[it0-patch18](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch18)** | **More time while the threads disagree**. The main thread counts how many threads hold each first move, and this count replaces the share of nodes in the time formula. The first idea to use the votes is by Bartosz Paprzycki ([test](https://tests.stockfishchess.org/tests/view/6b27e229356dabb25c64bb98)); another form of it runs now as [test](https://tests.stockfishchess.org/tests/view/6b2c35ee718fdce2b2196dd0), and only one of the two can go in. | In 1,628 moves of games at 60+0.6 the count foretells a later change of the move 1.4 times as well as the present factors. A move takes 1.01 ± 0.02 times the time | −0.3 ± 1.5 | +32 −5 | STC SMP and LTC SMP |

## Search: rules that have not been tested in Stockfish

Three small rules, two from the loop itself and one of another engine. Effects of this size are hard to see in our games, whose error is ± 1.5 Elo. The first one reads above zero with 8 threads, the others speak neither for nor against, so fishtest has to decide.

| Branch | Patch | Idea of | Our games, 20+0.2, 8 threads (95 %) | Our games, 60+0.6, 1 thread (95 %) | Lines | Test it with |
| --- | --- | --- | --- | --- | --- | --- |
| **[it0-patch15](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch15)** | **Correction histories learn from a best capture that loses material**. The value of a winning capture is mostly the material, so best captures are left out so far. A capture that loses material does not have this problem. | the authors of [Viridithas](https://github.com/cosmobobak/viridithas/blob/1573792cc67b324a48296aa3b325e4e0c9374912/src/search.rs#L1712-L1728) | +2.0 ± 1.5 | +0.6 ± 1.9 | +3 −3 | VVLTC [0, 2], then VVLTC [0.5, 2.5]; or STC and LTC |
| **[it0-patch17](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch17)** | **Less reduction if the hash entry holds a lower bound**. A search has already beaten a bound in such a node, so a fail low of the reduced searches is less credible there: its moves are reduced by 0.7 ply less. | RSI | −0.2 ± 1.5 | +0.5 ± 1.9 | +4 −0 | STC and LTC |
| **[it0-patch19](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch19)** | **Capture history learns from the static evaluation**. The histories of quiet moves already do: the change of the evaluation by a move is a first sign of its quality. | RSI | −0.0 ± 1.5 | −0.8 ± 1.9 | +4 −1 | STC and LTC |

## Fixes

No change of the search.

| Branch | Patch | Lines | Test it with |
| --- | --- | --- | --- |
| **[it0-patch7](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch7)** | **Four fixes, one commit each** | +65 −14 | Review |

1. *In Stockfish since 30 December ([#7546](https://github.com/official-stockfish/Stockfish/pull/7546)).* **Two builds could share a network that they store differently.** If they had the same version and path, the second one evaluated every position with the weights in the wrong places, without a message. The name of the shared network now also depends on size and time of the program file.
2. *In Stockfish since 30 December ([#7547](https://github.com/official-stockfish/Stockfish/pull/7547)).* **A data race** when the network is changed while several threads of a memory node ask for their copy. The thread sanitizer shows it.
3. **Tablebases:** a main line that ends in a stalemate is shown as a draw.
4. **Windows:** `ARCH=native` finds avx512icl on AMD Zen 4 and Zen 5. Cause and first cure by Bush3ro ([PR 7321](https://github.com/official-stockfish/Stockfish/pull/7321)).

## Ideas of other authors that are not in Stockfish

Patches that passed or came close on fishtest and are not in Stockfish today, brought to `081a29c1`. The fishtest figures are those of the authors' own tests, mostly on an older base. Our own games are too few for effects of this size: a reading below zero is not a proven loss, and among so many readings one or two lie outside their error by chance.

| Branch | Patch | Authors | Fishtest so far (95 %) | Our games, 20+0.2, 8 threads (95 %) | Lines | Test it with |
| --- | --- | --- | --- | --- | --- | --- |
| **[it0-patch20](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch20)** | **One continuation correction history for all threads of a memory node**. Like the other correction histories. In our form with atomic entries. | maximmasiutin ([PR 6658](https://github.com/official-stockfish/Stockfish/pull/6658)) | 8 threads, both passed: [+0.9 ± 0.5](https://tests.stockfishchess.org/tests/view/699fca9744b9136df1165df6) at 20+0.2, [+1.1 ± 0.9](https://tests.stockfishchess.org/tests/view/699df372eaae015cd278ee81) at 5+0.05 | +0.3 ± 1.5 | +14 −9 | STC SMP and LTC SMP |
| **[it0-patch21](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch21)** | **Singular extensions, six steps**. One commit each, see below. | AliceRoselia, FauziAkram, ergodice, Jochengehtab | See below | −0.2 ± 3.6 | +24 −10 | VVLTC [0, 2], then VVLTC [0.5, 2.5]: it touches `(*Scaler)` values |
| **[it0-patch22](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch22)** | **The hash move is always reduced less**. As from May 2025 until a simplification of May 2026, which was tested with one thread only. | shawnxu | VVLTC, both passed: [+2.0 ± 1.2](https://tests.stockfishchess.org/tests/view/682a0e3c6ec7634154f9a07e), [+0.6 ± 0.5](https://tests.stockfishchess.org/tests/view/682a45b16ec7634154f9a3b3) | −0.7 ± 1.5 | +1 −1 | VVLTC [0, 2], then VVLTC [0.5, 2.5] |
| **[it0-patch23](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch23)** | **ProbCut, two steps**. The hash move is searched one ply deeper. The further the quiescence search is above beta, the shallower the search. | ergodice, feeling4vibes | First step: [+0.7 ± 0.5](https://tests.stockfishchess.org/tests/view/679e626f0774dfd78deb0ca9) at LTC, passed, [+0.4 ± 0.6](https://tests.stockfishchess.org/tests/view/679ed0760774dfd78deb0edc) at VLTC (180+1.8), failed. Second step: [+0.3 ± 0.7](https://tests.stockfishchess.org/tests/view/6b09155c9f65cf9079e260bb) at LTC, failed | −1.4 ± 2.1 | +20 −3 | STC and LTC |
| **[it0-patch24](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch24)** | **Bonus of the best move, two steps**. Larger bonus for a best move from the back of the list. The hash move and history terms of the bonus never go below zero together. | sg | Second step at LTC: [+0.7 ± 0.9](https://tests.stockfishchess.org/tests/view/6aef2b8220cd2dc3f03d23d6), stopped, [+0.3 ± 0.7](https://tests.stockfishchess.org/tests/view/6af6c2198e7fb2e78bc1d3b3), failed | +0.0 ± 2.1 | +11 −3 | STC and LTC |
| **[it0-patch25](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch25)** | **Child futility: smaller margin without a hash move**. So far only without a hash entry. | kevlu8 | LTC: [+0.7 ± 0.6](https://tests.stockfishchess.org/tests/view/69214dac3b03dd3a060e62b2), stopped, [−0.1 ± 1.0](https://tests.stockfishchess.org/tests/view/6922a6edba083df4ca63c4dd), failed | −0.2 ± 1.5 | +1 −1 | STC and LTC |

The commits of [it0-patch21](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch21):

| Commit | Our games, 20+0.2, 8 threads (95 %) | Our games, 60+0.6, 1 thread (95 %) |
| --- | --- | --- |
| One ply more if the move before was singular too (AliceRoselia) | −0.7 ± 1.5 | +0.4 ± 1.9 |
| One ply less at cut nodes whose hash value reaches beta (FauziAkram) | −0.7 ± 1.5 | −0.5 ± 1.9 |
| Smaller margin if the hash entry is much deeper than the node (ergodice) | −1.0 ± 1.5 | +0.4 ± 1.9 |
| Easier double and triple extensions after a reduced move (ergodice) | +0.3 ± 1.5 | +0.4 ± 1.9 |
| `ttPv` from the hash entry after the excluded search (ergodice) | +1.4 ± 1.5 | −1.0 ± 1.9 |
| Excluded search one ply shallower at every second depth (Jochengehtab) | +0.5 ± 1.5 | +1.7 ± 1.9 |

The commits of [it0-patch23](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch23):

| Commit | Our games, 20+0.2, 8 threads (95 %) | Our games, 60+0.6, 1 thread (95 %) |
| --- | --- | --- |
| The hash move one ply deeper (ergodice) | −1.8 ± 1.5 | −0.5 ± 1.9 |
| Shallower the further the quiescence search is above beta (feeling4vibes) | +0.3 ± 1.5 | +0.5 ± 1.9 |

The two steps are separate commits, so each can also be tested alone.

## Already running on fishtest

They are part of `main`, but need no second test. The branches show our form.

| Branch | Patch | Author | Running test | Our games, 20+0.2, 8 threads (95 %) | Lines |
| --- | --- | --- | --- | --- | --- |
| **[it0-patch26](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch26)** | **Singular margins by the size of the excluded search**. LTC passed three times: [1](https://tests.stockfishchess.org/tests/view/6b072f9c9f65cf9079e25c30), [2](https://tests.stockfishchess.org/tests/view/6b077f3f9f65cf9079e25cef), [3](https://tests.stockfishchess.org/tests/view/6b157a8980f3ba5e49ec6c3b). | tsoj | [VVLTC](https://tests.stockfishchess.org/tests/view/6b1e938d9d928429d7ec58e9) | −0.6 ± 1.5 | +20 −0 |
| **[it0-patch27](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch27)** | **Hindsight: the ply given back grows with the reduction before**. STC [passed](https://tests.stockfishchess.org/tests/view/6b160d0f80f3ba5e49ec7536). | CoderProandTester | [LTC](https://tests.stockfishchess.org/tests/view/6b1eac8d9d928429d7ec5915) | +0.3 ± 1.5 | +3 −2 |
| **[it0-patch28](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch28)** | **No position independent executable on Linux** | vsnehank | [STC](https://tests.stockfishchess.org/tests/view/6b2a21d0718fdce2b2196c33) | Speed only | +11 −1 |

## What every branch has been through

Every commit was built and gives the bench in its message. The head of every branch went through what Stockfish's own CI does, on GitHub's machines. That was on `081a29c1`; moving the branches onto `2ff5946d` changed no line of any patch. There every commit was built once more, and the merge of all patches went through these checks as a whole.

- **Compilers:** GCC 10 to 16, Clang 11 to 23, MSVC (`/W3 /WX /permissive-`) and MinGW, every warning an error.
- **Targets:** x86-64 from sse2 to avx512icl, x86-32, general-32 and general-64, ARMv8 with and without dot product, Apple silicon, Intel Macs, and the universal programs with their limit of 150 MB. The bench is the same on all of them. The AVX-512 programs ran on our own computers.
- **Tests:** `reprosearch`, the instrumented tests plain and with the address, undefined behaviour and thread sanitizer, a build with all asserts, `include-what-you-use` and clang-format 20. The 20 positions of `perft.sh` ran on our own computers.
- **Several threads:** a bench with one thread does not see these patches. We ran them with 4 and 8 threads that take turns in a fixed order, so that the output is the same every time, and compared it with the program that played our games: equal line by line.
- **Review:** an agent that had not written the patch has read every one of them.

## How the numbers were measured

<details><summary>Speed races and games</summary>

**Speed.** Both programs are built with `make profile-build`, each at least three times, because two builds of the same code differ by up to 1 % by the luck of the profile. They run in turns on the same cores. The error covers starts and builds.

**Our games.** One program holds all functional patches behind switches. In every pair of games each patch is on for one player and off for the other, by chance, and the two games of a pair are played with colours reversed. So every game says something about every patch, and the error is the same for all. With one switch on, the program plays like the branch of that patch, node for node, also with eight threads that run in step. A reading is the gain on top of a random half of the other patches.

39,858 games at 20+0.2 with 8 threads and 256 MB of hash, 26,316 games at 60+0.6 with one thread and 64 MB, clocks scaled to fishtest's reference speed, openings from `UHO_4852_v1`, adjudication as on fishtest and a resign rule for both sides. Two checks run along. A switch that does nothing reads −0.1 ± 1.5 with 8 threads and +0.1 ± 1.9 with one. A switch that burns 5 % of the clock reads −5.6 ± 1.5 and −4.5 ± 1.9.

</details>

## In `main`, but not proposed on its own

<details><summary>Parts of the full diff that show no gain by themselves, or too little for their code</summary>

Speeds alone on `081a29c1`, 95 %, on ordinary computers with GCC 15 if nothing else is said.

- **A hash entry read and written as one number,** so that move, value and depth always come from the same write: +0.3 ± 0.2 % on an EPYC 9654, −0.1 ± 0.1 % on 24 ordinary computers.
- **Updates of the histories with fewer and earlier memory accesses:** +0.4 ± 0.2 % on an EPYC 9654, 0.0 ± 0.2 % on 24 ordinary computers.
- **Search:** the sums of the reduction without branches (−0.3 ± 0.3 %), a stack entry of one cache line and the members of `Worker` in the order of their use (−0.1 ± 0.2 %), constant divisions without the division instruction (−0.2 ± 0.3 %), the hash entry requested before the exchange test (−0.4 ± 0.2 %), six histories of a quiet move updated in one step with AVX2 (+0.1 ± 0.3 %).
- **Move picker:** captures and evasions written two at a time and keys updated without branches (together −0.2 ± 0.1 %). On top of all speed branches: a generator without a jump on the number of moves (+0.2 ± 0.3 % on Zen 1 to 3, +0.5 ± 0.3 % on an Intel Xeon Gold 6240 with the bmi2 build).
- **Network:** layer stack and piece-square block kept in the position state (+0.1 ± 0.3 %), the rows of the second side requested while the first one is added (0.0 ± 0.3 %).
- **Threats with AVX-512 ICL**, found from both squares of a move at once: +1.2 ± 0.4 % on servers, +0.2 ± 1.6 % on three ordinary computers, 300 lines. [A test of Mineta](https://tests.stockfishchess.org/tests/view/6b2ca59a718fdce2b2196e14) worked at the same place.
- **No instructions with 16-bit constants** in the hot paths: only Skylake servers show it (+0.6 ± 0.2 %). [A test of joeyhlu](https://tests.stockfishchess.org/tests/view/6b2f31bef71068189eef2909) of the same idea is running.
- **Prefetch of the correction histories by field** (Bartosz Paprzycki): not visible in our races (+0.1 ± 0.3 %), and it [runs on fishtest](https://tests.stockfishchess.org/tests/view/6b2123fd01de54bfcf119967) already.
- **Huge pages for the network on Linux before 6.1**, by way of a child process: +2.9 ± 0.1 % there, but much code for old kernels.
- **Compiler options** `-fcf-protection=none -fno-plt` next to the one of [it0-patch28](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch28): not visible beyond it.

</details>

## Merging

Most pairs of branches merge by themselves. These touch the same lines, so the second one to be merged needs a small change by hand (numbers of the branches): 1 with 8 and 11, 2 with 5, 3 with 6, 11 and 24, 8 with 11, 10 with 20, 21 with 26. Two functions need it without a conflict. With [it0-patch1](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch1) and [it0-patch5](https://github.com/official-rsi/rsi-chess/compare/it0-patch0...it0-patch5), `AccumulatorStack::forget()` must reset `computedKey` with `fill(0)`, because `computed` is a function then. With [it0-patch1](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch1) and [it0-patch8](https://github.com/official-rsi/rsi-chess/compare/it0-patch7...it0-patch8), `change_network()` must also set `localNetwork`, and `search.cpp` no longer needs the include of `nnue/network.h`.

Tests of other authors that run at the moment and touch the same lines:

| Branch | Running tests |
| --- | --- |
| [it0-patch3](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch3) move picker | [i16-rb](https://tests.stockfishchess.org/tests/view/6b276a12356dabb25c64bb29) by 0x539, [i16-rb, LTC](https://tests.stockfishchess.org/tests/view/6b2d3c26718fdce2b2196e97) by 0x539, [mp-filter-ttmove](https://tests.stockfishchess.org/tests/view/6b24d3b1356dabb25c64b73c) by 0x539, [MP_AVX512](https://tests.stockfishchess.org/tests/view/6b2c2540718fdce2b2196dc3) by Fisherman, [14008](https://tests.stockfishchess.org/tests/view/6b281ed4718fdce2b21969a4) by FauziAkram |
| [it0-patch4](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch4) first layer | [nnue-sparse-affine-loop](https://tests.stockfishchess.org/tests/view/6b22d13701de54bfcf119b01) by Bartosz Paprzycki |
| [it0-patch8](https://github.com/official-rsi/rsi-chess/compare/it0-patch7...it0-patch8) memory nodes | [remove-redundant-nnue-replication](https://tests.stockfishchess.org/tests/view/6b2eda40f71068189eef289d) by THRedLeader |
| [it0-patch12](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch12) first layer on ARM | [nnue-sparse-affine-loop](https://tests.stockfishchess.org/tests/view/6b22d13701de54bfcf119b01) by Bartosz Paprzycki |
| [it0-patch18](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch18) time by votes | [smp-thread-disagreement-v1-fixed](https://tests.stockfishchess.org/tests/view/6b2c35ee718fdce2b2196dd0) by Bartosz Paprzycki |
| [it0-patch20](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch20) shared corrections | [crosscorr](https://tests.stockfishchess.org/tests/view/6b2e83abf71068189eef281c) by 87flowers |
| [it0-patch21](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch21) singular extensions | [search-singular-node-surprise](https://tests.stockfishchess.org/tests/view/6b2af887718fdce2b2196d05) by CoderProandTester |

## Build and try `main`

`make -j build` in `src` as usual; `make net` fetches the four networks. With `-DNNUE_EMBEDDING_OFF` they are not built into the program (554 MB with them) and have to lie beside it. Setting `EvalFile` to another network plays that one alone; `EvalFile2` to `EvalFile4` name the others. On Intel Macs the four built-in networks are too much for the linker, and the universal programs would exceed their limit of 150 MB: there, too, `-DNNUE_EMBEDDING_OFF` helps. [it0-patch1](https://github.com/official-rsi/rsi-chess/compare/stockfish-main...it0-patch1) solves both.

## Credits

Patches, networks and ideas by AliceRoselia, Bartosz Paprzycki (bobbypaper on fishtest), CoderProandTester, Disservin, ergodice, FauziAkram, feeling4vibes (mike-vel), JackYuanWhiteBox (JackYBT), Jochengehtab, kevlu8, maximmasiutin, Mineta, sg (locutus2), shawnxu, tsoj, vsnehank and the authors of Viridithas are named at each patch.
