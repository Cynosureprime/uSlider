![uSlider logo](/img/uSlider.png)

# uSlider

A sliding window text generator that reads lines from stdin and outputs all substrings within a specified length range. Supports UTF-8 multibyte characters and `$HEX[]` encoded input.

## Usage

```
linux: cat file | uslider [-p] <min> <max> [lower] [upper]
win: type file | uslider [-p] <min> <max> [lower] [upper]
```

| Argument | Description |
|----------|-------------|
| `-p` | (Optional) Record mode: join each run of non-blank lines, then slide over the record |
| `min` | Minimum output substring length |
| `max` | Maximum output substring length |
| `lower` | (Optional) Starting character position (1-based) |
| `upper` | (Optional) Ending character position; without it, no upper limit |

Lines can be of any length, and are never cut. NUL bytes are dropped, so the
text on either side of one is joined.

## Example

```bash
cat wordlist.txt | uslider 2 10
```

Outputs all substrings of length 2–10 from each line.

## Record mode

With `-p`, a record is a run of non-blank lines, ended by a blank line or by
the end of the input. The lines of a record are trimmed of spaces and tabs at
both ends and joined with one space, and the windows are made over the joined
record, so a phrase wrapped across lines is still found. `lower` and `upper`
then apply to the record, in characters. A `$HEX[]` line is decoded before it
is joined. A record can be of any length; it is never truncated.

```bash
uslider -p 8 20 < film.srt
```

Use it for subtitles (.srt), screenplays, e-mail and other text wrapped for
the screen or page. Do not use it for input with no blank lines, such as a
chat log or a word list: the whole input becomes one record.

## $HEX[] Support

Lines in the format `$HEX[deadbeef]` are decoded before processing.

## Building

```bash
make            # Linux binary
make win        # Windows binary (requires x86_64-w64-mingw32-gcc)
make fuzz       # AFL fuzzing binary (requires afl-clang-lto)
make clean      # Remove build artifacts
make release    # Clean, build all, and package into a zip
```

## Credits

* Remo Dentato for his UTF-8 write-up
* @hops for his contributions
* #@waffle for his optimized get32 routines
* CsP and friends for testing