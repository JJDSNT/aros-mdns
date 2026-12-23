# PRs #2896 and #2897, each alone on upstream `aae1127b75`

Hosted x86_64. `review/cunit-net-skip` `2cce68b2ca`, `review/arostcp-iovec` `413969f00d`; each one
commit, built apart, also by the AROS build system (`test-socket-yes-cunit-quick`).

| File | What |
|---|---|
| `suite-master.txt` | upstream's own tests on upstream's stack |
| `suite-pr2896.txt` | PR #2896's tests on upstream's stack |
| `suite-pr2897.txt` | PR #2897's tests on its stack |
| `address-ready.txt` | the four program runs that fail in all three, by themselves with the address ready: all pass |
| `iovec-controls.txt` | `cunit-net-iovec` on upstream's stack, and on SMP on both |

The suites say NOT PASSED: upstream's tests do not wait for an address being probed (PR 3 of the
[plan](../../pr-plan.md)), and `addr6` leaves a single interface without a working device (AT-M08, PR 5).
The same five assertions fail with and without each PR.
