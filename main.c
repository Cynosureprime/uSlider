#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <fcntl.h>

#ifndef NOTINTEL

#include <emmintrin.h>
#include <xmmintrin.h>
#include <tmmintrin.h>

#endif

static char *version = "1.2";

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


static inline size_t u8strlen(const char *s) {
  size_t len=0;

  while (*s) {
    if ((*s & 0xC0) != 0x80) {
        len++;
    }
    s++;
  }

  return len;
}

int main(int argc, char *argv[]) {

#ifdef _WINDOWS
_setmode (_fileno (stdin), _O_BINARY);
#endif // _WINDOWS

    if (argc < 3 || argc > 5) {
        fprintf(stderr, "uslider %s\n", version);
        fprintf(stderr, "Create a sliding window of text from an stdin input with $HEX[] support\n\n");
        fprintf(stderr, "Usage: %s <min> <max> [lower upper]\n\n", argv[0]);
        fprintf(stderr, "Arguments:\n");
        fprintf(stderr, "  min    Minimum output substring length\n");
        fprintf(stderr, "  max    Maximum output substring length\n");
        fprintf(stderr, "  lower  Starting character position (requires upper)\n");
        fprintf(stderr, "  upper  Ending character position\n\n");
        fprintf(stderr, "Example:\n");
        fprintf(stderr, "  cat wordlist.txt | %s 2 10\n", argv[0]);
        return -1;
    }

    size_t min = strtoul(argv[1], NULL, 10);
    size_t max = strtoul(argv[2], NULL, 10);

    if (min < 1) {
        fprintf(stderr, "Error, min cannot be smaller than 1\n");
        return -1;
    }

    if (min > max) {
        fprintf(stderr, "Error, max cannot be smaller than min\n");
        return -1;
    }

    size_t lower = 0;
    size_t upper = 0;
    int enforce = 0;
    if (argc > 3) {
        lower = strtoul(argv[3], NULL, 10);
        upper = strtoul(argv[4], NULL, 10);

        if (lower < 1) {
            fprintf(stderr, "Error, lower cannot be smaller than 1\n");
            return -1;
        }

        if (lower < upper) {
            enforce = 1;
        }

        lower--;
    }


    char line_buf[BUFSIZ + 16];
    char hex_buf[BUFSIZ];
    char write_buf[BUFSIZ + 1];
    char * p;
    size_t line_len = 0;
    size_t line_bytes = 0;
    uint16_t real_pos[BUFSIZ];
    uint8_t chr_len[BUFSIZ];

    memset(line_buf, 0, sizeof(line_buf));

    while (fgets(line_buf, BUFSIZ, stdin) != NULL) {
        line_len = u8strlen(line_buf);
        line_bytes = strlen(line_buf);

        p = line_buf + line_bytes - 1;
        if (*p == '\n') {
            *p = '\0';
            line_len--;
            line_bytes--;
        }

        if ((p != line_buf) && (*--p == '\r')) {
            *p = '\0';
            line_len--;
            line_bytes--;
        }

        if (line_bytes > 6 && memcmp(line_buf, "$HEX[", 5) == 0) {
            int decoded = get32(line_buf + 5, (unsigned char *)hex_buf, (int)(line_bytes - 6));
            if (decoded > 0) {
                memcpy(line_buf, hex_buf, decoded + 1);
                line_bytes = (size_t)decoded;
                line_buf[decoded] = 0;
                line_len   = u8strlen(line_buf);
            } else {
                continue;
            }
        }

        if (enforce == 0) {
            upper = line_len;
        } else if (line_len > upper) {
            line_len = upper;
        }

        if (line_len == 0) continue;
        if (min > line_len) continue;

        // String has at least one UTF-8 character
        if (line_len != line_bytes)
        {

            size_t pos_track = 0;
            size_t char_track = 0;

            for (size_t pos = 0; pos < line_bytes; pos++) {
                char_track++;

                // Either 7-bit ASCII or a UTF-8 starting byte
                if ((line_buf[pos] & 0xc0) != 0x80) {
                    // Store the starting position of each char
                    real_pos[pos_track] = pos;
                    if (pos_track != 0) {
                        // We now know the length of the last string
                        chr_len[pos_track - 1] = char_track;
                    }

                    // If we are the last char in the string we need to set our len
                    if (pos == (line_bytes - 1)) {
                        chr_len[pos_track] = 1;
                    }

                    pos_track++;
                    char_track = 0;

                // This is used to trap when the last char is UTF8 as it won't trigger
                } else if (pos == (line_bytes - 1)) {
                    char_track++;
                    chr_len[pos_track-1] = char_track;
                }
            }

            size_t offset = 0;
            size_t chars_lost = 0;

            for (size_t original_pos = lower; original_pos < line_len; original_pos++) {
                if ((line_bytes - real_pos[original_pos]) < min) break;

                memcpy(write_buf, line_buf + real_pos[original_pos], line_bytes - real_pos[original_pos]);
                write_buf[line_bytes - real_pos[original_pos]] = '\0';

                size_t end = line_len - original_pos;
                if (end > max) {
                    end = max;
                }

                end = (end -1) + offset;
                size_t real_end = real_pos[end] + chr_len[end] - chars_lost;
                size_t cur = 0;

                for(cur = end; cur >= (min+offset); cur--) {
                    write_buf[real_end] = '\0';
                    puts(write_buf);
                    // Find the new length (by calculating total bytes minus,
                    // bytes of last char)
                    real_end = real_end - chr_len[cur];
                }

                // Account for the first letter of the string
                if(cur == (min + offset) - 1) {
                    write_buf[real_end] = '\0';
                    puts(write_buf);
                }

                // Account for the primary loop shift (we shift to the right,
                // so we lose the first char)
                chars_lost += chr_len[offset];

                // As we shift the map changes so we use the offset to get
                // the correct position
                offset++;
            }

        } else {

            // String is 7-bit ASCII
            for (size_t pos = lower; pos < line_len; pos++) {
                if ((line_len - pos) < min) break;
                memcpy(write_buf, line_buf + pos, line_len - pos);
                write_buf[line_len - pos] = '\0';

                size_t end = line_len - pos;
                if (end > max) {
                    end = max;
                }

                for(size_t cur = end; cur >= min; cur--) {
                    write_buf[cur] = '\0';
                    puts(write_buf);
                }
            }

        }
    }
}
