# Spread-Record Values (exploratory)

The record values of the three-square minimal spread s3: the value s3(k) takes at
each record location k (see `../../../sequences/spread-record-locations/`).

## Terms

1, 2, 3, 4, 6, 7, 8, 9, 12, 14, 16, 17, 18, 24, 28, 32, 34, 36, 48, 56, 64, 68, 72,
96, 112, 128, 136, 144, 192, 224, 256, 272, 288, 384, 448, 512, 544, 576, 768, 896,
1024, 1088, 1152, 1536, 1792, 2048, 2176, 2304, 3072, 3584, 4096, 4352, 4608, 6144,
7168, 8192, 8704, 9216, 12288, 14336, 16384, 17408, 18432, 24576, 28672

65 values for k < 10^9, parallel to the 65 record locations, offset 1.

## Why this is exploratory, not a main sequence

Standalone it is a union of geometric progressions 2^j * {1, 3, 6, 7, 9, 17} (the
primitive spreads times the doubling factor), so it is conjecture-fragile: a seventh
primitive seed would rewrite it. The one durable remark is that, unlike the
four-square spread, these values do **not** collapse to A029744 — they contain
7, 9, 14, 17, 18, ... — because the six chains carry distinct odd multipliers. That
observation is recorded as a comment on the main sequence instead.

## b-file

`b-file.txt` has the 65 values, offset 1.

## Program

`program.gp` scans the record locations and prints the spread at each.
