// Copyright (C) 2026 VLC authors and VideoLAN
// SPDX-License-Identifier: GPL-2.0-or-later

//! VLC Redesign: readers of bytes that come from other people.
//!
//! No dependency and no standard library: the functions take a slice of
//! bytes, read nothing past it, keep nothing and allocate nothing. The C
//! interface is `redesign_bytes.h`. Every read goes through `get`, so a
//! wrong offset in the data is an answer of "not there", never a read out
//! of bounds.

// (without the standard library where a panic aborts: the library as it is
// linked into VLC. The tests, which unwind, use the standard library.)
#![cfg_attr(all(not(test), panic = "abort"), no_std)]

pub mod bspatch;
pub mod dns;

/// One file of a zip archive, as its central directory lists it
/// (`rd_zip_entry` of redesign_bytes.h: the same fields in the same order).
#[repr(C)]
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct ZipEntry {
    /// Offset of its name in the archive
    pub name_offset: usize,
    /// Offset of its packed bytes (with `data_ok`)
    pub data_offset: usize,
    /// CRC-32 of the unpacked bytes
    pub crc: u32,
    /// Count of its bytes in the archive
    pub packed: u32,
    /// Count of its bytes once unpacked
    pub unpacked: u32,
    /// Bytes of the name that are in the archive
    pub name_length: u16,
    /// 0 stored, 8 deflate
    pub method: u16,
    /// Its local header is in the archive
    pub local_ok: u8,
    /// And so are all its packed bytes
    pub data_ok: u8,
}

// (the layout redesign_bytes.h has: it checks the same)
#[cfg(target_pointer_width = "64")]
const _: () = assert!(core::mem::size_of::<ZipEntry>() == 40 && core::mem::align_of::<ZipEntry>() == 8);

const END_OF_DIRECTORY: u32 = 0x0605_4b50;
const DIRECTORY_ENTRY: u32 = 0x0201_4b50;
const LOCAL_HEADER: u32 = 0x0403_4b50;
/// The record that ends the directory: 22 bytes, then a comment of at most
/// 65,535 bytes
const END_RECORD_SIZE: usize = 22;
const END_RECORD_SEARCH: usize = 65_557;
const DIRECTORY_ENTRY_SIZE: usize = 46;
const LOCAL_HEADER_SIZE: usize = 30;

fn u16_at(bytes: &[u8], at: usize) -> Option<u16> {
    let end = at.checked_add(2)?;
    let two: [u8; 2] = bytes.get(at..end)?.try_into().ok()?;
    Some(u16::from_le_bytes(two))
}

fn u32_at(bytes: &[u8], at: usize) -> Option<u32> {
    let end = at.checked_add(4)?;
    let four: [u8; 4] = bytes.get(at..end)?.try_into().ok()?;
    Some(u32::from_le_bytes(four))
}

/// The record that ends the central directory: searched backwards, in the
/// last 64 KiB of the archive
fn end_of_directory(zip: &[u8]) -> Option<usize> {
    let first = zip.len().checked_sub(END_RECORD_SIZE)?;
    let last = zip.len().saturating_sub(END_RECORD_SEARCH);
    let mut at = first;
    loop {
        if u32_at(zip, at) == Some(END_OF_DIRECTORY) {
            return Some(at);
        }
        if at == last {
            return None;
        }
        at -= 1;
    }
}

/// The local header of a file and where its packed bytes start
fn local_data(zip: &[u8], local: usize, packed: u32) -> (bool, Option<usize>) {
    let header_end = match local.checked_add(LOCAL_HEADER_SIZE) {
        Some(end) if end <= zip.len() => end,
        _ => return (false, None),
    };
    if u32_at(zip, local) != Some(LOCAL_HEADER) {
        return (false, None);
    }
    let lengths = u16_at(zip, local + 26).zip(u16_at(zip, local + 28));
    let data = lengths.and_then(|(name, extra)| {
        let data = header_end.checked_add(usize::from(name))?.checked_add(usize::from(extra))?;
        let end = data.checked_add(usize::try_from(packed).ok()?)?;
        (end <= zip.len()).then_some(data)
    });
    (true, data)
}

