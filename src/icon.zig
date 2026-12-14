// The USB launcher receives a verified 256px PNG. Reuse its buffer for IDAT
// and decode one icon at a time, before any of the applications are started.
const std = @import("std");
const mem = std.mem;
const side = 256;
const size = 84;
const Icon = [size * size * 4]u8;
var scanlines: [side * (1 + side * 4)]u8 = undefined;

fn paeth(left: u8, top: u8, corner: u8) u8 {
    const a: i32 = left;
    const b: i32 = top;
    const c: i32 = corner;
    const p = a + b - c;
    const da = @abs(p - a);
    const db = @abs(p - b);
    const dc = @abs(p - c);
    return if (da <= db and da <= dc) left else if (db <= dc) top else corner;
}

fn pixels(raw: []u8, channels: usize, out: *Icon) bool {
    const stride = 1 + side * channels;
    for (0..side) |y| {
        const base = y * stride;
        const filter = raw[base];
        if (filter > 4) return false;
        if (filter == 0) continue;
        for (1..stride) |i| {
            const pos = base + i;
            const left = if (i > channels) raw[pos - channels] else 0;
            const top = if (y != 0) raw[pos - stride] else 0;
            const corner = if (y != 0 and i > channels) raw[pos - stride - channels] else 0;
            raw[pos] +%= switch (filter) {
                1 => left,
                2 => top,
                3 => @intCast((@as(u16, left) + top) / 2),
                else => paeth(left, top, corner),
            };
        }
    }
    // Trim two pixels per side, then average 3 x 3 samples for each pixel.
    for (0..size) |y| {
        for (0..size) |x| {
            var sums = [_]u32{0} ** 4;
            for (0..3) |dy| {
                for (0..3) |dx| {
                    const i = (2 + 3 * y + dy) * stride + 1 + (2 + 3 * x + dx) * channels;
                    const alpha: u32 = if (channels == 4) raw[i + 3] else 255;
                    for (0..3) |c| sums[c] += raw[i + c] * alpha;
                    sums[3] += alpha;
                }
            }
            const at = (y * size + x) * 4;
            const weight = @max(1, sums[3]);
            for (0..3) |c| out[at + c] = @intCast((sums[c] + weight / 2) / weight);
            out[at + 3] = @intCast((sums[3] + 4) / 9);
        }
    }
    return true;
}

pub fn decode(png: []u8, out: *Icon) bool {
    if (png.len < 45 or !mem.eql(u8, png[0..8], "\x89PNG\r\n\x1a\n")) return false;
    var at: usize = 8;
    var used: usize = 0;
    var channels: usize = 0;
    while (png.len - at >= 12) {
        const n: usize = mem.readInt(u32, png[at..][0..4], .big);
        if (n > png.len - at - 12) return false;
        const kind = png[at + 4 ..][0..4];
        const data = png[at + 8 ..][0..n];
        const end = at + 8 + n;
        if (std.hash.Crc32.hash(png[at + 4 .. end]) != mem.readInt(u32, png[end..][0..4], .big))
            return false;
        if (at == 8) {
            if (!mem.eql(u8, kind, "IHDR") or n != 13 or
                mem.readInt(u32, data[0..4], .big) != side or
                mem.readInt(u32, data[4..8], .big) != side or data[8] != 8 or
                !mem.eql(u8, data[10..13], &.{ 0, 0, 0 })) return false;
            channels = switch (data[9]) {
                2 => 3,
                6 => 4,
                else => return false,
            };
        } else if (mem.eql(u8, kind, "IDAT")) {
            mem.copyForwards(u8, png[used..][0..n], data);
            used += n;
        } else if (mem.eql(u8, kind, "IEND")) {
            if (n != 0 or used == 0 or end + 4 != png.len) return false;
            const raw = scanlines[0 .. side * (1 + side * channels)];
            var input = std.io.fixedBufferStream(png[0..used]);
            var output = std.io.fixedBufferStream(raw);
            std.compress.zlib.decompress(input.reader(), output.writer()) catch return false;
            return output.pos == raw.len and pixels(raw, channels, out);
        } else if (kind[0] & 0x20 == 0 or mem.eql(u8, kind, "tRNS")) return false;
        at = end + 4;
    }
    return false;
}
