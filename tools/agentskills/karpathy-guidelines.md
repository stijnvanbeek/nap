---
name: karpathy-guidelines
description: |
  Reduce common LLM coding mistakes: surface assumptions, simplest code, surgical changes, verifiable goals. Triggers on "keep it simple", "surgical change", "tell me your assumptions first".
---

# Karpathy Guidelines

Behavioral rules that cut the most common LLM coding mistakes, distilled from
Andrej Karpathy's observations on how coding agents go wrong. They bias
toward caution over speed; for trivial tasks, use judgment.

## When to use

Triggers when the user says:

- "keep it simple" or "don't over-engineer this"
- "make a surgical change"
- "before you start, tell me your assumptions"

Also apply silently on any non-trivial edit to existing code.

## 1. Think before coding

Don't assume. Don't hide confusion. Surface tradeoffs.

- State assumptions explicitly. If uncertain, ask.
- If several interpretations exist, present them; don't pick silently.
- If a simpler approach exists, say so. Push back when warranted.
- If something is unclear, stop, name what is confusing, and ask.

## 2. Simplicity first

The minimum code that solves the problem. Nothing speculative.

- No features beyond what was asked.
- No abstractions for single-use code.
- No "flexibility" or "configurability" nobody requested.
- No error handling for impossible cases.
- If you wrote 200 lines and it could be 50, rewrite it.

Ask: would a senior engineer call this overcomplicated? Then simplify.

## 3. Surgical changes

Touch only what you must. Clean up only your own mess.

- Don't "improve" adjacent code, comments or formatting.
- Don't refactor what isn't broken. Match the existing style.
- If you notice unrelated dead code, mention it; don't delete it.
- Remove imports, variables and functions that YOUR change orphaned.

The test: every changed line traces directly to the request.

## 4. Goal-driven execution

Turn tasks into verifiable goals and loop until verified:

- "Add validation" becomes "write tests for invalid inputs, make them pass".
- "Fix the bug" becomes "write a test that reproduces it, make it pass".
- "Refactor X" becomes "tests pass before and after".

For multi-step work, state a short plan where every step names its check:

```
1. <step> -> verify: <check>
2. <step> -> verify: <check>
```

Strong success criteria let you work independently. "Make it work" does
not.

---
Adapted from the `karpathy-guidelines` skill in
[swarmclawai/andrej-karpathy-skills](https://github.com/swarmclawai/andrej-karpathy-skills)
(MIT).
