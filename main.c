#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>

#ifndef NOTINTEL

#include <emmintrin.h>
#include <xmmintrin.h>
#include <tmmintrin.h>

#endif

static char *version = "1.3";

/* Nibble lookup: 0-9->0-9, a-f/A-F->10-15, else 16 (invalid) */
static const unsigned char trhex[256] = {
    16,16,16,16,16,16,16,16,16,16,17,16,16,17,16,16, /* 00-0f */
    16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,16, /* 10-1f */
    16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,16, /* 20-2f */
     0, 1, 2, 3, 4, 5, 6, 7, 8, 9,16,16,16,16,16,16, /* 30-3f */
    16,10,11,12,13,14,15,16,16,16,16,16,16,16,16,16, /* 40-4f */
    16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,16, /* 50-5f */
    16,10,11,12,13,14,15,16,16,16,16,16,16,16,16,16, /* 60-6f */
    16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,16, /* 70-7f */
    16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,
    16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,
    16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,
    16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,
    16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,
    16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,
    16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,
    16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,
};
#ifdef SMALL32
static int get32(char *iline, unsigned char *dest, int len) {
  unsigned char c,c1,c2, *line = iline;
  int cnt;
  unsigned char *tdest,*curi;

  cnt = 0;
  while ((c=*line++)) {
     c1 = trhex[c];
     c2 = trhex[*line++];
     if (c1 > 15 || c2 >15)
      break;
     cnt++;
     *dest++ = (c1<<4) + c2;
  }
  return(cnt);
}


#else



static int get32(char *iline, unsigned char *dest, int len) {
  unsigned char c, c1, c2, *line = (unsigned char *)iline;
  int cnt=0, x;
  uint64_t *curi, i;

#ifndef NOTINTEL
  volatile __m128i dest128;
  __m128i a128,b128,c128,d128,e128,f128, destmask128;
  uint64_t *fdest = (uint64_t *)&dest128;
  uint64_t *dm = (uint64_t *)&destmask128;
  unsigned short int *dmw = (unsigned short int *)&destmask128;
  uint64_t tdest;
  while (cnt < len) {
      d128 = _mm_loadu_si128((__m128i *)line);
      line += 16;
      /* Convert a-f to A-F */
      a128 = _mm_sub_epi8(d128, _mm_set1_epi8((char)('a'+128)));
      d128 = _mm_xor_si128(d128,
              _mm_andnot_si128(
              _mm_cmpgt_epi8(a128,_mm_set1_epi8((char)(-128+'f'-'a'))),
	      _mm_set1_epi8(0x20)));
      /* Find all 0-9 and A-F characters, create mask */
      a128 = _mm_sub_epi8(d128, _mm_set1_epi8((char)('0'+128)));
      e128 = _mm_sub_epi8(d128, _mm_set1_epi8((char)('A'+128)));
      f128 = _mm_cmpgt_epi8(a128,_mm_set1_epi8((char)(-128+'9'-'0')));
      e128 = _mm_cmpgt_epi8(e128,_mm_set1_epi8((char)(-128+'F'-'A')));
      destmask128 = _mm_and_si128(f128,e128);
      /* remove the bias from ASCII, 0-9 becomes 00-09, A-F => 0a-0f */
      c128 = _mm_or_si128(
              _mm_sub_epi8(_mm_andnot_si128(f128,d128),
	       _mm_andnot_si128(f128,_mm_set1_epi8('0'))),
	      _mm_sub_epi8(_mm_andnot_si128(e128,d128),
	       _mm_andnot_si128(e128,_mm_set1_epi8('A'-10))));
      dest128 = _mm_shuffle_epi8(_mm_or_si128(
             _mm_slli_epi16(_mm_and_si128(c128,_mm_set1_epi16(15)),4),
	     _mm_srli_epi16(_mm_and_si128(c128,_mm_set1_epi16(0x0f00)),8)),
             _mm_set_epi8(15,13,11,9,7,5,3,1,14,12,10,8,6,4,2,0));

      if (dm[0] == 0 && dm[1] == 0 && (len-cnt) >= 8) {
	  *((uint64_t *)dest) = fdest[0];
	  cnt += 8; dest += 8;
      } else {
	  tdest = fdest[0];
	  if (dmw[0] || cnt >= len) break;
	  *dest++ = tdest;cnt++; tdest = tdest >> 8;
	  if (dmw[1] || cnt >= len) break;
	  *dest++ = tdest;cnt++; tdest = tdest >> 8;
	  if (dmw[2] || cnt >= len) break;
	  *dest++ = tdest;cnt++; tdest = tdest >> 8;
	  if (dmw[3] || cnt >= len) break;
	  *dest++ = tdest;cnt++; tdest = tdest >> 8;
	  if (dmw[4] || cnt >= len) break;
	  *dest++ = tdest;cnt++; tdest = tdest >> 8;
	  if (dmw[5] || cnt >= len) break;
	  *dest++ = tdest;cnt++; tdest = tdest >> 8;
	  if (dmw[6] || cnt >= len) break;
	  *dest++ = tdest;cnt++; tdest = tdest >> 8;
	  if (dmw[7] || cnt >= len) break;
	  *dest++ = tdest;cnt++; tdest = tdest >> 8;
     }
  }
#else
  unsigned char *tdest;
  while ((c = *line++)) {
    c1 = trhex[c];
    c2 = trhex[*line];
    if (c1 > 16 || c2 > 16)
      break;
    if (c1 < 16 && c2 < 16) {
      tdest = dest;
      cnt = 1;
      *tdest++ = (c1 << 4) + c2;
      line++;
      curi = (uint64_t *) line;
      while (1) {
        i = *curi++;
        c1 = trhex[(i & 255)];
        c2 = trhex[(i >> 8) & 255];
        if (c1 > 15 || c2 > 15 || cnt >= len)
          goto get32_exit;
        *tdest++ = (c1 << 4) + c2;
        cnt++;
        i >>= 16;
        c1 = trhex[(i & 255)];
        c2 = trhex[(i >> 8) & 255];
        if (c1 > 15 || c2 > 15 || cnt >= len)
          goto get32_exit;
        *tdest++ = (c1 << 4) + c2;
        cnt++;
        i >>= 16;
        c1 = trhex[(i & 255)];
        c2 = trhex[(i >> 8) & 255];
        if (c1 > 15 || c2 > 15 || cnt >= len)
          goto get32_exit;
        *tdest++ = (c1 << 4) + c2;
        cnt++;
        i >>= 16;
        c1 = trhex[(i & 255)];
        c2 = trhex[(i >> 8) & 255];
        if (c1 > 15 || c2 > 15 || cnt >= len)
          goto get32_exit;
        *tdest++ = (c1 << 4) + c2;
        cnt++;
      }
    }
  }
#endif
get32_exit:
  return (cnt);
}

