# Contributing to Stockfish RSI

**Goal:** Get as much Elo as possible from RSI into Stockfish main, as quickly as possible, while maintaining high code standards.

The [front page](README.md) shows the three patches that the loop proposes next. The overviews hold the rest: [iteration 1](it1.md) and [iteration 0](it0.md).

## Who does what

- **[Viren6](https://github.com/Viren6) develops the RSI loop** that finds the improvements, and brings each new best version to `main`.
- **Maintainers own the patches.** They decide how each one is cleaned up, tested and prepared for Stockfish main.
- **Every patch gets independent scrutiny.** Nothing goes upstream on one person's word alone, which should also help with concerns about AI slop.

## Branches

| Branch | Purpose |
| --- | --- |
| `main` | Stockfish main plus the newest version of the loop in one commit. Only Viren6 can push to it |
| `stockfish-main` | Always in sync with Stockfish main. Use it as the base for patches where needed |
| `it1-NAME` | A patch that is proposed on the front page, alone and on the newest Stockfish main, with a draft pull request |
| `it1-commits` | One commit for each change of iteration 1 |
| `it0-patch0` to `it0-patch28` | The patches of iteration 0, sorted by priority when they were made |
| `it0-overview`, `it1-overview` | `main` as it was at the end of each iteration |

Viren6 creates the first version of these branches. From there they belong to the maintainers, with feedback from the community. **Maintainers can push to every branch except `main`.**

`main` is updated whenever the loop has a new best version: with the newest Stockfish main, the full diff as a single commit and an overview.

## Pick a proposal

The loop always proposes three patches, each in a [draft pull request](https://github.com/official-rsi/rsi-chess/pulls) of its own. Any member can answer there:

- **Test it:** write `make-stockfish-patch` in a comment or a review. Without options the patch gets the tests that its pull request recommends. Everything after that is described below.
- **Reject it:** close the pull request and say why. The next patch takes its place.
- **None of the three:** say so in any of them, with a word on what you would rather see.

What you write there decides what is proposed next. Claude reads it every 5 minutes. As long as nobody else pushes to the branch of a proposal, Claude keeps it on the newest Stockfish main with a merge, at most once a day.

## From a branch to a Stockfish PR

Write `make-stockfish-patch` into the message of the last commit and push the branch, or into a comment on a proposal:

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

If the code is already pushed and has no pull request here, add an empty commit: `git commit --allow-empty -m "make-stockfish-patch"`. Claude then takes title and description from the commits below it, or writes them if there are none.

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
- **The text in Fishtest's info box** is one line of about ten words that says what the change does. If the title of your commit says it, Claude takes the title. Reasons and data stay in the commit message. A second line thanks the member who asked for the test: "Thanks to check by: NAME".
- **Whoever checked a patch becomes a co-author of its PR.** That is every member who asked for its tests, by a tagged commit or a comment, next to the authors of the patch.
- **The text of a PR is short and direct.** Claude shortens commit messages of more than 100 words. To choose the words yourself, write them into the empty commit that asks for the PR. For the patches of the loop (branches that begin with `it0-` or `it1-`) the first line says that they come from an LLM recursive improvement loop.
- **No LLM is named as author or co-author of a PR.** Stockfish's maintainers asked for that. Claude leaves such lines out when it opens the PR.
- **Tests that you ran by hand count too.** Put their links into the commit message.
- **A patch on top of another one** gets its PR when the other one is in Stockfish.
- **Claude never force-pushes.** When an open PR gets a new version, its branch gets one more commit.
- Claude looks for pushes and comments of members of the organisation every 5 minutes. On Fishtest every test still needs the usual approval.

[Stockfish's own guidelines](../CONTRIBUTING.md) apply too. New contributors add themselves to `AUTHORS`.
