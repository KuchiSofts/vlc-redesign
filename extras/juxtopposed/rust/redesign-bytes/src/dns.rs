// Copyright (C) 2026 VLC authors and VideoLAN
// SPDX-License-Identifier: GPL-2.0-or-later

//! The answers of mDNS (RFC 6762, in the DNS format of RFC 1035) that Live TV
//! reads to find the servers of the local network: the records of a packet
//! and the names in it. Anyone on the network can send such a packet.
//!
//! The rules are those of the C++ reader beside it
//! (`modules/misc/iptv/servers.cpp`, `dnsNameReference` and `dnsRecordsReference`):
//!
//! - a name is labels of 1 to 63 bytes (a first byte of 0x40 to 0xBF is read as
//!   a length all the same), ended by a 0, or a pointer (two bytes, 0xC0 and
//!   up) to the rest of the name elsewhere in the packet; at most 32 pointers
//!   and 255 bytes of labels (with their length bytes), else it is broken;
//! - the header is 12 bytes: the counts of questions, then of the three kinds
//!   of records; a question is a name and 4 bytes, a record a name, 10 bytes
//!   (type, class, time, length) and its data;
//! - the walk stops at the first record that is not whole, and gives none
//!   when a question is not whole.

/// One record of a packet (`rd_dns_record` of redesign_bytes.h)
#[repr(C)]
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct DnsRecord {
    /// Where its name starts (for `dns_name`)
    pub name_offset: usize,
    /// Where its data starts
    pub data_offset: usize,
    /// Its type (1 an address, 12 a pointer to an instance, 33 a service)
    pub kind: u16,
    /// The bytes of its data
    pub data_length: u16,
}

// (the layout redesign_bytes.h has: it checks the same)
#[cfg(target_pointer_width = "64")]
const _: () = assert!(core::mem::size_of::<DnsRecord>() == 24 && core::mem::align_of::<DnsRecord>() == 8);

/// The longest name, in bytes of labels with their length bytes
pub const NAME_LIMIT: usize = 255;
const JUMP_LIMIT: u32 = 32;

/// The name at `offset`: its labels joined by '.', as bytes, into `out`
/// (cut to its room, the length counted whole). Returns the name's length
/// and where the record goes on after the name; `None` when it is broken.
pub fn dns_name(packet: &[u8], offset: usize, out: &mut [u8]) -> Option<(usize, usize)> {
    let mut at = offset;
    // where the record goes on: after the first pointer, or after the end
    let mut after: Option<usize> = None;
    let mut name_bytes = 0usize;
    let mut written = 0usize;
    let mut jumps = 0u32;
    while jumps < JUMP_LIMIT {
        let length = *packet.get(at)?;
        if length == 0 {
            return Some((written, after.unwrap_or(at + 1)));
        }
        if length & 0xC0 == 0xC0 {
            let low = *packet.get(at.checked_add(1)?)?;
            after.get_or_insert(at + 2);
            at = (usize::from(length & 0x3F) << 8) | usize::from(low);
            jumps += 1;
            continue;
        }
        let start = at + 1;
        let label = packet.get(start..start.checked_add(usize::from(length))?)?;
        name_bytes += 1 + label.len();
        if name_bytes > NAME_LIMIT {
            return None;
        }
        // (the '.' between two labels, then the label, into what room there is)
        if written > 0 {
            if let Some(room) = out.get_mut(written) {
                *room = b'.';
            }
            written += 1;
        }
        for (i, byte) in label.iter().enumerate() {
            if let Some(room) = out.get_mut(written + i) {
                *room = *byte;
            }
        }
        written += label.len();
        at = start + label.len();
    }
    None
}

/// The records of a packet, in their order, given to `take` until it answers
/// `false`. Returns how many it gave.
pub fn dns_records(packet: &[u8], mut take: impl FnMut(DnsRecord) -> bool) -> usize {
    let be16 = |at: usize| -> Option<u16> { Some(u16::from_be_bytes(packet.get(at..at.checked_add(2)?)?.try_into().ok()?)) };
    let (Some(questions), Some(answers), Some(authorities), Some(additional)) = (be16(4), be16(6), be16(8), be16(10)) else {
        return 0;
    };
    let mut at = 12usize;
    for _ in 0..questions {
        let Some((_, next)) = dns_name(packet, at, &mut []) else {
            return 0;
        };
        if next.checked_add(4).map_or(true, |end| end > packet.len()) {
            return 0;
        }
        at = next + 4;
    }
    let records = u32::from(answers) + u32::from(authorities) + u32::from(additional);
    let mut given = 0usize;
    for _ in 0..records {
        let Some((_, next)) = dns_name(packet, at, &mut []) else {
            break;
        };
        if next.checked_add(10).map_or(true, |end| end > packet.len()) {
            break;
        }
        let (Some(kind), Some(data_length)) = (be16(next), be16(next + 8)) else {
            break;
        };
        let data_offset = next + 10;
        if data_offset + usize::from(data_length) > packet.len() {
            break;
        }
        given += 1;
        if !take(DnsRecord { name_offset: at, data_offset, kind, data_length }) {
            break;
        }
        at = data_offset + usize::from(data_length);
    }
    given
}

