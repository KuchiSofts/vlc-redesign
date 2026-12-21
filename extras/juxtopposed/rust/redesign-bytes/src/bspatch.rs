// Copyright (C) 2026 VLC authors and VideoLAN
// SPDX-License-Identifier: GPL-2.0-or-later

//! The patch of one file of a small update (a `.vrdelta` of make-delta.py):
//! bsdiff's three parts, already unpacked.
//!
//! - `control`: triples of three little-endian `i64`: `x`, `y`, `z`;
//! - `diff`: for each triple, `x` bytes to add to as many bytes of the old
//!   file (a byte of the old file that is not there counts as 0);
//! - `extra`: for each triple, `y` bytes to copy as they are.
//!
//! After a triple the place in the old file has moved by `x + z`, either
//! way. The new file is whole when the triples filled it exactly.
//!
//! Every number is compared with what is left, never by a sum of two of
//! them: the sum of two large numbers wraps round, passes, and writes past
//! the end. Nothing here can stop the program: a patch that is not whole is
//! an answer of `false`, and the updater then takes the installer.

/// One number of a control triple
fn i64_at(bytes: &[u8], at: usize) -> Option<i64> {
    let end = at.checked_add(8)?;
    let eight: [u8; 8] = bytes.get(at..end)?.try_into().ok()?;
    Some(i64::from_le_bytes(eight))
}

/// Applies a patch to `old` and fills `out`, which has the size of the new
/// file. `false` when the patch is not whole or does not fill `out`
/// exactly; `out` then holds nothing to use.
pub fn bspatch(old: &[u8], control: &[u8], diff: &[u8], extra: &[u8], out: &mut [u8]) -> bool {
    if control.len() % 24 != 0 {
        return false;
    }
    // (what is left of each part is the slice itself: it loses what a triple
    // took, so no place in it is ever counted or added up)
    let (mut diff, mut extra, mut out) = (diff, extra, out);
    let mut old_pos: i64 = 0;
    for triple in control.chunks_exact(24) {
        let (Some(x), Some(y), Some(z)) = (i64_at(triple, 0), i64_at(triple, 8), i64_at(triple, 16)) else {
            return false;
        };
        // (a negative count is no count)
        let (Ok(add_count), Ok(copy_count)) = (usize::try_from(x), usize::try_from(y)) else {
            return false;
        };
        // x bytes of the new file and of the difference, then y of the new
        // file and of the extra: a part that holds fewer has no such split
        let Some((added, rest)) = core::mem::take(&mut out).split_at_mut_checked(add_count) else {
            return false;
        };
        let Some((copied, rest)) = rest.split_at_mut_checked(copy_count) else {
            return false;
        };
        let (Some((add, diff_rest)), Some((copy, extra_rest))) = (diff.split_at_checked(add_count), extra.split_at_checked(copy_count)) else {
            return false;
        };
        // (the place in the old file moves by any number, either way, as far
        // as a number goes)
        let Some(old_end) = old_pos.checked_add(x) else {
            return false;
        };
        // x bytes: the old ones plus the difference (none before the old
        // file's start or past its end: 0 there)
        let mut place = old_pos;
        for (to, plus) in added.iter_mut().zip(add) {
            let base = usize::try_from(place).ok().and_then(|at| old.get(at)).copied().unwrap_or(0);
            *to = base.wrapping_add(*plus);
            // (never past old_end, which is a number)
            place = place.wrapping_add(1);
        }
        // y bytes as they are
        for (to, from) in copied.iter_mut().zip(copy) {
            *to = *from;
        }
        (out, diff, extra) = (rest, diff_rest, extra_rest);
        let Some(next) = old_end.checked_add(z) else {
            return false;
        };
        old_pos = next;
    }
    out.is_empty()
}

