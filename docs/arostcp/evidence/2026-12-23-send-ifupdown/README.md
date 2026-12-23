# Evidence, 2026-12-23: AT-M04, AT-M07 to AT-M10

Hosted x86_64, `current` pair, isolated guests with their own tap. Control (`ref`): AROS
`d02e9b6ff6`. Fixed: `claude/arostcp-send-iovec` at `45f9defe00`; its build is byte for byte the
stack of `stack-manifest.txt`. How to repeat: [tests/arostcp](../../../../tests/arostcp/README.md).

| File | What |
|---|---|
| `suite-*` | the whole suite, by `summary.sh`; the control read with `control.txt`. `-smp`: stack on CPU 1, tests on CPU 2 |
| `after-reload-*` | each program right after `cunit-net-mcastgone` (`run-after.sh`) |
| `reload-state.txt` | addresses, indices, `bind()` and routes before and after a reload (AT-M12, AT-T06) |
| `ifupdown-*` | `cunit-net-ifupdown`: 0 to 50 ticks, idle and with traffic; on SMP with the stack on the same and on another CPU |
| `ifbounce-*` | the minimal reproduction of AT-M08, without CUnit |
| `fault-sana-*` | replies held and reordered: AT-M08, AT-M10. `abl` is the control with AmiTCP's test |
| `fault-send-*` | each mbuf allocation of a write failed in turn: AT-M07, AT-M09 |
| `tcpinfo-autosize-smp.txt` | AT-T03: counts inside the stack, and frequency on both |
| `preconditions.txt` | `ndqueue6` with and without the wait; reasons `ifupdown` gives for a skip |
| `skipcheck.txt` | the skip convention and the summary, tested by themselves |
