![uSlider logo](/img/uSlider.png)

# uSlider

A sliding window text generator that reads lines from stdin and outputs all substrings within a specified length range. Supports UTF-8 multibyte characters and `$HEX[]` encoded input.

## Usage

```
linux: cat file | uslider [-p] [-w] <min> <max> [lower] [upper]
win: type file | uslider [-p] [-w] <min> <max> [lower] [upper]
```

| Argument | Description |
|----------|-------------|
| `-p` | (Optional) Record mode: join each run of non-blank lines, then slide over the record |
| `-w` | (Optional) Word mode: windows start and end on words |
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

## Word mode

With `-w`, a window starts and ends on a word boundary. A word is a run of
characters that are not whitespace, where whitespace is a space, a tab,
U+00A0 (no-break space) or U+3000 (ideographic space). `min` and `max` still
count characters, including the spaces inside the window. Each window is also
written without its leading and trailing punctuation (`.,!?;:"'` and curly
quotes), when that form differs; each form is written only when its length is
within `min` to `max`. A word longer than `max` makes no window.

```bash
uslider -p -w 8 20 < script.txt
```

Word mode makes far fewer candidates than character windows, but finds only
phrases that begin and end on a word. Use character windows for passwords cut
from inside words, and for scripts written without spaces (Chinese, Japanese,
Thai), where word mode does nothing useful.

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