/// See `rd_bspatch` of redesign_bytes.h.
///
/// # Safety
/// Each pointer points to as many bytes as the count after it says
/// (readable; writable for `out`), or is null with a count of 0. `out`
/// shares no byte with the four others.
#[no_mangle]
pub unsafe extern "C" fn rd_bspatch(
    old: *const u8,
    old_size: usize,
    control: *const u8,
    control_size: usize,
    diff: *const u8,
    diff_size: usize,
    extra: *const u8,
    extra_size: usize,
    out: *mut u8,
    out_size: usize,
) -> bool {
    /// The bytes at a pointer; none when the count is 0 (null or not)
    unsafe fn bytes<'a>(at: *const u8, size: usize) -> Option<&'a [u8]> {
        if size == 0 {
            Some(&[])
        } else if at.is_null() {
            None
        } else {
            // SAFETY: the caller gives `size` readable bytes at `at`
            Some(unsafe { core::slice::from_raw_parts(at, size) })
        }
    }
    // SAFETY: as the caller promises for each of the four
    let parts = unsafe { (bytes(old, old_size), bytes(control, control_size), bytes(diff, diff_size), bytes(extra, extra_size)) };
    let (Some(old), Some(control), Some(diff), Some(extra)) = parts else {
        return false;
    };
    let out: &mut [u8] = if out_size == 0 {
        &mut []
    } else if out.is_null() {
        return false;
    } else {
        // SAFETY: the caller gives `out_size` writable bytes at `out`, which
        // none of the slices above reaches
        unsafe { core::slice::from_raw_parts_mut(out, out_size) }
    };
    bspatch(old, control, diff, extra, out)
}

#[cfg(test)]
mod tests {
    use super::*;

    fn triples(list: &[(i64, i64, i64)]) -> Vec<u8> {
        let mut control = Vec::new();
        for (x, y, z) in list {
            control.extend_from_slice(&x.to_le_bytes());
            control.extend_from_slice(&y.to_le_bytes());
            control.extend_from_slice(&z.to_le_bytes());
        }
        control
    }

    fn patched(old: &[u8], control: &[u8], diff: &[u8], extra: &[u8], size: usize) -> Option<Vec<u8>> {
        // (0xAA: a byte the patch never wrote would show)
        let mut out = vec![0xAA; size];
        bspatch(old, control, diff, extra, &mut out).then_some(out)
    }

    /// The same rules written the long way, with numbers too wide to wrap:
    /// what `bspatch` must answer for any bytes
    fn slow(old: &[u8], control: &[u8], diff: &[u8], extra: &[u8], size: usize) -> Option<Vec<u8>> {
        if control.len() % 24 != 0 {
            return None;
        }
        let mut out = vec![0u8; size];
        let (mut new_pos, mut old_pos, mut diff_pos, mut extra_pos) = (0i128, 0i128, 0i128, 0i128);
        for triple in control.chunks(24) {
            let x = i128::from(i64::from_le_bytes(triple[0..8].try_into().unwrap()));
            let y = i128::from(i64::from_le_bytes(triple[8..16].try_into().unwrap()));
            let z = i128::from(i64::from_le_bytes(triple[16..24].try_into().unwrap()));
            if x < 0 || y < 0 || new_pos + x + y > size as i128 {
                return None;
            }
            if diff_pos + x > diff.len() as i128 || extra_pos + y > extra.len() as i128 {
                return None;
            }
            if old_pos + x > i128::from(i64::MAX) || old_pos + x < i128::from(i64::MIN) {
                return None;
            }
            for k in 0..x {
                let o = old_pos + k;
                let base = if o >= 0 && o < old.len() as i128 { old[o as usize] } else { 0 };
                out[(new_pos + k) as usize] = base.wrapping_add(diff[(diff_pos + k) as usize]);
            }
            new_pos += x;
            diff_pos += x;
            for k in 0..y {
                out[(new_pos + k) as usize] = extra[(extra_pos + k) as usize];
            }
            new_pos += y;
            extra_pos += y;
            old_pos += x + z;
            if old_pos > i128::from(i64::MAX) || old_pos < i128::from(i64::MIN) {
                return None;
            }
        }
        (new_pos == size as i128).then_some(out)
    }

