; A395008: Numbers k representable as a sum of three squares at which the minimal three-square spread s3(k) reaches a new record value, where s3(k) is the least value of x-z over all representations k = x^2 + y^2 + z^2 with x >= y >= z >= 0.
; Submitted by Nenad Micic
; 1,4,10,16,37,58,64,130,148,232,256,445,520,592,928,1024,1780,2080,2368,3712,4096,7120,8320,9472,14848,16384,28480,33280,37888,59392,65536,113920,133120,151552,237568,262144,455680,532480,606208,950272,1048576,1822720,2129920,2424832,3801088,4194304,7290880,8519680,9699328,15204352,16777216,29163520,34078720,38797312,60817408,67108864,116654080,136314880,155189248,243269632,268435456,466616320,545259520,620756992,973078528
; Direct scan from the definition: the LODA counterpart of the PARI program
; in the OEIS entry (program.gp in sequences/spread-record-locations). This is
; the definitional program; A395008.asm, submitted to LODA instead, uses the
; conjectured recurrence because this scan exceeds LODA's step budget.
; It walks k = 1, 2, 3, ..., skips every k of the form 4^a*(8*b+7), which is
; not a sum of three squares (Legendre), and for each other k computes the
; minimal spread s3(k): z runs down from floor(sqrt(k/3)), x runs up from
; ceiling(sqrt((k - z^2)/2)), and (x, z) is accepted when k - z^2 - x^2 is a
; square y^2 with y >= z; the least x - z found is s3(k). As in the PARI
; program, both loops stop as soon as x - z reaches the best spread so far.
; The scan stops at the n-th k whose spread exceeds every earlier spread.
; The loop ceiling 16^n only bounds the scan and is never reached. The scan
; reproduces the verified b-file (checked to 28 terms) but is slow: term 27
; needs more than the default 10^8 steps, so evaluate with
; loda eval A395008-scan.asm -t 28 -c -1.

#offset 1

mov $1,$0
mov $2,0
mov $3,-1
mov $4,16
pow $4,$0
lpb $4
  sub $4,1
  add $2,1
  mov $5,$2
  lpb $5
    dif $5,4
  lpe
  mod $5,8
  neq $5,7
  mov $6,$2
  add $6,1
  mov $7,$2
  div $7,3
  nrt $7,2
  mov $8,$7
  add $8,1
  mul $8,$5
  lpb $8
    sub $8,1
    mov $9,$7
    pow $9,2
    mov $10,$2
    trn $10,$9
    mov $11,$10
    div $11,2
    nrt $11,2
    mov $12,$11
    pow $12,2
    mul $12,2
    neq $12,$10
    add $11,$12
    mov $13,$11
    sub $13,$7
    geq $13,$6
    mov $14,$10
    nrt $14,2
    mov $15,$7
    add $15,$6
    sub $15,1
    min $14,$15
    sub $14,$11
    add $14,1
    max $14,0
    mov $12,$13
    equ $12,0
    mul $8,$12
    mov $15,$11
    lpb $14
      sub $14,1
      mov $16,$15
      pow $16,2
      mov $17,$10
      trn $17,$16
      mov $18,$17
      nrt $18,2
      mov $19,$18
      pow $19,2
      equ $19,$17
      mov $20,$18
      geq $20,$7
      mul $19,$20
      mov $20,$15
      sub $20,$7
      sub $20,$6
      mul $20,$19
      add $6,$20
      mov $20,$19
      equ $20,0
      mul $14,$20
      add $15,1
    lpe
    sub $7,1
  lpe
  mov $9,$6
  mov $10,$3
  add $10,1
  geq $9,$10
  mul $9,$5
  mov $10,$6
  sub $10,$3
  mul $10,$9
  add $3,$10
  sub $1,$9
  mov $9,$1
  neq $9,0
  mul $4,$9
lpe
mov $0,$2
