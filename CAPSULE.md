# CAPSULE (handoff for Claude; overwrite each session, <= 35 lines)

Last code commit: Step 1 memory probe (see git log -1). Waiting on the user's log.

## What Step 1 logs (main.cpp, CODE_MAP: log_mem, bubble_dump)
- `mem <tag>: user N cdram N phycont N | paf heap N | pool own N shared N KB`
  (-1 = not readable). Tags: boot, home, away, home/away +2s and +10s, no home,
  xmb (every 10 s on the XMB, only if a value moved >= 32 KB).
- `bub <hash> kids N widgets N`: hidden bubble tree, 3 levels, max 40 lines, once.
- Sources: sceKernelGetFreeMemorySize (SceSysmem_stub, approved), paf
  memory::GetGlobalHeapAllocator()->GetFreeSize(), SurfacePool::GetFreeSize().
- Framework::plugin_heap NOT read: field offset unverified on 3.65.

## Next session
1. Summarise the log with a script: mem per tag (min/max), bub widget totals.
2. Write the numbers into state/vita_verified_facts.md (replace [user] memory facts).
3. Decide with the user: is bubble suppression (Step 5) worth it? Need widget count
   vs paf heap; widgets alone don't prove KB. If unclear: a test build that
   Hide()s nothing but calls bubble page close is NOT allowed without user OK.
4. Then Step 2 (hitches): see bugs/INDEX.md H1-H6. png.cpp:122 leak: z and raw are
   malloc'd before the `ow < 1` early return; move the check above the mallocs.
