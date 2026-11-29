(module
  ;; HCSUDA browser demo: WASM CPU references for the built-in kernel shapes.
  ;; All pointers are byte offsets into the exported memory; floats are f32.
  (memory (export "memory") 4)

  ;; c[i] = a[i] + alpha*b[i]
  (func (export "hcs_vecadd_ref")
    (param $n i32) (param $a i32) (param $b i32) (param $c i32) (param $alpha f32)
    (local $i i32)
    (block $exit (loop $loop
      (br_if $exit (i32.ge_u (local.get $i) (local.get $n)))
      (f32.store
        (i32.add (local.get $c) (i32.mul (local.get $i) (i32.const 4)))
        (f32.add
          (f32.load (i32.add (local.get $a) (i32.mul (local.get $i) (i32.const 4))))
          (f32.mul
            (f32.load (i32.add (local.get $b) (i32.mul (local.get $i) (i32.const 4))))
            (local.get $alpha))))
      (local.set $i (i32.add (local.get $i) (i32.const 1)))
      (br $loop))))

  ;; y[i] = alpha*x[i]
  (func (export "hcs_scale_ref")
    (param $n i32) (param $x i32) (param $y i32) (param $alpha f32)
    (local $i i32)
    (block $exit (loop $loop
      (br_if $exit (i32.ge_u (local.get $i) (local.get $n)))
      (f32.store
        (i32.add (local.get $y) (i32.mul (local.get $i) (i32.const 4)))
        (f32.mul (f32.load (i32.add (local.get $x) (i32.mul (local.get $i) (i32.const 4))))
                 (local.get $alpha)))
      (local.set $i (i32.add (local.get $i) (i32.const 1)))
      (br $loop))))

  ;; out[g] = sum of chunk g, chunk = ceil(n/groups)
  (func (export "hcs_reduce_ref")
    (param $n i32) (param $x i32) (param $out i32) (param $groups i32)
    (local $g i32) (local $first i32) (local $last i32) (local $chunk i32) (local $limit i32)
    (local $i i32) (local $sum f32)
    (local.set $chunk (i32.div_u (i32.add (i32.add (local.get $n) (local.get $groups))
                                          (i32.const -1))
                                 (local.get $groups)))
    (block $gExit (loop $gLoop
      (br_if $gExit (i32.ge_u (local.get $g) (local.get $groups)))
      (local.set $first (i32.mul (local.get $g) (local.get $chunk)))
      (local.set $limit (i32.add (local.get $first) (local.get $chunk)))
      (local.set $last (select (local.get $n) (local.get $limit)
                               (i32.lt_u (local.get $n) (local.get $limit))))
      (local.set $i (local.get $first))
      (local.set $sum (f32.const 0))
      (block $iExit (loop $iLoop
        (br_if $iExit (i32.ge_u (local.get $i) (local.get $last)))
        (local.set $sum (f32.add (local.get $sum)
          (f32.load (i32.add (local.get $x) (i32.mul (local.get $i) (i32.const 4))))))
        (local.set $i (i32.add (local.get $i) (i32.const 1)))
        (br $iLoop)))
      (f32.store (i32.add (local.get $out) (i32.mul (local.get $g) (i32.const 4)))
                 (local.get $sum))
      (local.set $g (i32.add (local.get $g) (i32.const 1)))
      (br $gLoop))))

  ;; y[i] = exclusive prefix within chunk g
  (func (export "hcs_scan_ref")
    (param $n i32) (param $x i32) (param $y i32) (param $groups i32)
    (local $g i32) (local $first i32) (local $last i32) (local $chunk i32) (local $limit i32)
    (local $i i32) (local $prefix f32)
    (local.set $chunk (i32.div_u (i32.add (i32.add (local.get $n) (local.get $groups))
                                          (i32.const -1))
                                 (local.get $groups)))
    (block $gExit (loop $gLoop
      (br_if $gExit (i32.ge_u (local.get $g) (local.get $groups)))
      (local.set $first (i32.mul (local.get $g) (local.get $chunk)))
      (local.set $limit (i32.add (local.get $first) (local.get $chunk)))
      (local.set $last (select (local.get $n) (local.get $limit)
                               (i32.lt_u (local.get $n) (local.get $limit))))
      (local.set $i (local.get $first))
      (local.set $prefix (f32.const 0))
      (block $iExit (loop $iLoop
        (br_if $iExit (i32.ge_u (local.get $i) (local.get $last)))
        (f32.store (i32.add (local.get $y) (i32.mul (local.get $i) (i32.const 4)))
                   (local.get $prefix))
        (local.set $prefix (f32.add (local.get $prefix)
          (f32.load (i32.add (local.get $x) (i32.mul (local.get $i) (i32.const 4))))))
        (local.set $i (i32.add (local.get $i) (i32.const 1)))
        (br $iLoop)))
      (local.set $g (i32.add (local.get $g) (i32.const 1)))
      (br $gLoop))))

  ;; hist[value & 255]++ over u32 input
  (func (export "hcs_histogram_ref")
    (param $n i32) (param $x i32) (param $h i32)
    (local $i i32) (local $bin i32) (local $addr i32)
    (block $zeroExit (loop $zeroLoop
      (br_if $zeroExit (i32.ge_u (local.get $i) (i32.const 256)))
      (i32.store (i32.add (local.get $h) (i32.mul (local.get $i) (i32.const 4))) (i32.const 0))
      (local.set $i (i32.add (local.get $i) (i32.const 1)))
      (br $zeroLoop)))
    (local.set $i (i32.const 0))
    (block $exit (loop $loop
      (br_if $exit (i32.ge_u (local.get $i) (local.get $n)))
      (local.set $bin (i32.and (i32.load (i32.add (local.get $x)
        (i32.mul (local.get $i) (i32.const 4)))) (i32.const 255)))
      (local.set $addr (i32.add (local.get $h) (i32.mul (local.get $bin) (i32.const 4))))
      (i32.store (local.get $addr) (i32.add (i32.load (local.get $addr)) (i32.const 1)))
      (local.set $i (i32.add (local.get $i) (i32.const 1)))
      (br $loop))))

  ;; c[row*n+col] = sum_t a[row*k+t] * b[t*n+col]
  (func (export "hcs_matmul_ref")
    (param $m i32) (param $n i32) (param $k i32)
    (param $a i32) (param $b i32) (param $c i32)
    (local $row i32) (local $col i32) (local $t i32) (local $sum f32)
    (block $rowExit (loop $rowLoop
      (br_if $rowExit (i32.ge_u (local.get $row) (local.get $m)))
      (local.set $col (i32.const 0))
      (block $colExit (loop $colLoop
        (br_if $colExit (i32.ge_u (local.get $col) (local.get $n)))
        (local.set $t (i32.const 0))
        (local.set $sum (f32.const 0))
        (block $tExit (loop $tLoop
          (br_if $tExit (i32.ge_u (local.get $t) (local.get $k)))
          (local.set $sum (f32.add (local.get $sum)
            (f32.mul
              (f32.load (i32.add (local.get $a)
                (i32.mul (i32.add (i32.mul (local.get $row) (local.get $k))
                                  (local.get $t)) (i32.const 4))))
              (f32.load (i32.add (local.get $b)
                (i32.mul (i32.add (i32.mul (local.get $t) (local.get $n))
                                  (local.get $col)) (i32.const 4)))))))
          (local.set $t (i32.add (local.get $t) (i32.const 1)))
          (br $tLoop)))
        (f32.store (i32.add (local.get $c)
          (i32.mul (i32.add (i32.mul (local.get $row) (local.get $n))
                            (local.get $col)) (i32.const 4))) (local.get $sum))
        (local.set $col (i32.add (local.get $col) (i32.const 1)))
        (br $colLoop)))
      (local.set $row (i32.add (local.get $row) (i32.const 1)))
      (br $rowLoop))))

  ;; out[i] = value
  (func (export "hcs_fill_ref")
    (param $n i32) (param $out i32) (param $value f32)
    (local $i i32)
    (block $exit (loop $loop
      (br_if $exit (i32.ge_u (local.get $i) (local.get $n)))
      (f32.store (i32.add (local.get $out) (i32.mul (local.get $i) (i32.const 4)))
                 (local.get $value))
      (local.set $i (i32.add (local.get $i) (i32.const 1)))
      (br $loop))))

  ;; out[i] = x[i]
  (func (export "hcs_copy_ref")
    (param $n i32) (param $x i32) (param $out i32)
    (local $i i32) (local $addr i32)
    (block $exit (loop $loop
      (br_if $exit (i32.ge_u (local.get $i) (local.get $n)))
      (local.set $addr (i32.mul (local.get $i) (i32.const 4)))
      (f32.store (i32.add (local.get $out) (local.get $addr))
                 (f32.load (i32.add (local.get $x) (local.get $addr))))
      (local.set $i (i32.add (local.get $i) (i32.const 1)))
      (br $loop))))

  ;; c[i] = a[i] op b[i]; op 1=sub, 2=mul, 3=div
  (func (export "hcs_binary_vec_ref")
    (param $n i32) (param $a i32) (param $b i32) (param $c i32) (param $op i32)
    (local $i i32) (local $addr i32) (local $va f32) (local $vb f32)
    (block $exit (loop $loop
      (br_if $exit (i32.ge_u (local.get $i) (local.get $n)))
      (local.set $addr (i32.mul (local.get $i) (i32.const 4)))
      (local.set $va (f32.load (i32.add (local.get $a) (local.get $addr))))
      (local.set $vb (f32.load (i32.add (local.get $b) (local.get $addr))))
      (f32.store (i32.add (local.get $c) (local.get $addr))
        (if (result f32) (i32.eq (local.get $op) (i32.const 1))
          (then (f32.sub (local.get $va) (local.get $vb)))
          (else (if (result f32) (i32.eq (local.get $op) (i32.const 2))
            (then (f32.mul (local.get $va) (local.get $vb)))
            (else (f32.div (local.get $va) (local.get $vb)))))))
      (local.set $i (i32.add (local.get $i) (i32.const 1)))
      (br $loop))))

  ;; out[i] = max(lo, min(hi, x[i]))
  (func (export "hcs_clamp_ref")
    (param $n i32) (param $x i32) (param $out i32) (param $lo f32) (param $hi f32)
    (local $i i32) (local $v f32) (local $addr i32)
    (block $exit (loop $loop
      (br_if $exit (i32.ge_u (local.get $i) (local.get $n)))
      (local.set $addr (i32.mul (local.get $i) (i32.const 4)))
      (local.set $v (f32.load (i32.add (local.get $x) (local.get $addr))))
      (f32.store (i32.add (local.get $out) (local.get $addr))
        (f32.max (local.get $lo) (f32.min (local.get $hi) (local.get $v))))
      (local.set $i (i32.add (local.get $i) (i32.const 1)))
      (br $loop))))

  ;; out[g] = min(x[i]) over chunk g of n elements
  (func (export "hcs_reduce_min_ref")
    (param $n i32) (param $x i32) (param $out i32) (param $groups i32)
    (local $g i32) (local $i i32) (local $first i32) (local $chunk i32)
    (local $best f32) (local $v f32) (local $addr i32)
    (local.set $chunk (i32.div_u (i32.add (i32.add (local.get $n) (local.get $groups))
                                          (i32.const -1))
                                 (local.get $groups)))
    (block $gExit (loop $gLoop
      (br_if $gExit (i32.ge_u (local.get $g) (local.get $groups)))
      (local.set $first (i32.mul (local.get $g) (local.get $chunk)))
      (local.set $best (f32.const 3.4028235e38))
      (local.set $i (local.get $first))
      (block $iExit (loop $iLoop
        (br_if $iExit (i32.ge_u (local.get $i) (local.get $n)))
        (br_if $iExit (i32.ge_u (i32.sub (local.get $i) (local.get $first)) (local.get $chunk)))
        (local.set $addr (i32.mul (local.get $i) (i32.const 4)))
        (local.set $v (f32.load (i32.add (local.get $x) (local.get $addr))))
        (local.set $best (f32.min (local.get $best) (local.get $v)))
        (local.set $i (i32.add (local.get $i) (i32.const 1)))
        (br $iLoop)))
      (f32.store (i32.add (local.get $out) (i32.mul (local.get $g) (i32.const 4))) (local.get $best))
      (local.set $g (i32.add (local.get $g) (i32.const 1)))
      (br $gLoop))))

  ;; out[g] = max(x[i]) over chunk g of n elements
  (func (export "hcs_reduce_max_ref")
    (param $n i32) (param $x i32) (param $out i32) (param $groups i32)
    (local $g i32) (local $i i32) (local $first i32) (local $chunk i32)
    (local $best f32) (local $v f32) (local $addr i32)
    (local.set $chunk (i32.div_u (i32.add (i32.add (local.get $n) (local.get $groups))
                                          (i32.const -1))
                                 (local.get $groups)))
    (block $gExit (loop $gLoop
      (br_if $gExit (i32.ge_u (local.get $g) (local.get $groups)))
      (local.set $first (i32.mul (local.get $g) (local.get $chunk)))
      (local.set $best (f32.const -3.4028235e38))
      (local.set $i (local.get $first))
      (block $iExit (loop $iLoop
        (br_if $iExit (i32.ge_u (local.get $i) (local.get $n)))
        (br_if $iExit (i32.ge_u (i32.sub (local.get $i) (local.get $first)) (local.get $chunk)))
        (local.set $addr (i32.mul (local.get $i) (i32.const 4)))
        (local.set $v (f32.load (i32.add (local.get $x) (local.get $addr))))
        (local.set $best (f32.max (local.get $best) (local.get $v)))
        (local.set $i (i32.add (local.get $i) (i32.const 1)))
        (br $iLoop)))
      (f32.store (i32.add (local.get $out) (i32.mul (local.get $g) (i32.const 4))) (local.get $best))
      (local.set $g (i32.add (local.get $g) (i32.const 1)))
      (br $gLoop))))

  ;; out[g] = sum(a[i]*b[i]) over chunk g of n elements
  (func (export "hcs_dot_ref")
    (param $n i32) (param $a i32) (param $b i32) (param $out i32) (param $groups i32)
    (local $g i32) (local $i i32) (local $first i32) (local $last i32) (local $chunk i32)
    (local $sum f32) (local $addr i32)
    (local.set $chunk (i32.div_u (i32.add (local.get $n) (i32.sub (local.get $groups) (i32.const 1)))
                                 (local.get $groups)))
    (block $gExit (loop $gLoop
      (br_if $gExit (i32.ge_u (local.get $g) (local.get $groups)))
      (local.set $first (i32.mul (local.get $g) (local.get $chunk)))
      (local.set $last (select (local.get $n)
                               (i32.add (local.get $first) (local.get $chunk))
                               (i32.lt_u (local.get $n)
                                         (i32.add (local.get $first) (local.get $chunk)))))
      (local.set $sum (f32.const 0))
      (local.set $i (local.get $first))
      (block $iExit (loop $iLoop
        (br_if $iExit (i32.ge_u (local.get $i) (local.get $last)))
        (local.set $addr (i32.mul (local.get $i) (i32.const 4)))
        (local.set $sum (f32.add (local.get $sum)
          (f32.mul (f32.load (i32.add (local.get $a) (local.get $addr)))
                   (f32.load (i32.add (local.get $b) (local.get $addr))))))
        (local.set $i (i32.add (local.get $i) (i32.const 1)))
        (br $iLoop)))
      (f32.store (i32.add (local.get $out) (i32.mul (local.get $g) (i32.const 4))) (local.get $sum))
      (local.set $g (i32.add (local.get $g) (i32.const 1)))
      (br $gLoop))))

  ;; c[row*n+col] = alpha*sum_k a[row*k+k]*b[k*n+col] + beta*c[row*n+col]
  (func (export "hcs_gemm_ref")
    (param $m i32) (param $n i32) (param $k i32)
    (param $a i32) (param $b i32) (param $c i32)
    (param $alpha f32) (param $beta f32)
    (local $row i32) (local $col i32) (local $t i32) (local $acc f32) (local $idx i32)
    (block $rowExit (loop $rowLoop
      (br_if $rowExit (i32.ge_u (local.get $row) (local.get $m)))
      (local.set $col (i32.const 0))
      (block $colExit (loop $colLoop
        (br_if $colExit (i32.ge_u (local.get $col) (local.get $n)))
        (local.set $acc (f32.const 0))
        (local.set $t (i32.const 0))
        (block $tExit (loop $tLoop
          (br_if $tExit (i32.ge_u (local.get $t) (local.get $k)))
          (local.set $acc (f32.add (local.get $acc)
            (f32.mul
              (f32.load (i32.add (local.get $a)
                (i32.mul (i32.add (i32.mul (local.get $row) (local.get $k))
                                  (local.get $t)) (i32.const 4))))
              (f32.load (i32.add (local.get $b)
                (i32.mul (i32.add (i32.mul (local.get $t) (local.get $n))
                                  (local.get $col)) (i32.const 4)))))))
          (local.set $t (i32.add (local.get $t) (i32.const 1)))
          (br $tLoop)))
        (local.set $idx (i32.mul (i32.add (i32.mul (local.get $row) (local.get $n))
                                          (local.get $col)) (i32.const 4)))
        (f32.store (i32.add (local.get $c) (local.get $idx))
          (f32.add (f32.mul (local.get $alpha) (local.get $acc))
                   (f32.mul (local.get $beta)
                            (f32.load (i32.add (local.get $c) (local.get $idx))))))
        (local.set $col (i32.add (local.get $col) (i32.const 1)))
        (br $colLoop)))
      (local.set $row (i32.add (local.get $row) (i32.const 1)))
      (br $rowLoop))))

  ;; y[row] = sum(col<cols) a[row*cols+col] * x[col]
  (func (export "hcs_matvec_ref")
    (param $rows i32) (param $cols i32) (param $a i32) (param $x i32) (param $y i32)
    (local $row i32) (local $col i32) (local $acc f32) (local $addr i32)
    (block $rowExit (loop $rowLoop
      (br_if $rowExit (i32.ge_u (local.get $row) (local.get $rows)))
      (local.set $acc (f32.const 0))
      (local.set $col (i32.const 0))
      (block $colExit (loop $colLoop
        (br_if $colExit (i32.ge_u (local.get $col) (local.get $cols)))
        (local.set $addr (i32.mul
          (i32.add (i32.mul (local.get $row) (local.get $cols)) (local.get $col)) (i32.const 4)))
        (local.set $acc (f32.add (local.get $acc)
          (f32.mul (f32.load (i32.add (local.get $a) (local.get $addr)))
                   (f32.load (i32.add (local.get $x)
                     (i32.mul (local.get $col) (i32.const 4)))))))
        (local.set $col (i32.add (local.get $col) (i32.const 1)))
        (br $colLoop)))
      (f32.store (i32.add (local.get $y) (i32.mul (local.get $row) (i32.const 4))) (local.get $acc))
      (local.set $row (i32.add (local.get $row) (i32.const 1)))
      (br $rowLoop))))

  ;; c[row*cols+col] = alpha * a[row*cols+col]
  (func (export "hcs_matscale_ref")
    (param $rows i32) (param $cols i32) (param $a i32) (param $c i32) (param $alpha f32)
    (local $row i32) (local $col i32) (local $idx i32) (local $addr i32)
    (block $rowExit (loop $rowLoop
      (br_if $rowExit (i32.ge_u (local.get $row) (local.get $rows)))
      (local.set $col (i32.const 0))
      (block $colExit (loop $colLoop
        (br_if $colExit (i32.ge_u (local.get $col) (local.get $cols)))
        (local.set $idx (i32.add (i32.mul (local.get $row) (local.get $cols))
                                 (local.get $col)))
        (local.set $addr (i32.mul (local.get $idx) (i32.const 4)))
        (f32.store (i32.add (local.get $c) (local.get $addr))
          (f32.mul (f32.load (i32.add (local.get $a) (local.get $addr)))
                   (local.get $alpha)))
        (local.set $col (i32.add (local.get $col) (i32.const 1)))
        (br $colLoop)))
      (local.set $row (i32.add (local.get $row) (i32.const 1)))
      (br $rowLoop))))

  ;; c[row*cols+col] = a[row*cols+col] - b[row*cols+col]
  (func (export "hcs_matsub_ref")
    (param $rows i32) (param $cols i32) (param $a i32) (param $b i32) (param $c i32)
    (local $row i32) (local $col i32) (local $idx i32) (local $addr i32)
    (block $rowExit (loop $rowLoop
      (br_if $rowExit (i32.ge_u (local.get $row) (local.get $rows)))
      (local.set $col (i32.const 0))
      (block $colExit (loop $colLoop
        (br_if $colExit (i32.ge_u (local.get $col) (local.get $cols)))
        (local.set $idx (i32.add (i32.mul (local.get $row) (local.get $cols))
                                 (local.get $col)))
        (local.set $addr (i32.mul (local.get $idx) (i32.const 4)))
        (f32.store (i32.add (local.get $c) (local.get $addr))
          (f32.sub
            (f32.load (i32.add (local.get $a) (local.get $addr)))
            (f32.load (i32.add (local.get $b) (local.get $addr)))))
        (local.set $col (i32.add (local.get $col) (i32.const 1)))
        (br $colLoop)))
      (local.set $row (i32.add (local.get $row) (i32.const 1)))
      (br $rowLoop))))

  ;; c[row*cols+col] = a[row*cols+col] + b[row*cols+col]
  (func (export "hcs_matadd_ref")
    (param $rows i32) (param $cols i32) (param $a i32) (param $b i32) (param $c i32)
    (local $row i32) (local $col i32) (local $idx i32) (local $addr i32)
    (block $rowExit (loop $rowLoop
      (br_if $rowExit (i32.ge_u (local.get $row) (local.get $rows)))
      (local.set $col (i32.const 0))
      (block $colExit (loop $colLoop
        (br_if $colExit (i32.ge_u (local.get $col) (local.get $cols)))
        (local.set $idx (i32.add (i32.mul (local.get $row) (local.get $cols))
                                 (local.get $col)))
        (local.set $addr (i32.mul (local.get $idx) (i32.const 4)))
        (f32.store (i32.add (local.get $c) (local.get $addr))
          (f32.add
            (f32.load (i32.add (local.get $a) (local.get $addr)))
            (f32.load (i32.add (local.get $b) (local.get $addr)))))
        (local.set $col (i32.add (local.get $col) (i32.const 1)))
        (br $colLoop)))
      (local.set $row (i32.add (local.get $row) (i32.const 1)))
      (br $rowLoop))))

  ;; b[col*rows+row] = a[row*cols+col]
  (func (export "hcs_transpose_ref")
    (param $rows i32) (param $cols i32) (param $a i32) (param $b i32)
    (local $row i32) (local $col i32)
    (block $rowExit (loop $rowLoop
      (br_if $rowExit (i32.ge_u (local.get $row) (local.get $rows)))
      (local.set $col (i32.const 0))
      (block $colExit (loop $colLoop
        (br_if $colExit (i32.ge_u (local.get $col) (local.get $cols)))
        (f32.store
          (i32.add (local.get $b)
            (i32.mul (i32.add (i32.mul (local.get $col) (local.get $rows))
                              (local.get $row)) (i32.const 4)))
          (f32.load (i32.add (local.get $a)
            (i32.mul (i32.add (i32.mul (local.get $row) (local.get $cols))
                              (local.get $col)) (i32.const 4)))))
        (local.set $col (i32.add (local.get $col) (i32.const 1)))
        (br $colLoop)))
      (local.set $row (i32.add (local.get $row) (i32.const 1)))
      (br $rowLoop))))
)
