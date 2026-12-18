# Web page archiver

[Français](README.fr.md)

A tool that keeps a dated, verifiable record of changes to web pages and of
pages that disappear. 

## How it works

1. `archiver.py` reads a list of URLs (`urls.txt`).
2. `curl.exe` downloads each page (3 attempts before giving up).
3. `moteur.exe`, written in  C, strips tags, scripts and
   styles, normalizes whitespace, then computes two SHA-256 fingerprints:
   one for the raw page and one for the cleaned text.
4. The text fingerprint is compared with the last known one (`state.json`).
   Each page gets a status:
   - `NEW`: first observation;
   - `UNCHANGED`: identical text (nothing is recorded);
   - `CHANGED`: text modified;
   - `GONE`: page removed (HTTP 404 or 410);
   - `ERROR`: technical problem (network, server). This is not evidence that
     the page disappeared.
5. Each event is appended to `journal.jsonl`, a hash-chained log: every line
   contains the hash of the previous one. Modifying or deleting a line in the
   middle breaks the chain, and `python journal.py verify` reports where.
6. Each cycle is committed to Git and pushed to every configured remote.

## Requirements

- Windows 10 or 11 (the script uses `curl.exe` from `System32`)
- Python 3
- MinGW (`gcc`) and `make`
- Git

## Installation

```
mingw32-make
```

This builds `moteur.exe` (if plain `make` is recognized on your machine, use
it instead).

## Usage

1. Copy `urls.exemple.txt` to `urls.txt` and put your URLs in it, one per
   line (lines starting with `#` are ignored).
2. Run a cycle:

```
python archiver.py
```

3. Check the integrity of the log:

```
python journal.py verify
```

**Important**: the script writes its data (`archive/`, `journal.jsonl`,
`state.json`) and its commits in its own folder. Use it in a working folder
of your own, initialized with `git init` and connected to your own remotes
(`git remote add ...`). Do not run it inside a clone of this code
repository.

## Limitations

- Pages rendered with JavaScript are not captured: `curl` does not run it.
- Pages that change on every visit (ads, counters, dates) produce false
  `CHANGED` events. It is better to monitor specific pages (an article)
  than a home page.
- The log proves internal consistency, not completeness: if the last lines
  are cut off, what remains is still consistent. Only independent remote
  copies can reveal this.
- Timestamps come from the machine's clock, so they can be forged. A
  third-party timestamp (RFC 3161, OpenTimestamps) would be stronger, but
  it is not implemented here.
- Records are hard to delete without it being noticed, not impossible to
  delete.
- Republishing full copies of third-party pages may raise copyright issues:
  check before publishing your archives.

## License

MIT