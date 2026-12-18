# Puzzle plan (idea, 2026-11-20, not started)

Part of the shared core notebook; the summary and the index are in NOTEBOOK.md. Each game's own details are in games\dao\NOTEBOOK.md and games\da2\NOTEBOOK.md.

The player worries that puzzles could stop a blind playthrough. Where they are:
the Puzzle map section of each game notebook (Origins has most; the Dragon Age II
main campaign has none, only the DLC). The plan discussed, not yet chosen by the
player (the question was left open):

- Done 2026-12-19: the plates of Wilhelm's Cellar (Origins, games\dao\NOTEBOOK.md Stages), the first puzzle
  with step by step help: core\src\tileboard.h is the board logic, scan_puzzle.cpp the speech.
- Prepare in advance from game files, no tests needed: extract the puzzle area
  (.are) and its scripts, list the portals, plates and levers with positions and
  what switches them; find the solution (in scripts, else a walkthrough on the
  web); write a short spoken hint the mod says on entering the area.
- General improvements that help everywhere: the scanner says an object's state
  (lever down, plate pressed); in the Circle Tower Fade, a "current form" line.
- Check on the spot only what files cannot show: whether the scanner sees these
  objects in the live game and under which names, how walking copes (walls, the
  Gauntlet bridge). Ask the player to save just before the puzzle so a test is one
  or two short runs.
- Reaching a puzzle early, both HYPOTHESIS: a save downloaded from the web (ask
  first), or the Origins developer console with BioWare's own test scripts
  (resources zz_tr_tour_gauntlet_puzzles.utt, zz_tr_tour_gauntlet_riddles.utt).
- Order: Circle Tower Fade first (first in the story and the hardest), then the
  Gauntlet, then the rest as the player gets near them.
