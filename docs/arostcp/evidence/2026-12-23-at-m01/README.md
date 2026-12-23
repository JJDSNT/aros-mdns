# AT-M01: three commits, each alone and together

Hosted x86_64, 2026-12-23, upstream `aae1127b75`. Branches `claude/at-m01-1-prefix6` `df4c2bd350`,
`claude/at-m01-2-ifconf` `b090a1e7db`, `claude/at-m01-3-inventory` `46c3d1e536`; sum
`claude/arostcp-at-m01` `508cb70ec5`.

| File | What | Result |
|---|---|---|
| `matrix.txt` | each stack with all three tests, with a point-to-point interface | each commit passes its own test and fails the other two's, as upstream does; the sum passes all |
| `race.txt` | an address that expires while it is listed; the negative control; 40 s of load | freed under the reader without `spl`, never with it |
| `inventory.txt` | the stack's own list, and the ioctls' answers for the same guest | the same, but for `sa_len` of the link-level address (54, rounded up to 56 by `SIOCGIFCONF`) |
| `routeleft.txt` | which route answers after an address is deleted (AT-T09) | the prefix's is gone; the default one answers |
| `suite-sum.txt` | the whole suite on the sum, with the tests that wait for their address (PR 3's) | only AT-M08's failures (PR 5) |
| `suite-1-prefix6.txt`, `suite-2-ifconf.txt`, `suite-3-inventory.txt` | upstream's suite and the commit's own test, on each commit alone | the failures below, no other |
| `nd6limits.txt` | `nd6limits` right after `mcastgone` | fails 3 of 3 on upstream's stack too |
| `ifalias6.txt`, `suite.txt` | the first version of the first commit, `8f72665697` | superseded, kept as history |

**The suites say NOT PASSED**, with failures that upstream's own stack has:

- `cmsg` and `arpqueue` with one interface: AT-M08, corrected by PR 5. All four runs.
- `arpqueue` and `nd6limits`: they do not wait for an address being probed, corrected by PR 3. Only
  with upstream's tests; which of them meets it depends on the order of the programs.

On SMP (stack on CPU 1, tests on CPU 2): the three tests, `ifalias` and `iflist`, 3 boots, 63 of 63
tests, on the final sum; `race.txt` has more. `matrix.txt` was repeated on the final code, same numbers.
The whole suite was not run on SMP. m68k: the three changed sources and tests compile, not run.

What was proven by running and what by reading is told apart in [defects](../../defects.md)
(AT-M13 and AT-M16 reproduced; AT-M14 and AT-M15 static analysis) and in the
[inventory's contracts](../../address-inventory.md).
