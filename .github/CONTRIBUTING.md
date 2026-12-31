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
2. It chooses the tests that Stockfish wants for this kind of change and prepares the first one for Fishtest.
3. When a test has passed, it prepares the next one.
4. When all have passed, it opens the PR on the newest Stockfish main: one formatted commit with title, description, test results, co-authors and bench. The text holds only confirmed figures. A loss on some processor that nobody has confirmed goes under the PR as a comment instead. If the commit message shows how to reproduce a bug, that passage goes into the PR word for word, after it has been run again on the newest Stockfish.

Every step shows up as a status of the commit, with a link. If a test fails, the run ends there.

**For now, a person submits the tests.** Fishtest does not take tests from a program yet, so Viren6 submits them with the values that Claude prepares. You can also do it yourself: Claude finds a test with the right branches, bounds and time control, whoever submitted it, and goes on from there.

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
| `arch` | every build | `arch=bmi2` or `arch=avx2,bmi2`: only machines with such a build play |
| `base` | `stockfish-main`. For an `it0-patchN` that builds on another one: that one | `base=it0-patch1` |
| `pr` | `yes` | `pr=no` for the tests alone |

The tests are `stc`, `ltc`, `vltc`, `vvltc`, `stc-smp` and `ltc-smp`, with the settings of Fishtest's form (VVLTC is its "VLTC SMP"). Other bounds go in brackets.

`arch` goes into Fishtest's arch filter, which is a regular expression: `arch=avx512` takes `avx512icl` too, `arch=avx512$` does not. A result from some builds counts for these builds only: without the option, or with another one, the test is asked for again.

### Good to know

- **If your branch is behind Stockfish master,** the commit gets a warning. It says how many commits are missing and whether they conflict with yours. The run goes on, but a rebase now is better than a conflict after the tests.
- **A rebase needs no new tests.** Push the rebased branch, tag included, and the run goes on where it was.
- **A new version starts a new run.** Its commit needs the tag too. Please stop the test of the old version on Fishtest, if one is still running.
- **To stop a run,** delete the branch, or push it without the tagged commit.
- **The text in Fishtest's info box** is one line of about ten words that says what the change does. If the title of your commit says it, Claude takes the title. Reasons and data stay in the commit message. A second line thanks the member who pushed the commit: "Thanks to check by: NAME".
- **Whoever checked a patch becomes a co-author of its PR.** That is every member who pushed a tagged commit for it, next to the authors of the patch.
- **The text of a PR is short and direct.** Claude shortens commit messages of more than 100 words. To choose the words yourself, write them into the empty commit that asks for the PR. For the patches of the loop (`it0-patch0` and so on) the first line says that they come from an LLM recursive improvement loop.
- **No LLM is named as author or co-author of a PR.** Stockfish's maintainers asked for that. Claude leaves such lines out when it opens the PR.
- **Tests that you ran by hand count too.** Put their links into the commit message.
- **A patch on top of another one** gets its PR when the other one is in Stockfish.
- **Claude never force-pushes.** When an open PR gets a new version, its branch gets one more commit.
- Claude looks for pushes of members of the organisation every 5 minutes. On Fishtest every test still needs the usual approval.

[Stockfish's own guidelines](../CONTRIBUTING.md) apply too. New contributors add themselves to `AUTHORS`.
