const std = @import("std");
export fn app_hash(ptr: [*]const u8, len: usize, digest: *[32]u8) void {
    std.crypto.hash.sha2.Sha256.hash(ptr[0..len], digest, .{});
}

export fn app_verify(key: *const [32]u8, data: [*]const u8, len: usize, signature: *const [64]u8) c_int {
    const Ed25519 = std.crypto.sign.Ed25519;
    const pk = Ed25519.PublicKey.fromBytes(key.*) catch return 0;
    const sig = Ed25519.Signature.fromBytes(signature.*);
    sig.verify(data[0..len], pk) catch return 0;
    return 1;
}

export fn app_icon(ptr: [*]u8, len: usize, dest: [*]u8, capacity: usize) c_int {
    if (capacity != 84 * 84 * 4) return 0;
    return @intFromBool(@import("icon.zig").decode(ptr[0..len], dest[0 .. 84 * 84 * 4]));
}