/// The files of a zip archive in the order of its central directory, each
/// given to `take` until it answers false. An archive with no directory, or
/// one cut short, gives the files read before the cut. Returns how many
/// files were given.
pub fn zip_entries(zip: &[u8], mut take: impl FnMut(ZipEntry) -> bool) -> usize {
    let Some(end) = end_of_directory(zip) else {
        return 0;
    };
    let (Some(count), Some(start)) = (u16_at(zip, end + 10), u32_at(zip, end + 16)) else {
        return 0;
    };
    let Ok(mut at) = usize::try_from(start) else {
        return 0;
    };
    let mut given = 0;
    for _ in 0..count {
        let Some(names) = at.checked_add(DIRECTORY_ENTRY_SIZE) else {
            break;
        };
        if names > zip.len() || u32_at(zip, at) != Some(DIRECTORY_ENTRY) {
            break;
        }
        // (inside the 46 bytes just checked)
        let (Some(method), Some(crc), Some(packed), Some(unpacked)) =
            (u16_at(zip, at + 10), u32_at(zip, at + 16), u32_at(zip, at + 20), u32_at(zip, at + 24))
        else {
            break;
        };
        let (Some(name), Some(extra), Some(comment), Some(local)) =
            (u16_at(zip, at + 28), u16_at(zip, at + 30), u16_at(zip, at + 32), u32_at(zip, at + 42))
        else {
            break;
        };
        // the name: what there is of it in the archive
        let in_archive = (zip.len() - names).min(usize::from(name));
        let (local_ok, data) = match usize::try_from(local) {
            Ok(local) => local_data(zip, local, packed),
            Err(_) => (false, None),
        };
        let entry = ZipEntry {
            name_offset: names,
            data_offset: data.unwrap_or(0),
            crc,
            packed,
            unpacked,
            // (at most `name`, a u16)
            name_length: in_archive as u16,
            method,
            local_ok: u8::from(local_ok),
            data_ok: u8::from(data.is_some()),
        };
        given += 1;
        if !take(entry) {
            break;
        }
        at = match names
            .checked_add(usize::from(name))
            .and_then(|at| at.checked_add(usize::from(extra)))
            .and_then(|at| at.checked_add(usize::from(comment)))
        {
            Some(next) => next,
            None => break,
        };
    }
    given
}

const fn crc_table() -> [u32; 256] {
    let mut table = [0u32; 256];
    let mut byte = 0;
    while byte < 256 {
        let mut value = byte as u32;
        let mut bit = 0;
        while bit < 8 {
            value = if value & 1 != 0 { 0xEDB8_8320 ^ (value >> 1) } else { value >> 1 };
            bit += 1;
        }
        table[byte] = value;
        byte += 1;
    }
    table
}

static CRC_TABLE: [u32; 256] = crc_table();

/// CRC-32 (ISO 3309, as zip and gzip use it)
pub fn crc32(data: &[u8]) -> u32 {
    let mut crc = !0u32;
    for &byte in data {
        // (the index is one byte: always in the table)
        crc = CRC_TABLE[usize::from((crc as u8) ^ byte)] ^ (crc >> 8);
    }
    !crc
}

/// See `rd_zip_entries` of redesign_bytes.h.
///
/// # Safety
/// `zip` points to `size` readable bytes and `entries` to room for
/// `capacity` entries, or the pointer is null or its count 0.
#[no_mangle]
pub unsafe extern "C" fn rd_zip_entries(
    zip: *const u8,
    size: usize,
    entries: *mut ZipEntry,
    capacity: usize,
) -> usize {
    if zip.is_null() || size == 0 || entries.is_null() || capacity == 0 {
        return 0;
    }
    // SAFETY: the caller gives `size` readable bytes at `zip`
    let zip = unsafe { core::slice::from_raw_parts(zip, size) };
    let mut written = 0;
    zip_entries(zip, |entry| {
        // SAFETY: `written < capacity`, inside the caller's room; written
        // through the pointer, the room may hold nothing yet
        unsafe { entries.add(written).write(entry) };
        written += 1;
        written < capacity
    })
}

/// See `rd_crc32` of redesign_bytes.h.
///
/// # Safety
/// `data` points to `size` readable bytes, or is null or `size` is 0.
#[no_mangle]
pub unsafe extern "C" fn rd_crc32(data: *const u8, size: usize) -> u32 {
    if data.is_null() || size == 0 {
        return crc32(&[]);
    }
    // SAFETY: the caller gives `size` readable bytes at `data`
    crc32(unsafe { core::slice::from_raw_parts(data, size) })
}

// The unwinding tables of compiler_builtins (the 128-bit division a C++ object
// of the plugin may take from this library before the C compiler's own, as
// the ARM64 build's Qt plugin does) name the personality routine of Rust's
// standard library, which a library without it does not have. With
// panic = "abort" nothing unwinds, so it is never called: an empty one ends
// the link's search for it.
#[cfg(all(not(test), panic = "abort"))]
#[no_mangle]
pub extern "C" fn rust_eh_personality() {}