#endif

static size_t min, max, lower, upper;
static int enforce;
static size_t *cpos, ccap;      /* byte offset of each character start */

static void *grow(void *p, size_t n)
{
    if (!(p = realloc(p, n))) {
        fprintf(stderr, "Error, out of memory for a %zu-byte record\n", n);
        exit(1);
    }
    return p;
}

static char obuf[1 << 16];     /* output, written in blocks */
static size_t olen;

static void flush_out(void)
{
    fwrite(obuf, 1, olen, stdout);
    olen = 0;
}

static void out(const char *s, size_t n)
{
    if (olen + n + 1 > sizeof(obuf)) {
        flush_out();
        if (n + 1 > sizeof(obuf)) {
            fwrite(s, 1, n, stdout);
            putchar('\n');
            return;
        }
    }
    memcpy(obuf + olen, s, n);
    olen += n;
    obuf[olen++] = '\n';
}

/* Fill cpos[] with the start of each UTF-8 character in s[0..bytes); cpos[count] = bytes */
static size_t charmap(const char *s, size_t bytes)
{
    size_t n = 0;
    if (ccap < bytes + 1) cpos = grow(cpos, (ccap = bytes + 1) * sizeof(*cpos));
    for (size_t i = 0; i < bytes; i++)
        if ((s[i] & 0xC0) != 0x80) cpos[n++] = i;
    cpos[n] = bytes;
    return n;
}

/* Every window of min..max characters in s[0..bytes), longest first from each start */
static void windows(const char *s, size_t bytes)
{
    size_t n = charmap(s, bytes);
    if (enforce && n > upper) n = upper;
    for (size_t i = lower; i < n && n - i >= min; i++) {
        size_t k = n - i;
        if (k > max) k = max;
        for (; k >= min; k--) out(s + cpos[i], cpos[i + k] - cpos[i]);
    }
}

static char ibuf[1 << 16];     /* input, read in blocks */
static size_t ipos, ilen;

/* Read one line of any length into *b, without its end (\n or a NUL byte) or a \r before it,
   followed by 16 zero bytes for get32. Returns its length, or (size_t)-1 at EOF */
