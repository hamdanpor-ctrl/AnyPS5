# libSceIcu

## change [Guest copy access]

- [Guest copy access](../../../core/libs/prx/libSceIcu/Copy.cpp): a null buffer that ICU 78.1 dereferences calls `GuestFault_nid_no_patch`. Console behavior for rejected host-write access is unknown; that input throws. Destination guards cover the actual copied units and terminator, without opening unused capacity or the read-only prefix of a concatenation. Mapping writability and write-watch support follow the platform GuestArena backend.
