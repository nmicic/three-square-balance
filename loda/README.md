# LODA Programs

This directory holds [LODA](https://loda-lang.org) assembly programs for the
OEIS sequences documented in this repository. LODA is a small assembly-like
language whose programs compute integer sequences; the community collection is
[loda-programs](https://github.com/loda-lang/loda-programs), where each program
lives at `oeis/<first three digits>/A<number>.asm`. The files here use the
same header format and are copied there unchanged.

| Program | Sequence | Terms checked |
| --- | --- | ---: |
| `A395008.asm` | [A395008](https://oeis.org/A395008), conjectured recurrence; submitted to LODA | 65 |
| `A395008-scan.asm` | A395008 computed directly from the definition; reference only | 28 |

## Which program is the definition, and which one was submitted

`A395008-scan.asm` is the program that matches the definition of A395008.
It is the LODA translation of the PARI program in the OEIS entry, which is
also `program.gp` in `sequences/spread-record-locations`: it scans
k = 1, 2, 3, ..., skips the k that are not sums of three squares by
Legendre's criterion, computes the minimal spread s3(k) with the same
search (z descending from floor(sqrt(k/3)), x ascending from
ceiling(sqrt((k - z^2)/2)), accepted when the remainder is a square y^2 with
y >= z), and stops at the n-th spread record. It uses no conjecture. The only
change is that the two early exits of the PARI loops, taken once x - z
reaches the best spread so far, are expressed as loop bounds, which prunes
the search without changing what is searched.

The scan is slow. Term 26 already needs about 8*10^7 LODA steps, term 27
exceeds LODA's default budget of 10^8 steps per term, and the 65th term lies
near 10^9, out of reach for any LODA scan. LODA validates a submitted program
by evaluating every listed term within that budget, so `loda submit` rejects
this file and `loda check` reports an error for it. Run it with the step limit
removed:

    loda eval loda/A395008-scan.asm -t 28 -c -1    # about one minute

The 28 terms it produced in that time match the b-file.

`A395008.asm` is the program submitted to LODA instead, because of that
load limitation. It stores a(1)..a(12) and applies the recurrence
a(n) = 4*a(n-5) for n >= 13, which is the six-seed structure in recurrence
form: the chains 1*4^m, 37*4^m, 58*4^m, 130*4^m and 445*4^m merged, with the
seed 10 contributing only itself. That recurrence is stated as a conjecture in
the OEIS entry: it reproduces all 65 verified terms below 10^9 and is unproved
beyond them. So the submitted program is a fast conjectural formula, and the
scan program is the definitional reference against which it is checked.
Should a later verified term contradict the recurrence, the submitted program
has to be corrected and the scan stays valid.

## Usage

Install [loda-cpp](https://github.com/loda-lang/loda-cpp) and run `loda setup`
once. Then, from the repository root:

    loda eval loda/A395008.asm -t 65      # print the first 65 terms
    loda check loda/A395008.asm           # compare with the OEIS b-file
    sh loda/check.sh                      # both checks for every program here

`loda/check.sh` also diffs each program's output against the b-file kept in
`sequences/`, so it works as a regression test when a program changes. For
the scan program it compares the first 22 terms only, which takes a few
seconds.
