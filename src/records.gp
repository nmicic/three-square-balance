/* records.gp -- the two PARI/GP variations for the three-square minimal-spread
 * record-location sequence.
 *
 * Run:  gp -q src/records.gp
 *
 * VARIATION 1 (DEFINITIONAL): from first principles. s3(k) is computed directly as
 *   the minimal x - z over k = x^2+y^2+z^2; record locations are scanned. No pattern
 *   assumed. Slow (scans).
 *
 * VARIATION 2 (CONSTRUCTIVE): the six primitive seeds 1, 10, 37, 58, 130, 445 and
 *   the scaling identity s3(4k) = 2 s3(k) generate the records as the increasing
 *   merge of the 4^j chains (seed 10 only at j = 0). No search. Beyond the retained
 *   scan, only the completeness of the six-seed set is conjectural; each chain value
 *   follows from the identity.
 */

/* ---- shared definitional pieces ---- */
issum3(n) = {if(n<1, return(n==0)); while(n%4==0, n\=4); n%8 != 7};
s3(n) = {                                  \\ minimal spread x - z
  my(b = oo, zr = sqrtint(n\3));
  forstep(z = zr, 0, -1,
    my(m = n - z^2, xl = sqrtint(m\2)); while(2*xl^2 < m, xl++);
    if(xl - z >= b, break);
    for(x = xl, sqrtint(m),
      if(x - z >= b, break);
      my(y2 = m - x^2);
      if(issquare(y2) && sqrtint(y2) >= z, b = x - z; break)));
  b;
};

/* ===== VARIATION 1 -- definitional record scan (the submission %o) ===== */
recordsDef(N) = {                          \\ locations where s3 reaches a new max, k<=N
  my(best = -1, loc = List(), val = List());
  for(k = 1, N,
    if(issum3(k),
      my(s = s3(k));
      if(s > best, best = s; listput(loc, k); listput(val, s))));
  [Vec(loc), Vec(val)];
}

/* ===== VARIATION 2 -- constructive six-seed chains (the pattern) ===== */
SEEDS = [1, 10, 37, 58, 130, 445];         \\ primitive record locations
SVALS = [1,  3,  6,  7,   9,  17];         \\ their spreads s3(seed)
recordsClosed(B) = {                       \\ all records with n <= B, as [n, s] rows
  my(L = List());
  for(i = 1, #SEEDS,
    my(s = SEEDS[i], v = SVALS[i], jmax = if(s == 10, 0, oo), j = 0);
    while(s << (2*j) <= B && j <= jmax,
      listput(L, [s << (2*j), v << j]);     \\ s3(4^j * seed) = 2^j * s3(seed)
      j++));
  vecsort(Vec(L), 1);                      \\ sort rows by n
}

/* ---- self-test: the two variations must agree on the scanned range ---- */
{
  my(B = 70000);    \\ definitional s3() is the honest (slow) from-definition program;
                    \\ this bound covers the first 25 records and shows the two agree.
  my(d = recordsDef(B));
  my(locD = d[1], valD = d[2]);
  my(c = recordsClosed(B));
  my(locC = vector(#c, i, c[i][1]), valC = vector(#c, i, c[i][2]));
  print("Variation 1 (definitional) record locations <= ", B, ":");
  print("  ", locD);
  print("Variation 1 spreads:");
  print("  ", valD);
  print("Variation 2 (six-seed chains) locations <= ", B, ":");
  print("  ", locC);
  if(locD == locC && valD == valC,
     print("AGREE: definitional == six-seed chains on 1..", B, " (", #locD, " records)"),
     print("*** DISAGREE ***"));
  \\ conjectural continuation: the scaling identity is exact, but completeness of the
  \\ six-seed set beyond the retained 10^9 scan is not established here.
  print("\nSix-seed chain continuation to 10^12 (n  s):");
  my(e = recordsClosed(10^12));
  for(i = 1, #e, print("  ", e[i]));
}