    /// Numbers that repeat from run to run (xorshift)
    struct Dice(u64);
    impl Dice {
        fn next(&mut self) -> u64 {
            self.0 ^= self.0 << 13;
            self.0 ^= self.0 >> 7;
            self.0 ^= self.0 << 17;
            self.0
        }
        fn below(&mut self, limit: u64) -> u64 {
            self.next() % limit.max(1)
        }
        fn bytes(&mut self, count: usize) -> Vec<u8> {
            (0..count).map(|_| self.next() as u8).collect()
        }
    }

    #[test]
    fn adds_the_difference_copies_the_extra_and_moves_in_the_old_file() {
        // "hello" as it is, "XYZ" new, one byte of the old file passed over,
        // then "world" with one added to each letter
        let old = b"hello world";
        let control = triples(&[(5, 3, 1), (5, 0, 0)]);
        let diff = [0, 0, 0, 0, 0, 1, 1, 1, 1, 1];
        assert_eq!(patched(old, &control, &diff, b"XYZ", 13).as_deref(), Some(&b"helloXYZxpsme"[..]));
    }

    #[test]
    fn a_byte_added_past_255_wraps_round() {
        assert_eq!(patched(&[0xFF, 0x80], &triples(&[(2, 0, 0)]), &[0x02, 0x80], &[], 2), Some(vec![0x01, 0x00]));
    }

    #[test]
    fn a_place_before_or_past_the_old_file_counts_as_zero() {
        // two bytes before its start, its two bytes, two past its end
        let control = triples(&[(0, 0, -2), (6, 0, 0)]);
        assert_eq!(patched(b"AB", &control, &[1, 2, 3, 4, 5, 6], &[], 6), Some(vec![1, 2, b'A' + 3, b'B' + 4, 5, 6]));
        // and with no old file at all
        assert_eq!(patched(&[], &triples(&[(3, 0, 0)]), &[7, 8, 9], &[], 3), Some(vec![7, 8, 9]));
    }

    #[test]
    fn an_empty_patch_makes_an_empty_file_only() {
        assert_eq!(patched(b"old", &[], &[], &[], 0), Some(vec![]));
        assert_eq!(patched(b"old", &[], &[], &[], 1), None);
        assert_eq!(patched(b"old", &triples(&[(0, 0, 0)]), &[], &[], 0), Some(vec![]));
    }

    #[test]
    fn a_control_block_that_is_not_whole_triples_is_refused() {
        let control = triples(&[(1, 0, 0)]);
        for cut in 1..24 {
            assert_eq!(patched(b"a", &control[..cut], &[0], &[], 1), None, "{cut} bytes");
        }
        let mut longer = control.clone();
        longer.push(0);
        assert_eq!(patched(b"a", &longer, &[0], &[], 1), None);
    }

    #[test]
    fn negative_counts_are_refused() {
        assert_eq!(patched(b"abcd", &triples(&[(-1, 0, 0)]), &[0; 4], &[0; 4], 4), None);
        assert_eq!(patched(b"abcd", &triples(&[(0, -1, 0)]), &[0; 4], &[0; 4], 4), None);
        assert_eq!(patched(b"abcd", &triples(&[(i64::MIN, 0, 0)]), &[0; 4], &[0; 4], 4), None);
        assert_eq!(patched(b"abcd", &triples(&[(0, i64::MIN, 0)]), &[0; 4], &[0; 4], 4), None);
    }

    #[test]
    fn more_than_the_new_file_holds_is_refused() {
        assert_eq!(patched(b"abcd", &triples(&[(5, 0, 0)]), &[0; 8], &[0; 8], 4), None);
        assert_eq!(patched(b"abcd", &triples(&[(0, 5, 0)]), &[0; 8], &[0; 8], 4), None);
        assert_eq!(patched(b"abcd", &triples(&[(3, 2, 0)]), &[0; 8], &[0; 8], 4), None);
        assert_eq!(patched(b"abcd", &triples(&[(2, 2, 0), (1, 0, 0)]), &[0; 8], &[0; 8], 4), None);
    }

