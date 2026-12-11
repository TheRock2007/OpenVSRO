# Upstream pull request review

Reviewed the eight open requests returned by GitHub's API on 2026-12-11 against upstream
`438cdc709afe55e323c835a49fc3a654b6e18c54`. Applied changes are separate commits with the PR
number and original head SHA in the message. The original developer's repository was not changed.

| PR | Decision | Evidence and limits |
|---|---|---|
| [30](https://github.com/OpenVSRO/OpenVSRO/pull/30) | Applied | Original BattleArena primary vtable at `0xAFF6F4`, slot 30, points to `0x5ECFD0`, which returns one. The missing override changes world classification. |
| [29](https://github.com/OpenVSRO/OpenVSRO/pull/29) | Applied | Original `CreateArena` at `0x6685E0` reads the first WORD into its world argument and the second into its layer argument at the `SetWorld` call. Source lookups use the same packed world/layer order. |
| [28](https://github.com/OpenVSRO/OpenVSRO/pull/28) | Applied | Original Siege primary vtable at `0xB00FDC` has slot 31=`0x5ECFD0` (returns one) and slot 45=`0x601C80` (reads member `+0x8C`). Both overrides were missing. |
| [27](https://github.com/OpenVSRO/OpenVSRO/pull/27) | Adapted | `CGObjChar::StopMove` sends the final `0xB023` position update only when its notification argument is nonzero. Changed only that argument; kept the baseline's newer `Turn(fElapsed)` and formatting. Needs an in-game movement regression test. |
| [26](https://github.com/OpenVSRO/OpenVSRO/pull/26) | Applied | Original client `0xBE92B0` branches to the simple-compound factory for out-of-range type-three kinds; it does not return a small integer as a pointer. Original `0x9CEC60` reads the rider's LOD through `this`, matching the correction. |
| [23](https://github.com/OpenVSRO/OpenVSRO/pull/23) | Applied missing parts | Original CIFPML secondary vtable at `0xD9D990` points to `0x649D50`; the body links the scrollbar, updates the scrollable flag, then the range. Also supplied the missing member-name formatting argument. Character-selection multimap changes were already in the baseline and were not duplicated. The four changed client translation units compile with the baseline compiler. |
| [25](https://github.com/OpenVSRO/OpenVSRO/pull/25) | Resource-only subset | Imported only the menu/icons needed to build `ServerFrameworkRes.dll`. Rejected the new C++ billing/certification implementation as-is: its 16,384-byte request buffer repeatedly receives 1,024 bytes without limiting the call to the remaining capacity, and writes a terminator before checking overflow. It also waits only two seconds for its listener before destroying shared state; live DB and shutdown behavior need separate validation. No SQL script was executed. |
| [22](https://github.com/OpenVSRO/OpenVSRO/pull/22) | Not applied as a whole | This is an x86 compiler migration, not an AMD64 port. It comments out incompatible layout assertions, changes STL/container behavior, and changes PE protection flags. Importing it wholesale conflicts with this fork's explicit layout checks and does not satisfy x64. |

The vtable and instruction checks used the user's local original executables as read-only input.
No original executable or private game data was committed. Binary comparison and compilation
do not substitute for full client/server gameplay, networking, database, or exploit testing.

When upstream later merges an equivalent change, review `git cherry` and the actual merge
diff. Adapted or partial patches may not have the same patch ID; this table records those cases.
