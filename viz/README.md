# Balance Explorer

A single-file, zero-dependency visualization of the three-square minimal spread,
written for people who have never heard the phrase "sum of three squares."

Open the live page:

[https://nmicic.github.io/three-square-balance/viz/index.html](https://nmicic.github.io/three-square-balance/viz/index.html)

Or open `index.html` locally in any browser — no build step, no server, no network. Everything
(the math engine and all 65 record locations for k < 10^9) is embedded in the single file.

## The idea, in one picture

Write `n = x² + y² + z²` with `x ≥ y ≥ z ≥ 0` and read the most balanced triple
`(x, y, z)` as a **point** in the `x ≥ y ≥ z ≥ 0` corner of space — a *direction*, not a
brick. The body diagonal `(1, 1, 1)` is the **perfectly balanced "cube" direction**; a
number's **imbalance** is the **absolute spread `x − z`** between its largest and smallest
part. Which *way* the point leans — toward a wall (one coordinate near zero) or an axis — is
its **shape**.

This dissolves the old "is it 3-D or flat?" awkwardness: a triple with `z = 0` is simply a
point that sits **on the floor** (the x–y plane), and `y = z = 0` is a point **on the x
axis**. A zero is just a point on a wall — no degenerate-solid paradox.

### Why a point's distance encodes size

Every record is plotted by its **direction** `(x, y, z)/√n` (so its **shape** is read
straight off the angle) and its **distance from the origin grows with size** (log n). A doubling
chain `k, 4k, 16k, …` keeps the same direction, so it appears as a **ray of dots marching
outward** — the proved doubling law `s3(4k) = 2·s3(k)` made directly visible. The records
fall into **six families** `{1, 10, 37, 58, 130, 445}`, each its own colour: a record dot,
its doubling ray, and its number-line flag all share that family's hue.

### Why records stand out from ordinary cases

Turn on **all representable** (on by default) and the page plots the most-balanced point of
*every representable* number — every `n` that is a sum of three squares (those of the form
`4ᵃ(8b+7)` — 7, 15, 28, … — have no three-square point at all) — computed live in the
browser via a triple-sieve (the density selector goes up to a million). They are not
scattered — they lock onto two kinds of structure:

- **straight scaling rays** `n = (a² + b² + c²)·m²` — one fixed direction, constant colour;
- **curved size-shell arcs** — numbers of similar size lie on a sphere, so the colour
  *shifts* along the arc.

Against that backdrop the 65 **records** are the dots whose most balanced triple **sets a new
record for the absolute spread `x − z`** — the six bright family-coloured rays threading a sky
of ordinary numbers. The records are the **sparse boundary cases of the cloud**: ordinary
representable numbers usually find a tighter absolute `x − z` gap before the next record
appears, and you can see exactly why.

- The dashed line + star is the **cube direction** `(1, 1, 1)` — perfect balance.
- Each bright dot is a record; the white dot + arrow is the current number, with its
  imbalance (spread `x − z`) shown and its shape (lean angle, 0° = on the cube line,
  54.7° = flat against an axis).
- Toggle the **doubling rays**, the **all-representable** cloud, or **auto-rotate**. Drag to
  orbit; scroll or the **+/−** buttons to zoom.

## What you can do

- **Type a number**, drag the slider, or hit *random*.
- **Plot your own point** — enter any `x, y, z`; the page shows your point, its spread
  `x − z`, and how it compares to the most balanced triple for that `n`.
- **× 4** — multiply by four: the imbalance doubles and the dot steps **outward along the
  same ray** (same direction). The proved doubling law, made visible.
- **prev / next record** (or the ← → arrow keys) hop through the 65 spread-record numbers;
  the log-scale number line at the bottom flags them all and is clickable.

## Accuracy

The tightest triple is computed live by the same descending-search algorithm as the
repository's PARI/GP and C engines, with an exact 4-adic reduction
(`s3(4^a·r) = 2^a·s3(r)`) so that even the billion-scale records are placed exactly and
instantly. A console self-check recomputes all 65 record spreads on load and prints `PASS`.

The numbers shown here are illustrative; the authoritative data lives in
`../sequences/spread-record-locations/` and `../data/`.
