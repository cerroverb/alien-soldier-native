# Porting routines to C

How a group of the game's 68000 routines is ported to C, checked and committed. It was used for
every routine in src/ and applies again if more porting is needed. Work on a branch per area
(`area/NAME`) in your own clone, `PART` is the source file prefix of that area.

## Method, in this order for each group of routines
1. Read the disassembly, `python3 tools/disasm/show.py NAME_OR_HEXADDR...` prints a routine's
   instructions (`;!` marks instructions no recorded run executed). For a block without a routine
   name use the renderer, write a small script with `from program import Program; import m68k`
   (see show.py) to print an address range. Code tables the disassembler follows are in
   tools/disasm/build.py (CODE_TABLES, WORD_TABLES), if a jump table in your range is missing,
   add it there, rerun `python3 tools/disasm/build.py "Alien Soldier (J) [!].bin"`, and note it.
   A local clone of github.com/oranguthang/alien_soldier_src (no licence) may be READ for addresses,
   boundaries and formats only. Copy nothing from it, no label, comment, text or code. Name
   things yourself from what the code does.
2. Name the routines in tools/disasm/names.txt (`ADDR Name   # note`, under a `# ---- heading`
   placed before `# ---- work RAM`). Name RAM words only when sure what they are and unnamed
   (grep first), otherwise use local #defines with a comment that says what is known.
3. Write the C in src/PART_topic.c, one function per 68k routine, named as in
   names.txt, with a comment `/* $ADDRESS. What it does. */` above and a prototype in src/PART.h
   with the generator's comment, `void Name(uint16_t obj);   /* $0ADDR a5 */` listing the
   registers taken and left (`-> d0.w`, `-> a0`, `-> Z` for a flag result). Keep to the
   disassembly instruction by instruction, same order of writes, same widths (wr8/wr16/wr32,
   rd8/rd16/rd32 on work RAM offsets, rom16/rom32 on ROM, bus_rd16 where a pointer may be
   either), same wraparound and sign behaviour (movea.w sign-extends, a word under $8000 is a
   ROM address). ACCURACY IS THE FIRST REQUIREMENT. Make nothing up, where a branch never ran,
   port it from the listing and say so in the comment. Keep additions small and readable. Where
   gunstars' C (git history, ext/pulseman) solved the same engine routine, reuse it and say so in
   the commit message.
4. Registers a routine leaves for the next one, when a routine reads a register it does not set
   (the previous routine's d2, d3, a3...), find what sets it and pass it as a parameter or return
   it from the setter ("-> d2.w"). d2 has the global `reg_d2` (game.h), every routine that writes
   d2 must leave reg_d2 as the 68k leaves d2, on every path, `REG_D2_CHECK=1 ./build/captest
   out/captures/*.cap` lists the ones that do not (must stay at "0 routines" for your routines).
   a3 has `reg_a3` (enemies.h) read by MetaBuild, a C caller whose 68k leaves a3 as something
   else before MetaBuild sets reg_a3 first.
5. Callees outside your range that are not ported yet, declare them under the "called, not
   ported yet" comment at the end of your PART.h and add a recorded stand-in in
   test/stubs_PART.c (pattern of the existing STUB/TAKE/ARG macros there, the stand-in replays
   the record's RAM and returns the recorded register). Add the native stand-in line to
   native/missing.c (MISSING/MISSING_OBJ or a hand-written one calling call68k_missing).
   Check the prototypes already in src/*.h first, many routines are ported under names.
6. Regenerate, `python3 tools/gen_symbols.py` (symbols_gen.h), `make` runs tools/gen_ports.py.
7. Record captures of your routines with the oracle (one command at a time, each takes minutes)
   ```
   python3 tools/hybrid/capture.py "Alien Soldier (J) [!].bin" --out out/captures/NAME_group.cap --fn Name1,Name2,... --frames 30000 --max 48 --novel --script @out/scripts/stageK.txt --hold FFA216=0200 --poke "$(python3 -c "print(';'.join(f'{f}:FFA204={2*K:04X}' for f in range(1450,1560)))")"
   ```
   (K the stage, rushK scripts with --frames 60000 play longer and shoot, attract mode with no
   script/hold/poke, the game script out/scripts/game.txt with --frames 60000.) Captures are
   ignored by git, keep them in out/captures with your prefix.
8. Test, `make && ./build/captest out/captures/*.cap` must print `0 failed` for every capture
   (yours and the existing ones), and `REG_D2_CHECK=1 ./build/captest out/captures/*.cap` must
   not list your routines. `make aliensoldier` must build. Fix every failure by rereading the
   listing, never by weakening the test.
9. Commit after each finished group. Never commit the ROM or anything made from it (.gitignore
   covers it).
