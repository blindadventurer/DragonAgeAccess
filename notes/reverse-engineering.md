# Reverse-engineering tools and facts (Ghidra, Frida, capstone, SafetyHook, script commands, other games)

Part of the shared core notebook; the summary and the index are in NOTEBOOK.md. Each game's own details are in games\dao\NOTEBOOK.md and games\da2\NOTEBOOK.md.

- Ghidra through the MCP server "ghidra": this project's own Ghidra project is
  C:\tools\ghidra-projects\DragonAgeAccess.gpr (player's rule: one Ghidra project
  per access project, global CLAUDE.md). Holds since 2026-11-22 the Origins exe
  games\dao\work\DAOrigins.unpacked.exe (the Steamless copy, code readable), as
  program "/DAOrigins.unpacked.exe-531cd1"; functions named so far: the object
  manager ones (games\dao\NOTEBOOK.md, Proven facts, Object manager). Its first
  analysis takes several minutes in the background. Dragon Age II has no readable
  copy on disk (EA wrapper), so its decrypted image must first be dumped from the
  running game.
- 2026-12-10: the MCP server failed to connect (CONNECTION_CLOSED) and ghidra_cli.py failed to
  open the Origins program ("java.io.IOException: Unrecognized file format" in
  LocalBufferFile.readHeader): the database may be damaged or held. Not repaired yet; capstone on
  games\dao\work\DAOrigins.unpacked.exe served (attack order research, games\dao\NOTEBOOK.md).
- Ghidra without the MCP server: tools\ghidra_cli.py (2026-11-22), run with
  C:\tools\mcp\ghidra\Scripts\python.exe: str (strings and their users), dec
  (decompile), callers, rename (saved in the project). About a minute a call.
  Proven 2026-11-22 (Shock research). Needed when the MCP server cannot open the
  project: 2026-11-22 13:35 this session's server failed (CONNECTION_CLOSED)
  because another Claude session of this project, started 13:10, still held
  DragonAgeAccess.gpr through its own pyghidra-mcp; with the player's OK that
  server (pyghidra-mcp and its python children) was stopped. A session cannot
  reconnect a user-config MCP server itself; a new session gets it again.
- Quick disassembly without Ghidra: Python capstone (pip --user, 2026-11-22) with
  pefile on the unpacked exe, a few lines in the scratchpad (map VA - ImageBase
  with pe.get_data).
- Frida 17.27 (MCP server "frida" and the Python package): attach to DAOrigins.exe
  times out (TransportError, 2026-11-22 and 2026-11-24) while a 32-bit cmd.exe
  attaches in 1 s and our own remote thread with LoadLibraryW works. HYPOTHESIS:
  Frida's 32-bit injector fails on the LAA game, whose free memory lies above 2 GB
  (the gadget loaded at 0x83FF0000). Route that works (2026-11-24): Frida Gadget
  17.27.4 x86 (C:\tools\frida-gadget\frida-gadget-x86.dll from the Frida GitHub
  release; config beside it: listen 127.0.0.1:27052, on_load resume) loaded into the
  running game by CreateRemoteThread(LoadLibraryW); then
  frida.get_device_manager().add_remote_device('127.0.0.1:27052').attach('Gadget').
  Proven: a script ran and an Interceptor hook on 0x6313A0 logged item stacks. The
  gadget stays loaded until the game exits.
- Ideas offered 2026-11-22: the scanner taking the engine's own object list
  instead of walking ids with gaps (CHOSEN by the player the same day; Origins
  built and deployed, NOT tested, games\dao\NOTEBOOK.md Stages, Scanner, Object
  source; Dragon Age II would need its own proof in its own exe); the game's
  pathfinder for "reachable / metres by path"; the decrypted Dragon Age II dump.
- SafetyHook 0.7.0 with Zydis bundled, in lib\safetyhook (SOURCE.md there: source,
  sha256, licenses BSL-1.0 and MIT). Gives what our hand-made vtable patches cannot:
  hooks on ordinary (non-virtual) game functions and mid-function hooks that read
  and change registers; installs with the game's other threads frozen. NOT used by
  the mod yet (player's choice 2026-11-22: prepare now, adopt when a feature needs a
  non-virtual function; working vtable hooks stay). Proven 2026-11-22: a test
  program (inline hook + mid hook on its own function) built with our MSVC and
  passed in both x86 and x64; both mods also build with /std:c++latest (only the
  old Prism warning C4309, same as with C++17). To adopt: build.ps1 to
  /std:c++latest, add lib\safetyhook\safetyhook.cpp, compile Zydis.c as C (cl /c /TC
  /I lib\safetyhook), ship both license files. Untested risk (HYPOTHESIS): whether
  the EA wrapper of Dragon Age II checks its code for changes; the first inline hook
  there needs one in-game test.
