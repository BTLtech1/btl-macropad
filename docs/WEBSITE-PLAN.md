# BTL website plan: building blocks

Where the BTL Patterns library is heading, and what's already built for it. Written December 2026.

> **Update (December 2026):** the library has moved to its own public repo, [BTLtech1/BTL-Patterns](https://github.com/BTLtech1/BTL-Patterns). Its `site/` folder is published at btlstudios.org/patterns and, by this repo's build, at the install page's `/patterns/`. Paths below that start with `web/patterns/` now live under `site/` there.

## Now (version 0.1.0)

The library lives inside this repo at `web/patterns/` and is published with the install page on GitHub Pages:
https://btltech1.github.io/btl-macropad/patterns/

GitHub Pages is free static hosting: whatever the build puts in the `site` folder becomes the website. There's no server, so everything (previews, checks, share links) runs in the visitor's browser. That's also why it's cheap and hard to break.

## Building blocks

Each block works on its own, so they can move to a bigger site later without rewriting.

| Block | Status | Where | Reused by |
| --- | --- | --- | --- |
| Pattern format (`.btlfx`) | Done, format 1 | `web/patterns/README.md` | Everything below |
| Engine (parse, run, measure) | Done | `engine/btlfx-core.js` | Page, CI, later BTL Music and the pad |
| Sandbox (worker + CSP) | Done | `engine/btlfx-worker.js`, `btlfx-host.js` | Page, later BTL Music |
| LED preview renderer | Done: strip, ring, shelves, matrix; bare, frosted, channel | `render/led-view.js` | Library, editor, later "my room" preview |
| Safety checks (strobe, speed, power) | Done | `check()` in the engine, `tools/btlfx-vet.mjs` | Page, CI, review |
| Share links (pattern inside the link) | Done | `encodeShare` / `decodeShare` | Page, later BTL Music "open link" |
| Library index + review flag | Done (manual) | `library/index.json` | Page |
| Troubleshooting log | Done | `log.js` | Page |
| Play on my lights | Next | BTL Music runs the same engine and streams to WLED (it already does this for toy modes) | |
| Run on the pad, no PC | Later | A small pattern interpreter in the firmware, best on an ESP32-S3 with 16 MB | |
| Preview in my room | Later | Upload a photo, trace the strip, play on top | |
| Upload from the page | Later | Needs a server or a GitHub-based submission flow (see below) | |
| Accounts, likes, comments | Later | Needs a server | |

## Moving to its own site

When it outgrows the macropad repo:

1. **Own repo** (for example `BTLtech1/btl-patterns`) with the `web/patterns` folder at its root, the vetting tool and the tests. GitHub Pages works the same way there.
2. **Own address.** A custom domain (for example `patterns.btlstore.com`) can point at GitHub Pages with one DNS record, and GitHub provides the https certificate.
3. **Submissions without a server:** a "Submit" button that opens a pre-filled GitHub issue or pull request with the pattern file. CI runs the vetting tool on it and posts the report; BTL reviews and merges. Merging publishes it.
4. **If it needs a server later** (uploads without a GitHub account, likes, comments): a small serverless backend (Cloudflare Workers + D1, or Supabase) behind the same page. The engine, sandbox and checks stay in the browser, and the server re-runs the vetting tool on every upload.

## Decisions needed from BTL

- Domain name for the site, and whether it lives under btlstore.com.
- Whether people need a GitHub account to submit (free, no server) or not (needs a backend).
- Licence for community patterns (suggestion: patterns are shared under CC BY 4.0 unless the author says otherwise).
- Who besides BTL can review and merge.
