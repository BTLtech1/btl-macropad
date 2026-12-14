# Notes for Claude

Read `AGENTS.md` first. It says how this project works, how to build and test it, and the rules to keep.

@AGENTS.md

## Working in BTL's repositories

- Commit as `BTLtech1 <334086078+BTLtech1@users.noreply.github.com>`, unsigned (run
  `git config commit.gpgsign false` in a fresh clone), with no Co-Authored-By or session lines.
- Ask how pushes should be handled before the first push of a session.
- Say plainly what was tested and what wasn't. Hardware that wasn't in front of you counts as untested.
- The pattern library's code lives in the BTLtech1/BTL-Patterns repository, not here. This repository's
  GitHub build copies it in to publish the player that pads load.
- A pad gets new firmware only when its owner presses Update on its settings page, after GitHub has built it.
