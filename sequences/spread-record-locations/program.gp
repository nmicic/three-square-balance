/* program.gp -- direct scanner for the three-square minimal-spread record locations.
 *
 * Run:  gp -q program.gp        \\ then call lista(N)
 *   or:  echo 'lista(10^6)' | gp -q program.gp
 *
 * s3(n) = min over n = x^2+y^2+z^2 (x>=y>=z>=0) of (x - z), the spread of the most
 * balanced three-square representation. issum3 is Legendre's test. lista(N) prints
 * each k <= N at which s3(k) exceeds all previous values.
 */

issum3(n) = {if(n<1, return(n==0)); while(n%4==0, n\=4); n%8 != 7};   \\ k is a sum of 3 squares (Legendre)

s3(n) = {                                       \\ minimal spread x - z
  my(b = oo, zr = sqrtint(n\3));
  forstep(z = zr, 0, -1,
    my(m = n - z^2, xl = sqrtint(m\2)); while(2*xl^2 < m, xl++);   \\ x >= ceil(sqrt(m/2))
    if(xl - z >= b, break);                      \\ x-z only grows as z falls -> done
    for(x = xl, sqrtint(m),
      if(x - z >= b, break);
      my(y2 = m - x^2);
      if(issquare(y2) && sqrtint(y2) >= z, b = x - z; break)));
  b;
};

lista(N) = {                                    \\ record locations of s3, k = 1..N
  my(rec = -1);
  for(k = 1, N,
    if(issum3(k),
      my(s = s3(k));
      if(s > rec, rec = s; print1(k, ", "))));
  print();
};

\\ Example: lista(70000) prints  1, 4, 10, 16, 37, 58, 64, 130, ..., 65536,
