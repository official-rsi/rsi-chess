# Iteration 1: version 13 of the loop

[Front page](README.md) · [Iteration 0](it0.md) · [Contributing guidelines](CONTRIBUTING.md)

[`main`](https://github.com/official-rsi/rsi-chess/tree/main) is Stockfish [`69c51ed5`](https://github.com/official-stockfish/Stockfish/commit/69c51ed57190ebea7076a33e1caa447cf8fcb9bf) (31 December 2026) plus one commit with everything the loop has found. The branch [`it1-commits`](https://github.com/official-rsi/rsi-chess/commits/it1-commits) has a commit for each change since version 12.

## Result

20,000 games each on Fishtest against [iteration 0](it0.md), book `UHO_Lichess_90110_v1`:

| Test | Time control | Elo (95 %) |
| --- | --- | --- |
| [VVLTC](https://tests.stockfishchess.org/tests/view/6b3593647628cc4accf9af98) | 60+0.6, 8 threads | **+18.7 ± 2.1** |
| [LTC](https://tests.stockfishchess.org/tests/view/6b359c067628cc4accf9afaf) | 60+0.6, 1 thread | −8.4 ± 2.3 |

The loop optimised for the first line only. Below four threads the first network plays alone, and it was trained as a member of a team of eight. In our games the loss with one thread comes from this network (−9.9 ± 5.7 Elo) and not from the search (−0.1 ± 5.7). None of the proposals on the front page contains it.

## What is new

**Eight networks take turns, from four threads on** ([commit](https://github.com/official-rsi/rsi-chess/commit/571bec9925531f3ab54e4eb24d4fad777171864c); four in iteration 0). They started as eight public networks, each from a training run of its own, and were then trained on together with the public trainer and public data: all eight see the same positions, and the loss of each is a mix of its own error and the error of the mean of all eight, so that each learns what the others get wrong. Our games give about +6 ± 5 Elo for the networks. The program with all eight built in is 1.1 GB large. *Too large for Stockfish as it is; four public networks are [proposed alone](https://github.com/official-rsi/rsi-chess/pull/3).*

**Changes of the search.** These twelve read above zero in our games at 60+0.6 with 8 threads:

| Change | In a sentence | Idea of | Elo (95 %) |
| --- | --- | --- | --- |
| [Half as many quiet moves far beyond the iteration](https://github.com/official-rsi/rsi-chess/commit/7940149e3f01167535c4a51690759b925db8611f) | Where ply and remaining depth together are more than four plies beyond the depth of the iteration, the limit for quiet moves is half as high. **[Proposed alone](https://github.com/official-rsi/rsi-chess/pull/1).** | Loop | +1.8 ± 0.8 |
| [The corrections learn by the size of the search, not by its depth alone](https://github.com/official-rsi/rsi-chess/commit/f23a9933fa3f23c91fdaae9503d776f21e2d1b21) | Half of the weight is the depth, as before, the other half the logarithm of the nodes that the search took. | fwoodruff | +1.3 ± 1.2 |
| [Shallow pruning waits two plies longer in long lines](https://github.com/official-rsi/rsi-chess/commit/1024700f3da90f3b1d8471dbe916aae10d7aef7f) | Nine plies or more beyond the depth of the iteration, the limits of shallow pruning are those of a depth two plies higher. | Loop | +1.0 ± 0.7 |
| [The singular search is two plies less deep in shorter lines](https://github.com/official-rsi/rsi-chess/commit/ce2534cf0237bc121d0aa1004a03ed53e042c301) | Eight plies or less beyond the depth of the iteration, the search without the hash move goes two plies less deep. | Loop | +0.9 ± 0.6 |
| [No null move in front of a singular search](https://github.com/official-rsi/rsi-chess/commit/4ce8f96c46e544b2538fb84627ecfc18304b9c9b) | The search without the hash move says more about the node than the null move. | Reckless | +0.9 ± 0.7 |
| [Quiescence searches a quiet hash move](https://github.com/official-rsi/rsi-chess/commit/d5659277e3d9b9344117096f560203b398c5f01d) | If its entry comes from a real search. | CoderProandTester | +0.8 ± 0.5 |
| [Larger lessons for the histories where the move before was no capture](https://github.com/official-rsi/rsi-chess/commit/9a4176e59393f2a6f6441a10ef78c74e92f344e0) | Bonus and malus of all histories are an eighth larger there. | Loop | +0.7 ± 0.7 |
| [A capture of equal value becomes the best move](https://github.com/official-rsi/rsi-chess/commit/4516d12968c25cd050bcb862d5661aa1a9650a37) | So far a later move of equal value took over by chance, at one node in eight. | Nonlinear | +0.7 ± 0.7 |
| [A hash move below the depth of the singular search goes a ply deeper](https://github.com/official-rsi/rsi-chess/commit/c552c8d2a315ef8a87eaaa77c4a556f0c51d3b10) | If its entry is a lower bound and the static value lies well below alpha. | Stormphrax, Reckless | +0.7 ± 0.6 |
| [The move count of a node survives its singular search](https://github.com/official-rsi/rsi-chess/commit/3c5e0a166b67b3a05284186f173dfc8a518206b3) | The search without the hash move left its own move count in the stack, and the next node read it. A fix. | Loop | +0.6 ± 0.5 |
| [A quiet hash move loses when the others reach beta without it](https://github.com/official-rsi/rsi-chess/commit/e9e6405d944d9245801ce1b37e7473d358b7b59b) | After a multi-cut it gets a malus in the histories. | Stockfish of 2024 | +0.5 ± 0.4 |
| [A capture has to bring more to stay in front of the quiet moves](https://github.com/official-rsi/rsi-chess/commit/0991c882372d4a0fffab7f6a1bd3a664a313fd92) | The line of the exchange test that sends a capture behind them lies 200 higher. | Reckless | +0.5 ± 0.5 |

How to read this: one program holds all changes behind switches, and in every pair of games each of them is on for one player and off for the other, by chance. So every game says something about every change. Our games use openings of our own and end as soon as the result is clear, so the readings are scaled to Fishtest's old book. The largest of many readings are partly luck, and a change can be worth less without the others. Added up they give more than the 49 changes brought together: +3.9 ± 3.7 Elo in a direct match.

<details><summary>The other changes of the search: no reading of their own above the error, kept because the best estimate was positive</summary>

The first nine commits of the branch are not in this list: they only take back steps of version 12.

- [After a value below the window the root is searched less deep, too](https://github.com/official-rsi/rsi-chess/commit/a0a857bb1a0bfce2f8bb08e7d43eb2d95f5588f4)
- [More margin for quiet moves while the best value is low](https://github.com/official-rsi/rsi-chess/commit/d0eeb76319664180c1835be146e7aa0ab35be699)
- [Captures no longer count for the limit of quiet moves](https://github.com/official-rsi/rsi-chess/commit/1f7a0b0b2ea36eae9cb608106f010baae6006594)
- [Two thirds of the quiet moves where a node does not improve](https://github.com/official-rsi/rsi-chess/commit/2a06496c8fae056525248f603586ee01729fa512)
- [A reduced search that gained little is followed by a shallower one](https://github.com/official-rsi/rsi-chess/commit/ba1fc6076aa7b6b253c130b23e1cb9473c771012)
- [The value of an entry that is much too shallow does not replace the static value](https://github.com/official-rsi/rsi-chess/commit/079ef2453a4549b2762a11a476013c7c37829b7f)
- [Moves at a node of depth 2 are not reduced](https://github.com/official-rsi/rsi-chess/commit/09fb689861350c3bdc32a251c78f0591e956f0d9)
- [Reductions follow the place in the line](https://github.com/official-rsi/rsi-chess/commit/2ca559e2dc267c8bf211afc837376b9ed751ca30)
- [A move reduced by more than ten plies gets the quiescence search only](https://github.com/official-rsi/rsi-chess/commit/104ea5f266348a8717fcc3c85e1532dd7836583b)
- [A refutation known in advance teaches the move before](https://github.com/official-rsi/rsi-chess/commit/d63b6a736ea05a8fa5152a768cb296d5a3843408)
- [The pawn history knows the bishops](https://github.com/official-rsi/rsi-chess/commit/40798110b182b36efbaf69fe16b5f65e68523e56)
- [The search without the hash move is not ended by the static value](https://github.com/official-rsi/rsi-chess/commit/b34964babbfa2c4f0e62fec89c01c4205f877469)
- [A deeper null move search where a thread finds more positions than usual in the hash table](https://github.com/official-rsi/rsi-chess/commit/a8254c4a681f4c3463e2bfb53c088aeab60cc9f7)
- [A null move may answer a null move](https://github.com/official-rsi/rsi-chess/commit/bfc74c2783f3219b8b9001ea4df4eb057eeb4353)
- [After reduced moves that came out near the static value the later ones are searched less deep](https://github.com/official-rsi/rsi-chess/commit/66f78749dab727f5cc4c637a64508ddf8b68599b)
- [In check the depth no longer changes behind a reduced move](https://github.com/official-rsi/rsi-chess/commit/853f2edc9204794f2d94d21d8c755d027e156171)
- [The margin of the singular search follows the record of the hash move](https://github.com/official-rsi/rsi-chess/commit/7352e8f8fafba3a9d9e5bd296f108dccc4f1fedf)
- [Less reduction where a thread finds more positions than usual in the hash table](https://github.com/official-rsi/rsi-chess/commit/f1bd5f25e693a82cedb06961366bf9528e089454)
- [The quiet move before a successful ProbCut loses in the histories](https://github.com/official-rsi/rsi-chess/commit/af99be2ba223c4c5d4c93ce0a152ca74d98ca115)
- [Every second move of a game begins in the middle of the turn of the networks](https://github.com/official-rsi/rsi-chess/commit/3e6df434b290f419d4a0f962cafc54df8653cb95)
- [The value of the hash table counts at the gate of the null move](https://github.com/official-rsi/rsi-chess/commit/94c3392be3410d1cdc949960629f66d3d184eff7)
- [The change of the static value teaches only what the hash table does not know better](https://github.com/official-rsi/rsi-chess/commit/286649b6a33789ff3d35a665b61916c89d8c65fa)
- [Futility of captures asks the exchange](https://github.com/official-rsi/rsi-chess/commit/416da7ff51f0a77e0cc99ae6c67b100ee0fd07a5)
- [Expected all-nodes reduce their moves much less](https://github.com/official-rsi/rsi-chess/commit/14f95351b61f16738aa2e3db96f88b9476960979)
- [No cut by the static value by a hair](https://github.com/official-rsi/rsi-chess/commit/f6252ef1a6f64e7536c48c2e7b57a864b7a6c1bb)
- [Every thread keeps its own last bounds](https://github.com/official-rsi/rsi-chess/commit/170154fbe91aace54c0b8de92456e8829d0d93da)
- [Tune 2 constants of the search](https://github.com/official-rsi/rsi-chess/commit/7bc33b5a38b4ddc0e2283c909fe25b825e2b642c)

</details>

**Win/draw/loss model** ([commit](https://github.com/official-rsi/rsi-chess/commit/0dd2e53416b7cfc8fbc9a5b7f98d25ed67d74601)): fitted to the games of the new networks, 100cp are an even chance to win at 60+0.6.

**Same moves, less work:** [what the moves of a node share](https://github.com/official-rsi/rsi-chess/commit/12285b76758332c2a9a55638303c2c98240e0182) and four small ones after it.

## Build and try it

`make -j build` in `src` as usual; `make net` fetches the eight networks. With `-DNNUE_EMBEDDING_OFF` they are not built into the program and have to lie beside it. Setting `EvalFile` to another network plays that one alone.

## How it was checked

- The same bench, 2450991, in 12 builds with GCC and Clang, from general-64 to avx512icl, without a warning. Every commit of `it1-commits` was built on Stockfish of 29 December and has the bench in its message. On that of 31 December the first and the last one were built again, with the same bench.
- The searches of the program that played our games and of this code were compared line by line with 6 and 8 threads: no difference.
- Address, undefined behaviour and thread sanitizer, and a build with all asserts: nothing reported.