#[cfg(all(not(test), panic = "abort"))]
#[panic_handler]
fn panic(_: &core::panic::PanicInfo) -> ! {
    extern "C" {
        fn abort() -> !;
    }
    // SAFETY: abort() of the C library takes nothing and never returns
    unsafe { abort() }
}

#[cfg(test)]
mod tests {
    use super::*;

    /// A zip archive of stored files, made by hand: local headers and data,
    /// the central directory, its end record
    fn archive(files: &[(&str, &[u8])]) -> Vec<u8> {
        let mut zip = Vec::new();
        let mut directory = Vec::new();
        for (name, data) in files {
            let local = zip.len() as u32;
            let crc = crc32(data);
            let size = data.len() as u32;
            zip.extend_from_slice(&LOCAL_HEADER.to_le_bytes());
            zip.extend_from_slice(&[20, 0, 0, 0, 0, 0, 0, 0, 0, 0]);
            zip.extend_from_slice(&crc.to_le_bytes());
            zip.extend_from_slice(&size.to_le_bytes());
            zip.extend_from_slice(&size.to_le_bytes());
            zip.extend_from_slice(&(name.len() as u16).to_le_bytes());
            zip.extend_from_slice(&0u16.to_le_bytes());
            zip.extend_from_slice(name.as_bytes());
            zip.extend_from_slice(data);
            directory.extend_from_slice(&DIRECTORY_ENTRY.to_le_bytes());
            directory.extend_from_slice(&[20, 0, 20, 0, 0, 0, 0, 0, 0, 0, 0, 0]);
            directory.extend_from_slice(&crc.to_le_bytes());
            directory.extend_from_slice(&size.to_le_bytes());
            directory.extend_from_slice(&size.to_le_bytes());
            directory.extend_from_slice(&(name.len() as u16).to_le_bytes());
            directory.extend_from_slice(&[0; 12]);
            directory.extend_from_slice(&local.to_le_bytes());
            directory.extend_from_slice(name.as_bytes());
        }
        let start = zip.len() as u32;
        zip.extend_from_slice(&directory);
        zip.extend_from_slice(&END_OF_DIRECTORY.to_le_bytes());
        zip.extend_from_slice(&[0, 0, 0, 0]);
        zip.extend_from_slice(&(files.len() as u16).to_le_bytes());
        zip.extend_from_slice(&(files.len() as u16).to_le_bytes());
        zip.extend_from_slice(&(directory.len() as u32).to_le_bytes());
        zip.extend_from_slice(&start.to_le_bytes());
        zip.extend_from_slice(&[0, 0]);
        zip
    }

    fn entries(zip: &[u8]) -> Vec<ZipEntry> {
        let mut all = Vec::new();
        zip_entries(zip, |entry| {
            all.push(entry);
            true
        });
        all
    }

    #[test]
    fn crc32_of_known_texts() {
        assert_eq!(crc32(b""), 0);
        assert_eq!(crc32(b"123456789"), 0xCBF4_3926);
        assert_eq!(crc32(b"The quick brown fox jumps over the lazy dog"), 0x414F_A339);
    }

    #[test]
    fn lists_the_files_of_an_archive() {
        let zip = archive(&[("a.srt", b"one"), ("dir/b.ass", b"second file")]);
        let all = entries(&zip);
        assert_eq!(all.len(), 2);
        let first = all[0];
        assert_eq!(&zip[first.name_offset..first.name_offset + usize::from(first.name_length)], b"a.srt");
        assert_eq!((first.method, first.packed, first.unpacked), (0, 3, 3));
        assert_eq!((first.local_ok, first.data_ok), (1, 1));
        assert_eq!(&zip[first.data_offset..first.data_offset + 3], b"one");
        assert_eq!(first.crc, crc32(b"one"));
        let second = all[1];
        assert_eq!(&zip[second.name_offset..second.name_offset + usize::from(second.name_length)], b"dir/b.ass");
        assert_eq!(&zip[second.data_offset..second.data_offset + 11], b"second file");
    }

    #[test]
    fn stops_when_told_and_counts_what_it_gave() {
        let zip = archive(&[("a.srt", b"1"), ("b.srt", b"2"), ("c.srt", b"3")]);
        let mut seen = 0;
        let given = zip_entries(&zip, |_| {
            seen += 1;
            seen < 2
        });
        assert_eq!((given, seen), (2, 2));
    }

    #[test]
    fn nothing_from_what_is_no_archive() {
        assert!(entries(&[]).is_empty());
        assert!(entries(&[0x50, 0x4b, 0x05, 0x06]).is_empty());
        assert!(entries(&[0u8; 21]).is_empty());
        assert!(entries(&[0u8; 100_000]).is_empty());
    }

