# Working rules

- Never guess. Addresses, struct offsets, host interface values and Apple behaviour come from `firmware/osos-2.0.5.h`, Ghidra, the emulator or hardware. If you cannot find it, say so.
- Name every Apple address, struct offset, host interface id, constant and image limit through `firmware/osos-2.0.5.h`. Never write one as a number. A public `EAPP_` value that mirrors an Apple one gets a `_Static_assert` against its header name.
- A call that needs more than Apple's own eApp host goes into `eapp_reprise.h`, as `docs/reprise.md` describes. The other headers hold only calls that work without RepriseOS.
- A missing name goes to [RepriseOS/reversing](https://github.com/RepriseOS/reversing) first, as its `docs/symbols.md` describes. The header arrives with the PR of the Refresh firmware symbols workflow. Never edit `firmware/osos-2.0.5.h` or `firmware/names.py` by hand.
- `python3 firmware/names.py --header firmware/osos-2.0.5.h .` lists values written as numbers. CI runs it.
- Verify in the emulator before saying a change works. Use `ipodvm` from the emulator repository. Quit only VMs you launched.
- Report measurements, progress and open problems in the conversation. Never in committed files.
- Never commit Apple firmware bytes, decrypted images or disk images.
- Keep the change to what was asked. Put unrelated findings in the conversation.
- Commit and push only when asked. No generated-by trailers in commit messages.