/// See `rd_dns_records` of redesign_bytes.h.
///
/// # Safety
/// `packet` points to `size` readable bytes and `records` to room for
/// `capacity` records, or the pointer is null or its count 0.
#[no_mangle]
pub unsafe extern "C" fn rd_dns_records(
    packet: *const u8,
    size: usize,
    records: *mut DnsRecord,
    capacity: usize,
) -> usize {
    if packet.is_null() || size == 0 || records.is_null() || capacity == 0 {
        return 0;
    }
    // SAFETY: the caller gives `size` readable bytes at `packet`
    let packet = unsafe { core::slice::from_raw_parts(packet, size) };
    let mut written = 0;
    dns_records(packet, |record| {
        // SAFETY: `written < capacity`, inside the caller's room
        unsafe { records.add(written).write(record) };
        written += 1;
        written < capacity
    })
}

/// See `rd_dns_name` of redesign_bytes.h.
///
/// # Safety
/// `packet` points to `size` readable bytes, `out` to `capacity` writable
/// bytes (or is null with a capacity of 0), `next` to a `size_t` or is null.
#[no_mangle]
pub unsafe extern "C" fn rd_dns_name(
    packet: *const u8,
    size: usize,
    offset: usize,
    out: *mut u8,
    capacity: usize,
    next: *mut usize,
) -> usize {
    if packet.is_null() || size == 0 || (out.is_null() && capacity != 0) {
        return usize::MAX;
    }
    // SAFETY: the caller gives `size` readable bytes at `packet`
    let packet = unsafe { core::slice::from_raw_parts(packet, size) };
    let out: &mut [u8] = if capacity == 0 {
        &mut []
    } else {
        // SAFETY: the caller gives `capacity` writable bytes at `out`
        unsafe { core::slice::from_raw_parts_mut(out, capacity) }
    };
    match dns_name(packet, offset, out) {
        Some((length, after)) => {
            if !next.is_null() {
                // SAFETY: the caller gives a size_t at `next`
                unsafe { next.write(after) };
            }
            length
        }
        None => usize::MAX,
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn name(packet: &[u8], offset: usize) -> Option<(Vec<u8>, usize)> {
        let mut room = [0u8; 300];
        let (length, next) = dns_name(packet, offset, &mut room)?;
        Some((room[..length].to_vec(), next))
    }

    fn records(packet: &[u8]) -> Vec<DnsRecord> {
        let mut all = Vec::new();
        dns_records(packet, |r| {
            all.push(r);
            true
        });
        all
    }

    fn labels(name: &str) -> Vec<u8> {
        let mut out = Vec::new();
        for label in name.split('.').filter(|l| !l.is_empty()) {
            out.push(label.len() as u8);
            out.extend_from_slice(label.as_bytes());
        }
        out.push(0);
        out
    }

    /// A packet: a header with these counts, then the bytes
    fn packet(questions: u16, answers: u16, body: &[u8]) -> Vec<u8> {
        let mut p = vec![0, 0, 0x84, 0];
        p.extend_from_slice(&questions.to_be_bytes());
        p.extend_from_slice(&answers.to_be_bytes());
        p.extend_from_slice(&[0, 0, 0, 0]);
        p.extend_from_slice(body);
        p
    }

    fn record(name: &[u8], kind: u16, data: &[u8]) -> Vec<u8> {
        let mut r = name.to_vec();
        r.extend_from_slice(&kind.to_be_bytes());
        r.extend_from_slice(&[0x80, 0x01, 0, 0, 0x11, 0x94]);
        r.extend_from_slice(&(data.len() as u16).to_be_bytes());
        r.extend_from_slice(data);
        r
    }

    #[test]
    fn a_plain_name() {
        let p = labels("_channels_dvr._tcp.local");
        assert_eq!(name(&p, 0), Some((b"_channels_dvr._tcp.local".to_vec(), p.len())));
    }

    #[test]
    fn a_name_with_a_pointer_goes_on_after_the_pointer() {
        let mut p = labels("_tcp.local");
        let at = p.len();
        p.extend_from_slice(&[3, b'b', b'o', b'x', 0xC0, 0x00]);
        assert_eq!(name(&p, at), Some((b"box._tcp.local".to_vec(), at + 6)));
        // the root name, and a name that is a pointer only
        assert_eq!(name(&[0], 0), Some((Vec::new(), 1)));
        assert_eq!(name(&[0, 0xC0, 0x00], 1), Some((Vec::new(), 3)));
    }

    #[test]
    fn broken_names() {
        // cut in a label, at its end, in a pointer, past the packet
        assert_eq!(name(&[3, b'a', b'b'], 0), None);
        assert_eq!(name(&[1, b'a'], 0), None);
        assert_eq!(name(&[0xC0], 0), None);
        assert_eq!(name(&[0], 1), None);
        assert_eq!(name(&[0], usize::MAX), None);
        // a pointer past the packet, and one that points at itself
        assert_eq!(name(&[0xC0, 0x40], 0), None);
        assert_eq!(name(&[0xC0, 0x00], 0), None);
    }

    #[test]
    fn at_most_32_pointers() {
        // 31 pointers, each to the next, then the end: read; 32: broken (the
        // C++ reader stops after its 32nd jump, before reading where it lands)
        for (count, whole) in [(31usize, true), (32, false)] {
            let mut p = Vec::new();
            for i in 0..count {
                let to = (2 * (i + 1)) as u16;
                p.extend_from_slice(&[0xC0 | (to >> 8) as u8, to as u8]);
            }
            p.push(0);
            assert_eq!(name(&p, 0).is_some(), whole, "{count} pointers");
        }
    }

    #[test]
    fn at_most_255_bytes_of_labels() {
        // four labels of 63 (256 bytes with their lengths): broken; less is read
        let label = [b'x'; 63];
        let mut p = Vec::new();
        for _ in 0..4 {
            p.push(63);
            p.extend_from_slice(&label);
        }
        p.push(0);
        assert_eq!(name(&p, 0), None);
        let mut q = Vec::new();
        for _ in 0..3 {
            q.push(63);
            q.extend_from_slice(&label);
        }
        q.push(61);
        q.extend_from_slice(&label[..61]);
        q.push(0);
        assert_eq!(name(&q, 0).map(|(n, _)| n.len()), Some(3 * 64 + 61));
        // a long name read again through pointers counts each time
        let mut r = Vec::new();
        r.push(63);
        r.extend_from_slice(&label);
        r.extend_from_slice(&[0xC0, 0x00]);
        assert_eq!(name(&r, 0), None);
    }

    #[test]
    fn a_first_byte_of_0x40_to_0xbf_is_a_length() {
        // (as the C++ reader takes it: only 0xC0 and up are pointers)
        let mut p = vec![0x41];
        p.extend_from_slice(&[b'a'; 0x41]);
        p.push(0);
        assert_eq!(name(&p, 0).map(|(n, _)| n.len()), Some(0x41));
    }

    #[test]
    fn a_name_longer_than_its_room_is_cut_and_counted_whole() {
        let p = labels("abc.def");
        let mut room = [0u8; 4];
        assert_eq!(dns_name(&p, 0, &mut room), Some((7, p.len())));
        assert_eq!(&room, b"abc.");
    }

    #[test]
    fn the_records_of_an_answer() {
        let mut body = labels("_channels_dvr._tcp.local");
        body.extend_from_slice(&[0, 12, 0, 1]);
        let ptr = record(&[0xC0, 12], 12, &labels("Box._channels_dvr._tcp.local"));
        let a = record(&labels("box.local"), 1, &[192, 168, 0, 9]);
        body.extend_from_slice(&ptr);
        body.extend_from_slice(&a);
        let p = packet(1, 2, &body);
        let all = records(&p);
        assert_eq!(all.len(), 2);
        let question_end = 12 + labels("_channels_dvr._tcp.local").len() + 4;
        assert_eq!(all[0], DnsRecord { name_offset: question_end, data_offset: question_end + 12, kind: 12, data_length: (ptr.len() - 12) as u16 });
        assert_eq!(all[1].kind, 1);
        assert_eq!(all[1].data_length, 4);
        assert_eq!(&p[all[1].data_offset..all[1].data_offset + 4], &[192, 168, 0, 9]);
        assert_eq!(name(&p, all[1].name_offset).map(|(n, _)| n), Some(b"box.local".to_vec()));
    }

    #[test]
    fn the_walk_stops_at_the_first_record_that_is_not_whole() {
        let a = record(&labels("a.local"), 1, &[1, 2, 3, 4]);
        let mut body = a.clone();
        body.extend_from_slice(&a);
        let p = packet(0, 3, &body);
        assert_eq!(records(&p).len(), 2);
        for cut in 0..a.len() {
            assert_eq!(records(&p[..12 + a.len() + cut]).len(), 1, "cut {cut}");
        }
        // its data past the end
        let mut long = record(&labels("a.local"), 1, &[1, 2, 3, 4]);
        let at = long.len() - 6;
        long[at] = 0xFF;
        assert_eq!(records(&packet(0, 1, &long)).len(), 0);
    }

    #[test]
    fn a_question_that_is_not_whole_gives_no_record() {
        let a = record(&labels("a.local"), 1, &[1, 2, 3, 4]);
        let mut body = labels("q.local");
        body.extend_from_slice(&[0, 12]);
        body.extend_from_slice(&a);
        // (the question's 4 bytes take 2 of the record's: the record is cut)
        assert!(records(&packet(1, 1, &body[..labels("q.local").len() + 3])).is_empty());
        assert!(records(&packet(2, 1, &body)).is_empty());
        assert!(records(&[0; 11]).is_empty());
        assert!(records(&packet(0, 0, &[])).is_empty());
    }

    #[test]
    fn the_walk_stops_when_told_and_counts_what_it_gave() {
        let a = record(&labels("a.local"), 1, &[1, 2, 3, 4]);
        let p = packet(0, 3, &[a.clone(), a.clone(), a].concat());
        let mut seen = 0;
        assert_eq!(dns_records(&p, |_| {
            seen += 1;
            seen < 2
        }), 2);
    }

    #[test]
    fn every_cut_and_every_changed_byte_is_read_without_a_fault() {
        let mut body = labels("_channels_dvr._tcp.local");
        body.extend_from_slice(&[0, 12, 0, 1]);
        body.extend_from_slice(&record(&[0xC0, 12], 12, &[3, b'B', b'o', b'x', 0xC0, 12]));
        body.extend_from_slice(&record(&[3, b'B', b'o', b'x', 0xC0, 12], 33, &[0, 0, 0, 0, 0x1F, 0x90, 3, b'b', b'o', b'x', 0xC0, 0x36]));
        let p = packet(1, 2, &body);
        for size in 0..p.len() {
            for r in records(&p[..size]) {
                assert!(r.data_offset + usize::from(r.data_length) <= size);
                let _ = name(&p[..size], r.name_offset);
            }
        }
        for at in 0..p.len() {
            for value in [0x00, 0x01, 0x3F, 0x40, 0x7F, 0xBF, 0xC0, 0xFF] {
                let mut changed = p.clone();
                changed[at] = value;
                for r in records(&changed) {
                    assert!(r.data_offset + usize::from(r.data_length) <= changed.len());
                    let _ = name(&changed, r.name_offset);
                    let _ = name(&changed, r.data_offset);
                }
            }
        }
    }

    #[test]
    fn the_c_interface() {
        let p = packet(0, 1, &record(&labels("a.local"), 1, &[1, 2, 3, 4]));
        let mut room = [DnsRecord::default(); 4];
        let count = unsafe { rd_dns_records(p.as_ptr(), p.len(), room.as_mut_ptr(), room.len()) };
        assert_eq!(count, 1);
        let mut out = [0u8; 16];
        let mut next = 0usize;
        let length = unsafe { rd_dns_name(p.as_ptr(), p.len(), room[0].name_offset, out.as_mut_ptr(), out.len(), &mut next) };
        assert_eq!(&out[..length], b"a.local");
        assert_eq!(next, 12 + labels("a.local").len());
        assert_eq!(unsafe { rd_dns_name(p.as_ptr(), p.len(), p.len(), out.as_mut_ptr(), out.len(), &mut next) }, usize::MAX);
        // the length alone, with no room
        assert_eq!(unsafe { rd_dns_name(p.as_ptr(), p.len(), 12, core::ptr::null_mut(), 0, core::ptr::null_mut()) }, 7);
        assert_eq!(unsafe { rd_dns_records(core::ptr::null(), 0, room.as_mut_ptr(), 4) }, 0);
    }
}
