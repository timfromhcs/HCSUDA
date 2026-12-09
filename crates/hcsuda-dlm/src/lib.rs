pub fn corruption_mask(n: usize, t: f64, seed: i64) -> Vec<u32> {
    (0..n)
        .map(|i| {
            let u = (((i * 7 + 3) as i64 + seed).rem_euclid(11)) as f64 / 11.0;
            if u < t {
                1
            } else {
                0
            }
        })
        .collect()
}

pub fn masked_ce(logits: &[f64], target: usize, masked_count: usize) -> (f64, Vec<f64>) {
    let mx = logits.iter().copied().fold(f64::NEG_INFINITY, f64::max);
    let exps: Vec<f64> = logits.iter().map(|v| (v - mx).exp()).collect();
    let total: f64 = exps.iter().sum();
    let probs: Vec<f64> = exps.iter().map(|v| v / total).collect();
    let ce = -probs[target].max(1e-30).ln();
    let denom = masked_count as f64;
    let grad: Vec<f64> = probs
        .iter()
        .enumerate()
        .map(|(i, p)| p / denom - if i == target { 1.0 / denom } else { 0.0 })
        .collect();
    (ce / denom, grad)
}

pub fn denoise_step(logits: &[f64], is_masked: bool, threshold: f64) -> (usize, f64, bool) {
    let mut best_id = 0;
    let mut best = f64::NEG_INFINITY;
    for (i, value) in logits.iter().enumerate() {
        if *value > best {
            best = *value;
            best_id = i;
        }
    }
    (best_id, best, is_masked && best >= threshold)
}

pub fn block_attention_mask(n: usize, block: usize) -> Vec<Vec<u8>> {
    (0..n)
        .map(|q| {
            (0..n)
                .map(|k| if k / block <= q / block { 1 } else { 0 })
                .collect()
        })
        .collect()
}

pub fn infill_decode(
    logits: &[Vec<f64>],
    known: &std::collections::HashMap<usize, usize>,
) -> Vec<usize> {
    logits
        .iter()
        .enumerate()
        .map(|(i, row)| {
            if let Some(value) = known.get(&i) {
                *value
            } else {
                let mut best_id = 0;
                let mut best = f64::NEG_INFINITY;
                for (j, v) in row.iter().enumerate() {
                    if *v > best {
                        best = *v;
                        best_id = j;
                    }
                }
                best_id
            }
        })
        .collect()
}

#[cfg(test)]
mod tests {
    use super::*;

    fn close(a: f64, b: f64) -> bool {
        (a - b).abs() <= 1e-9
    }

    #[test]
    fn corruption_fixture_matches_python() {
        assert_eq!(corruption_mask(4, 0.5, 0), vec![1, 0, 0, 1]);
    }

    #[test]
    fn masked_ce_fixture_matches_python() {
        let (loss, grad) = masked_ce(&[2.0, 1.0, 0.0], 0, 1);
        assert!(close(loss, 0.40760596444438046));
        assert!(close(grad[0], -0.3347590442251782));
        assert!(close(grad[1], 0.24472847105479764));
        assert!(close(grad[2], 0.09003057317038046));
    }

    #[test]
    fn denoise_fixture_matches_python() {
        assert_eq!(denoise_step(&[0.1, 2.0, -1.0], true, 1.5), (1, 2.0, true));
        assert_eq!(denoise_step(&[0.1, 2.0, -1.0], true, 2.5), (1, 2.0, false));
    }

    #[test]
    fn block_mask_has_no_future_leak() {
        let expected = vec![
            vec![1, 1, 1, 0, 0, 0],
            vec![1, 1, 1, 0, 0, 0],
            vec![1, 1, 1, 0, 0, 0],
            vec![1, 1, 1, 1, 1, 1],
            vec![1, 1, 1, 1, 1, 1],
            vec![1, 1, 1, 1, 1, 1],
        ];
        assert_eq!(block_attention_mask(6, 3), expected);
    }

    #[test]
    fn infill_fixture_preserves_known_positions() {
        let rows = vec![
            vec![0.1, 2.0, -1.0],
            vec![3.0, 0.2, 0.1],
            vec![0.0, 0.1, 4.0],
        ];
        let known = std::collections::HashMap::from([(1, 9)]);
        assert_eq!(infill_decode(&rows, &known), vec![1, 9, 2]);
    }
}