static size_t readline(char **b, size_t *cap)
{
    size_t n = 0;
    int got = 0;

    for (;;) {
        if (ipos == ilen) {
            ipos = 0;
            if (!(ilen = fread(ibuf, 1, sizeof(ibuf), stdin))) {
                if (ferror(stdin)) {
                    fprintf(stderr, "Error reading input\n");
                    exit(1);
                }
                break;
            }
        }
        got = 1;
        char *nl = memchr(ibuf + ipos, '\n', ilen - ipos);
        char *z = memchr(ibuf + ipos, '\0', (nl ? (size_t)(nl - ibuf) : ilen) - ipos);
        if (z) nl = z;              /* a NUL byte is read as a line break */
        size_t k = (nl ? (size_t)(nl - ibuf) : ilen) - ipos;
        if (*cap < n + k + 17) *b = grow(*b, *cap = (n + k + 17) * 2);
        memcpy(*b + n, ibuf + ipos, k);
        n += k;
        ipos += k;
        if (nl) {
            ipos++;
            break;
        }
    }
    if (!got) return (size_t)-1;
    if (n && (*b)[n - 1] == '\r') n--;
    memset(*b + n, 0, 17);
    return n;
}

static int record;             /* -p */
static char *rec;              /* the record being joined */
static size_t rcap, rlen;

/* One input line: its windows, or (-p) part of the record, where a blank line ends the record */
static void line(const char *s, size_t n)
{
    size_t a;

    if (!record) {
        windows(s, n);
        return;
    }
    for (a = 0; a < n && (s[a] == ' ' || s[a] == '\t'); a++) ;
    while (n > a && (s[n - 1] == ' ' || s[n - 1] == '\t')) n--;
    if (a == n) {
        windows(rec, rlen);
        rlen = 0;
        return;
    }
    if (rcap < rlen + 1 + n - a) rec = grow(rec, rcap = (rlen + 1 + n - a) * 2);
    if (rlen) rec[rlen++] = ' ';
    memcpy(rec + rlen, s + a, n - a);
    rlen += n - a;
}

static int usage(const char *prog)
{
    fprintf(stderr, "uslider %s\n", version);
    fprintf(stderr, "Create a sliding window of text from an stdin input with $HEX[] support\n\n");
    fprintf(stderr, "Usage: %s [-p] <min> <max> [lower upper]\n\n", prog);
    fprintf(stderr, "Options:\n");
    fprintf(stderr, "  -p     Record mode: join each run of non-blank lines with a space,\n");
    fprintf(stderr, "         and slide over the record (subtitles, scripts, wrapped text)\n\n");
    fprintf(stderr, "Arguments:\n");
    fprintf(stderr, "  min    Minimum output substring length\n");
    fprintf(stderr, "  max    Maximum output substring length\n");
    fprintf(stderr, "  lower  Starting character position (1-based)\n");
    fprintf(stderr, "  upper  Ending character position; without it, no upper limit\n\n");
    fprintf(stderr, "A NUL byte is read as a line break.\n\n");
    fprintf(stderr, "Example:\n");
    fprintf(stderr, "  cat wordlist.txt | %s 2 10\n", prog);
    return -1;
}

int main(int argc, char *argv[]) {

#ifdef _WINDOWS
_setmode (_fileno (stdin), _O_BINARY);
#endif // _WINDOWS

    const char *prog = argv[0];
    int opt;

    while ((opt = getopt(argc, argv, "p")) != -1) {
        if (opt == 'p') record = 1;
        else return usage(prog);
    }
    argc -= optind;
    argv += optind;

    if (argc < 2 || argc > 4) return usage(prog);

    min = strtoul(argv[0], NULL, 10);
    max = strtoul(argv[1], NULL, 10);

    if (min < 1) {
        fprintf(stderr, "Error, min cannot be smaller than 1\n");
        return -1;
    }

    if (min > max) {
        fprintf(stderr, "Error, max cannot be smaller than min\n");
        return -1;
    }

    if (argc > 2) {
        lower = strtoul(argv[2], NULL, 10);
        upper = argc > 3 ? strtoul(argv[3], NULL, 10) : 0;

        if (lower < 1) {
            fprintf(stderr, "Error, lower cannot be smaller than 1\n");
            return -1;
        }

        if (lower < upper) {
            enforce = 1;
        }

        lower--;
    }

    char *ln = NULL, *hex = NULL;
    size_t lcap = 0, hcap = 0, n;

    while ((n = readline(&ln, &lcap)) != (size_t)-1) {
        if (n > 6 && memcmp(ln, "$HEX[", 5) == 0) {
            if (hcap < n) hex = grow(hex, hcap = n);
            int decoded = get32(ln + 5, (unsigned char *)hex, (int)(n - 6));
            if (decoded <= 0) continue;
            /* a NUL byte in the decoded text is a line break too */
            for (char *p = hex, *e = hex + decoded, *z; ; p = z + 1) {
                z = memchr(p, '\0', (size_t)(e - p));
                line(p, (size_t)((z ? z : e) - p));
                if (!z) break;
            }
            continue;
        }
        line(ln, n);
    }
    if (record) windows(rec, rlen);
    flush_out();
    if (fflush(stdout) || ferror(stdout)) {
        perror("Error writing output");
        return 1;
    }
    return 0;
}
