# PQG save format v1

The save codec stores a small deterministic header followed by an ordered change journal. Integer fields are encoded little-endian.

Header:
- 32-bit magic marker
- 32-bit schema version
- 64-bit world seed
- 32-bit generator version
- 32-bit change count

Each change record stores operation kind, integer voxel coordinate, material ID, density and damage.

The decoder rejects unknown schema versions, invalid operation kinds, truncated records and trailing bytes. The format is intentionally versioned; future changes must add explicit migration handling rather than silently reinterpret old saves.