- Dragon Age: Inquisition (asked 2026-11-22, not installed on this PC, web sources
  only): Frostbite 3, 64-bit exe, Denuvo at launch (licence text, 2014 news), EA app
  needed. Modding: Frosty Tool Suite (assets, reads Frostbite's own type info);
  FBTools (IDA plugin naming typeinfo and vtables). No screen-reader mod found.
  Our route would still fit: an injected 64-bit DLL, SafetyHook x64, Ghidra, Frida;
  the unknowns are whether Denuvo is still in the current build and how hard it
  makes reading the code.
- Other games for the same work (asked 2026-11-22, web sources): BioWare's Eclipse
  engine ran only Origins, Awakening and Dragon Age II (Lycium = the DA2 branch).
  Awakening is in the player's Origins install (addins\dao_prc_ep_1) and runs in
  the same DAOrigins.exe: HYPOTHESIS that the Origins mod already works there,
  never tested; its new areas, items and dialogues are the things to check.
  Older BioWare engines: Odyssey (KOTOR 1 and 2, Jade Empire base) and Aurora
  (Neverwinter Nights). KOTOR 1 already has a blind mod, Voice of the Old Republic
  (github.com/JeanStiletto/voice-of-the-old-republic, uses Prism too); none found
  for KOTOR 2 or Mass Effect. What carries over to other games is the method and
  tools (injected DLL, Prism, Ghidra, Frida, SafetyHook) and, for games with
  Scaleform GFx AS2 menus, the Flash agent idea; game code does not.

Facts found for it (each with how it was proven):
- Origins script command table: ScriptVM_RegisterCommand 0x64DD40 (id, handler,
  "COMMAND_<NAME>"), called in a row from about 0x678Dxx (Ghidra 2026-11-25, renamed).
  Every script command of the game maps to its C handler here: the game's own API.
- The whole table: games\dao\tools\cmdtable.py reads the 577 registrations from the
  unpacked exe into games\dao\work\commands.txt (id, handler, name; 2026-11-25). The
  handlers take their arguments from the script VM stack: VMStack_PopInt 0xA2F3C0,
  VMStack_PopString 0xA2F4C0, VMStack_PushInt 0xA2D650 (stack object in ECX: count +0,
  types +0x1744 (3 int, 5 string), values +0x1748). Idea "script bridge": push our
  arguments, call a handler on the game thread, pop the result, giving the mod the
  game's own GetObjectByTag, GetObjectsInArea, IsLocationSafe, GetPartyPlotFlag, GetArea
  ... HYPOTHESIS; first capture one real call with Frida (the VM and handler `this`).
- Live plot flags: COMMAND_GETPARTYPLOTFLAG id 0x294 -> handler 0x660200
  (ScriptCmd_GetSetPartyPlotFlag_294) -> PartyPlots_GetFlag_guid_flag 0x75EA60
  (plot GUID string, flag, bool, ...) on the party object's +0x210. HYPOTHESIS until a
  live Frida call reads a known flag. Would give the quest guide "step already done".
- Awakening (addins\dao_prc_ep_1) designerplots / designerdialogs / designerscripts
  .erf are plain ERF V2.0 (header read 2026-11-25): questindex.py can index it as is.
  The paid Origins DLC folders hold ERF V2.2 (encrypted, decision 2026-11-25 stands:
  no decryption); ERF_OpenArchive_V22 0x4D03D0 is where the game opens them.
- Dragon Age II: designer*.erf of modules\campaign_base are ERF V3.0 with flags
  0x20000000 (compressed, not encrypted; designerscripts 0): readable with erf3.py.
  The exe holds "MapSearchEnvironment" (same pathfinder family as Origins); .text is
  encrypted on disk, so Ghidra needs a dump of the running game first. Steamless
  handles only Valve's SteamStub, not EA's wrapper, and Dragon Age II is not sold on GOG
  (only a GOG wishlist page, web search 2026-11-25). Tool ready: pe-sieve 0.4.1.1
  (C:\tools\pe-sieve\pe-sieve32.exe, GitHub hasherezade/pe-sieve, SHA-256
  ee684b34...bd59) dumps a running module with its imports rebuilt; run it from
  PowerShell, not Git Bash (Git Bash turns /pid into a path).
- Path grids (Origins): the grid map key is a byte-sized area key taken from the
  position struct (+0x20) (0xA46870 and 13 more callers of 0xA486A0). ReadNavGrid picks
  a grid by position only, so a grid left from the previous area could be chosen.
  HYPOTHESIS, not seen failing.

- Dragon Age II, proven 2026-11-25 evening (games\da2\NOTEBOOK.md, Proven facts): path
  grid layout and where the game keeps it, the engine object list, the script command
  array (639 ids, no names). Its Ghidra program /DragonAge2.dump.exe-38f3bc was still
  in its first analysis when the plan was written.
