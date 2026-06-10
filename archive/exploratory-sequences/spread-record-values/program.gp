/* program.gp -- the record VALUES of the three-square minimal spread s3.
 *
 * Run:  gp -q program.gp        \\ then call listv(N)
 *
 * Same s3 as the main scanner; listv(N) prints s3(k) at each k <= N where s3 reaches
 * a new maximum (the running record value), rather than the location k.
 */

issum3(n) = {if(n<1, return(n==0)); while(n%4==0, n\=4); n%8 != 7};
s3(n) = {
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

listv(N) = {                               \\ record VALUES of s3, k = 1..N
  my(rec = -1);
  for(k = 1, N,
    if(issum3(k),
      my(s = s3(k));
      if(s > rec, rec = s; print1(s, ", "))));
  print();
};

\\ Example: listv(70000) prints  1, 2, 3, 4, 6, 7, 8, 9, 12, 14, 16, 17, ...