    #[test]
    fn two_large_counts_whose_sum_wraps_round_are_refused() {
        // (the fault of the first decoder, mended in 9aad12ac940: x + y went
        // round to a small number, passed, and the copy wrote past the end)
        for (x, y) in [(8, i64::MAX - 3), (i64::MAX - 3, 8), (i64::MAX, i64::MAX), (4, i64::MAX), (i64::MAX, 1)] {
            assert_eq!(patched(b"abcdefgh", &triples(&[(x, y, 0)]), &[0; 16], &[0; 16], 8), None, "{x} {y}");
        }
        // after a first triple too, when less is left
        let control = triples(&[(4, 0, 0), (2, i64::MAX - 1, 0)]);
        assert_eq!(patched(b"abcdefgh", &control, &[0; 16], &[0; 16], 8), None);
        // (the shape that did write past the end: a first triple had taken
        // some of the extra, or of the difference, so the sum with what was
        // taken went round as well and every comparison passed. The second
        // one puts the place in the old file back at its start, so that
        // nothing but the count itself stands before the copy.)
        let control = triples(&[(0, 4, 0), (0, i64::MAX - 3, 0)]);
        assert_eq!(patched(b"abcdefgh", &control, &[0; 16], &[0; 16], 8), None);
        let control = triples(&[(4, 0, -4), (i64::MAX - 3, 0, 0)]);
        assert_eq!(patched(b"abcdefgh", &control, &[0; 16], &[0; 16], 8), None);
    }

    #[test]
    fn more_than_the_difference_or_the_extra_holds_is_refused() {
        assert_eq!(patched(b"abcd", &triples(&[(4, 0, 0)]), &[0; 3], &[], 4), None);
        assert_eq!(patched(b"abcd", &triples(&[(0, 4, 0)]), &[], &[0; 3], 4), None);
        assert_eq!(patched(b"abcd", &triples(&[(2, 0, 0), (2, 0, 0)]), &[0; 3], &[], 4), None);
        assert_eq!(patched(b"abcd", &triples(&[(0, 2, 0), (0, 2, 0)]), &[], &[0; 3], 4), None);
    }

    #[test]
    fn a_file_the_triples_do_not_fill_is_refused() {
        assert_eq!(patched(b"abcd", &triples(&[(3, 0, 0)]), &[0; 4], &[], 4), None);
        assert_eq!(patched(b"abcd", &triples(&[(2, 1, 0)]), &[0; 4], &[0; 4], 4), None);
    }

    #[test]
    fn a_place_in_the_old_file_past_what_a_number_holds_is_refused() {
        // the move after the triple
        assert_eq!(patched(b"ab", &triples(&[(1, 0, i64::MAX), (1, 0, 0)]), &[0; 2], &[], 2), None);
        assert_eq!(patched(b"ab", &triples(&[(0, 0, i64::MIN), (0, 0, -1), (2, 0, 0)]), &[0; 2], &[], 2), None);
        // the bytes of the triple itself
        assert_eq!(patched(b"ab", &triples(&[(0, 0, i64::MAX), (1, 0, 0), (1, 0, 0)]), &[0; 2], &[], 2), None);
        // (as far as a number goes, and back, is no fault)
        let control = triples(&[(0, 0, i64::MAX), (0, 0, -i64::MAX), (2, 0, 0)]);
        assert_eq!(patched(b"ab", &control, &[0; 2], &[], 2), Some(b"ab".to_vec()));
    }

