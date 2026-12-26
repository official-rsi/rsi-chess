# Contributing to Stockfish RSI

**Goal:** Get as much Elo as possible from RSI into Stockfish main, as quickly as possible, while maintaining high code standards.

The patches of the current iteration, sorted by priority, are in the [overview](README.md).

## Who does what

- **[Viren6](https://github.com/Viren6) develops the RSI loop** that finds the improvements, and brings each new best version to `main`.
- **Maintainers own the patches.** They decide how each one is cleaned up, tested and prepared for Stockfish main.
- **Every patch gets independent scrutiny.** Nothing goes upstream on one person's word alone, which should also help with concerns about AI slop.

## Branches

| Branch | Purpose |
| --- | --- |
| `main` | The newest state of the loop. Only Viren6 can push to it |
| `stockfish-main` | Always in sync with Stockfish main. Use it as the base for patches where needed |
| `it0-overview` | Overview of this iteration of the loop |
| `it0-patch0` | Highest-priority patch |
| `it0-patch1` | Second-highest-priority patch, and so on |

Viren6 creates the first version of these branches. From there they belong to the maintainers, with feedback from the community. **Maintainers can push to every branch except `main`.**

`main` is updated whenever the loop has a new best version: straight away with the full diff as a single commit and a first overview, later with cleanups and the final overview.

The overview shows how the diff is split into sections and patches, with a link to each branch. It also says which patches are already being tested and names co-authors where applicable.

## From a branch to a Stockfish PR

Write `make-stockfish-patch` into the message of the last commit and push the branch:

```
Simplify LMR condition make-stockfish-patch
```

That is all. Claude does the rest:

1. It reviews the diff for safety, because volunteers will run the code, and has it built.
2. It chooses the tests that Stockfish wants for this kind of change and submits the first one to Fishtest.
3. When a test has passed, it submits the next one.
4. When all have passed, it opens the PR on the newest Stockfish main: one formatted commit with title, description, test results, co-authors and bench.

Every step shows up as a status of the commit, with a link. If a test fails, the run ends there.

If the code is already pushed, add an empty commit: `git commit --allow-empty -m "make-stockfish-patch"`. Claude then takes title and description from the commits below it, or writes them if there are none.

### Tests that Claude chooses

| Change | Tests |
| --- | --- |
| Functional change | STC, then LTC |
| Functional change at a value marked `(*Scaler)`, or meant for long time controls | VVLTC [0, 2], then VVLTC [0.5, 2.5] |
| Acts only with several threads | STC SMP, then LTC SMP |
| Simplification, or a fix that changes the play | STC, then LTC, both with [-1.75, 0.25] |
| Speedup | STC |
| Cleanup, or a change that Fishtest's games cannot show | none, the PR comes at once |

### Options

Nobody needs them. To decide something yourself, write it behind the tag:

```
Simplify LMR condition make-stockfish-patch tests=vvltc[0,2],vvltc priority=0
```

| Option | Default | Example |
| --- | --- | --- |
| `tests` | chosen by Claude | `tests=stc,ltc` or `tests=none` |
| `priority` | `1` | `priority=0` |
| `throughput` | `100` (%), `50` for VLTC and VVLTC | `throughput=50` |
| `base` | `stockfish-main`. For an `it0-patchN` that builds on another one: that one | `base=it0-patch1` |
| `pr` | `yes` | `pr=no` for the tests alone |

The tests are `stc`, `ltc`, `vltc`, `vvltc`, `stc-smp` and `ltc-smp`, with the settings of Fishtest's form (VVLTC is its "VLTC SMP"). Other bounds go in brackets.

### Good to know

- **A rebase needs no new tests.** Push the rebased branch, tag included, and the run goes on where it was.
- **A new version starts a new run.** Its commit needs the tag too. The test of the old version is stopped.
- **To stop a run,** delete the branch, or push it without the tagged commit.
- **The text in Fishtest's info box** is one line of about ten words that says what the change does. If the title of your commit says it, Claude takes the title. Reasons and data stay in the commit message.
- **Tests that you ran by hand count too.** Put their links into the commit message.
- **A patch on top of another one** gets its PR when the other one is in Stockfish.
- Claude looks for pushes of members of the organisation every 15 minutes. On Fishtest every test still needs the usual approval.

[Stockfish's own guidelines](../CONTRIBUTING.md) apply too. New contributors add themselves to `AUTHORS`.
