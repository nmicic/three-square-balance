; A395008: Numbers k representable as a sum of three squares at which the minimal three-square spread s3(k) reaches a new record value, where s3(k) is the least value of x-z over all representations k = x^2 + y^2 + z^2 with x >= y >= z >= 0.
; Submitted by Nenad Micic
; 1,4,10,16,37,58,64,130,148,232,256,445,520,592,928,1024,1780,2080,2368,3712,4096,7120,8320,9472,14848,16384,28480,33280,37888,59392,65536,113920,133120,151552,237568,262144,455680,532480,606208,950272,1048576,1822720,2129920,2424832,3801088,4194304,7290880,8519680,9699328,15204352,16777216,29163520,34078720,38797312,60817408,67108864,116654080,136314880,155189248,243269632,268435456,466616320,545259520,620756992,973078528
; Formula: a(n) = b(n-1), b(n) = 4*b(n-5), b(11) = 445, b(10) = 256, b(9) = 232, b(8) = 148, b(7) = 130, b(6) = 64, b(5) = 58, b(4) = 37, b(3) = 16, b(2) = 10, b(1) = 4, b(0) = 1
; Observed structure: the chains 1*4^m, 37*4^m, 58*4^m, 130*4^m, 445*4^m merged, plus the lone term 10; matches all 65 verified terms below 10^9 (conjectural beyond).

#offset 1

mov $1,1
mov $2,4
mov $3,10
mov $4,16
mov $5,37
mov $6,58
mov $7,64
mov $8,130
mov $9,148
mov $10,232
mov $11,256
mov $12,445
sub $0,1
lpb $0
  rol $1,12
  mov $12,$7
  mul $12,4
  sub $0,1
lpe
mov $0,$1