    #[test]
    fn the_same_answer_as_the_rules_written_the_long_way() {
        let mut dice = Dice(0x9E37_79B9_7F4A_7C15);
        let mut whole = 0;
        for round in 0..4000 {
            let old_len = dice.below(40) as usize;
            let old = dice.bytes(old_len);
            let size = dice.below(60) as usize;
            // triples that fill the file, most of the time
            let mut list = Vec::new();
            let (mut left, mut diff_len, mut extra_len) = (size as i64, 0usize, 0usize);
            while left > 0 && list.len() < 6 {
                let x = dice.below(left as u64 + 1) as i64;
                let y = dice.below((left - x) as u64 + 1) as i64;
                let z = dice.below(21) as i64 - 10;
                list.push((x, y, z));
                left -= x + y;
                diff_len += x as usize;
                extra_len += y as usize;
            }
            if left > 0 {
                list.push((left, 0, 0));
                diff_len += left as usize;
            }
            // one round in four with something wrong in it
            match round % 8 {
                1 => diff_len = diff_len.saturating_sub(1),
                3 => extra_len = extra_len.saturating_sub(1),
                5 if !list.is_empty() => {
                    let at = dice.below(list.len() as u64) as usize;
                    let wild = [i64::MAX, i64::MIN, -1, i64::MAX - 7, 1 << 40][dice.below(5) as usize];
                    match dice.below(3) {
                        0 => list[at].0 = wild,
                        1 => list[at].1 = wild,
                        _ => list[at].2 = wild,
                    }
                }
                _ => {}
            }
            let control = triples(&list);
            let (diff, extra) = (dice.bytes(diff_len), dice.bytes(extra_len));
            let want = slow(&old, &control, &diff, &extra, size);
            assert_eq!(patched(&old, &control, &diff, &extra, size), want, "round {round}: {list:?}");
            whole += usize::from(want.is_some());
        }
        // (the rounds must not all be refusals, nor all whole files)
        assert!(whole > 2000 && whole < 3900, "{whole} whole files of 4000");
    }

    #[test]
    fn every_cut_and_every_changed_byte_of_a_patch_is_read_without_a_fault() {
        let old = b"The quick brown fox jumps over the lazy dog";
        let control = triples(&[(10, 4, 3), (0, 0, -6), (12, 2, 100), (5, 0, -200), (3, 1, 0)]);
        let mut dice = Dice(42);
        let (diff, extra) = (dice.bytes(30), dice.bytes(7));
        let size = 37;
        assert!(patched(old, &control, &diff, &extra, size).is_some());
        for cut in 0..control.len() {
            assert_eq!(patched(old, &control[..cut], &diff, &extra, size), slow(old, &control[..cut], &diff, &extra, size));
        }
        for cut in 0..diff.len() {
            assert_eq!(patched(old, &control, &diff[..cut], &extra, size), None);
        }
        for cut in 0..extra.len() {
            assert_eq!(patched(old, &control, &diff, &extra[..cut], size), None);
        }
        for at in 0..control.len() {
            for value in [0x00, 0x01, 0x7F, 0x80, 0xFF] {
                let mut changed = control.clone();
                changed[at] = value;
                assert_eq!(patched(old, &changed, &diff, &extra, size), slow(old, &changed, &diff, &extra, size), "byte {at} = {value}");
            }
        }
        for wrong in [0, 1, size - 1, size + 1, size * 2] {
            assert_eq!(patched(old, &control, &diff, &extra, wrong), None);
        }
    }

    #[test]
    fn the_c_interface() {
        let control = triples(&[(2, 1, 0)]);
        let (diff, extra) = ([1u8, 1], *b"!");
        let mut out = [0u8; 3];
        let call = |out: &mut [u8], old: &[u8]| unsafe {
            rd_bspatch(old.as_ptr(), old.len(), control.as_ptr(), control.len(), diff.as_ptr(), 2, extra.as_ptr(), 1, out.as_mut_ptr(), out.len())
        };
        assert!(call(&mut out, b"ab"));
        assert_eq!(&out, b"bc!");
        assert!(!call(&mut out[..2], b"ab"));
        // nothing at all: an empty new file from no patch
        let nothing = core::ptr::null();
        assert!(unsafe { rd_bspatch(nothing, 0, nothing, 0, nothing, 0, nothing, 0, core::ptr::null_mut(), 0) });
        // a null pointer with a count is no bytes to read or to fill
        assert!(!unsafe { rd_bspatch(nothing, 2, control.as_ptr(), 24, diff.as_ptr(), 2, extra.as_ptr(), 1, out.as_mut_ptr(), 3) });
        assert!(!unsafe { rd_bspatch(b"ab".as_ptr(), 2, control.as_ptr(), 24, diff.as_ptr(), 2, extra.as_ptr(), 1, core::ptr::null_mut(), 3) });
    }
}