    #[test]
    fn finds_the_end_record_behind_a_comment() {
        let mut zip = archive(&[("a.srt", b"one")]);
        let size = zip.len();
        // a comment of 300 bytes after the end record, its length in the record
        zip[size - 2..].copy_from_slice(&300u16.to_le_bytes());
        zip.extend(std::iter::repeat(b' ').take(300));
        assert_eq!(entries(&zip).len(), 1);
    }

    #[test]
    fn the_longest_comment_and_one_byte_more() {
        let zip = archive(&[("a.srt", b"one")]);
        // 65,535 bytes after the end record: the last place it is looked for
        let mut longest = zip.clone();
        longest.extend(std::iter::repeat(b' ').take(65_535));
        assert_eq!(entries(&longest).len(), 1);
        // one more: out of the last 64 KiB, as for the C++ reader
        let mut longer = zip.clone();
        longer.extend(std::iter::repeat(b' ').take(65_536));
        assert!(entries(&longer).is_empty());
    }

    #[test]
    fn a_wrong_local_header_or_data_past_the_end() {
        let zip = archive(&[("a.srt", b"one")]);
        // the directory starts after the local header (30), the name (5) and
        // the data (3); the offset of the local header is at its byte 42
        let directory = 38;
        let mut wrong = zip.clone();
        wrong[directory + 42..directory + 46].copy_from_slice(&0xFFFF_FFF0u32.to_le_bytes());
        let entry = entries(&wrong)[0];
        assert_eq!((entry.local_ok, entry.data_ok), (0, 0));
        // more packed bytes than the archive has
        let mut long = zip.clone();
        long[directory + 20..directory + 24].copy_from_slice(&0x7FFF_FFFFu32.to_le_bytes());
        let entry = entries(&long)[0];
        assert_eq!((entry.local_ok, entry.data_ok), (1, 0));
    }

    #[test]
    fn a_name_cut_by_the_end_of_the_archive() {
        let zip = archive(&[("a.srt", b"one")]);
        let directory = 38;
        // the directory entry alone, its name cut after two bytes, then an
        // end record that points at it
        let mut cut = zip[directory..directory + 48].to_vec();
        let mut end = Vec::new();
        end.extend_from_slice(&END_OF_DIRECTORY.to_le_bytes());
        end.extend_from_slice(&[0, 0, 0, 0, 1, 0, 1, 0]);
        end.extend_from_slice(&48u32.to_le_bytes());
        end.extend_from_slice(&0u32.to_le_bytes());
        end.extend_from_slice(&[0, 0]);
        // (the end record is found first; the name then runs into it)
        cut.extend_from_slice(&end);
        let all = entries(&cut);
        assert_eq!(all.len(), 1);
        assert_eq!(all[0].name_offset, 46);
        assert_eq!(all[0].name_length, 5);
    }

    #[test]
    fn every_cut_and_every_flipped_byte_is_read_without_a_fault() {
        let zip = archive(&[("a.srt", b"one"), ("b.srt", b"two two"), ("c.txt", b"three")]);
        for size in 0..zip.len() {
            let _ = entries(&zip[..size]);
        }
        for at in 0..zip.len() {
            for value in [0x00, 0x01, 0x7F, 0x80, 0xFF] {
                let mut changed = zip.clone();
                changed[at] = value;
                for entry in entries(&changed) {
                    // what an entry says is in the archive is in it
                    assert!(entry.name_offset + usize::from(entry.name_length) <= changed.len());
                    if entry.data_ok == 1 {
                        assert!(entry.data_offset + entry.packed as usize <= changed.len());
                    }
                }
            }
        }
    }

    #[test]
    fn the_c_interface() {
        let zip = archive(&[("a.srt", b"one"), ("b.srt", b"two")]);
        let mut room = [ZipEntry::default(); 4];
        let count = unsafe { rd_zip_entries(zip.as_ptr(), zip.len(), room.as_mut_ptr(), room.len()) };
        assert_eq!(count, 2);
        assert_eq!(room[1].unpacked, 3);
        let one = unsafe { rd_zip_entries(zip.as_ptr(), zip.len(), room.as_mut_ptr(), 1) };
        assert_eq!(one, 1);
        assert_eq!(unsafe { rd_zip_entries(core::ptr::null(), 0, room.as_mut_ptr(), 4) }, 0);
        assert_eq!(unsafe { rd_crc32(b"123456789".as_ptr(), 9) }, 0xCBF4_3926);
        assert_eq!(unsafe { rd_crc32(core::ptr::null(), 0) }, 0);
    }
}
