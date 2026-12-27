#include <stdio.h>

#define NOB_IMPLEMENTATION
#define NOB_STRIP_PREFIX
#include "./third-party/nob.h"

#define FLAG_IMPLEMENTATION
#include "./third-party/flag.h"

typedef struct {
  const char* bin;
  char* hex;
} Nibble;

typedef struct {
  Nibble hi;
  Nibble lo;
} Byte;

typedef struct {
  Byte rows[8];
} Sprite;

typedef struct {
  Sprite *items;
  size_t count;
  size_t capacity;
} Sprites;

void strbin2strhex(const char *strbin, char *out, size_t out_size) {
  long val = strtol(strbin, NULL, 2);
  snprintf(out, out_size, "%01lx", val);
}

void usage(FILE *stream)
{
    fprintf(stream, "Usage: ./example [OPTIONS] [--] [ARGS]\n");
    fprintf(stream, "OPTIONS:\n");
    flag_print_options(stream);
}

int main(int argc, char** argv) {
  bool* help = flag_bool("help", false, "Print this help message");
  char** input_fp = flag_str("input_fp", "", "Input file path");
  
  if (!flag_parse(argc, argv)) {
      usage(stderr);
      flag_print_error(stderr);
      exit(1);
  }

  argc = flag_rest_argc();
  argv = flag_rest_argv();

  if (*help) {
      usage(stdout);
      exit(0);
  }

  if (strlen(*input_fp)) {
    
  } else {
    fprintf(stderr, "[ERROR]: Missing input file path!\n");
    exit(1);
  }

  String_View dir = sv_from_cstr(temp_dir_name(*input_fp));
  String_View file_name = sv_from_cstr(temp_file_name(*input_fp));
  file_name = sv_chop_by_delim(&file_name, '.');
  String_View ext = sv_from_cstr(temp_file_ext(*input_fp));

  const char* out_fp = temp_sprintf(SV_Fmt"/"SV_Fmt"-out"SV_Fmt, SV_Arg(dir), SV_Arg(file_name), SV_Arg(ext));
  nob_log(INFO, "%s", out_fp);

  String_Builder sb = {0};
  if (!read_entire_file(*input_fp, &sb)) return 1;
 
  String_View sv = sb_to_sv(sb);
  sb = (String_Builder){0};
  size_t width = 0;
  while (sv.count > 0) {
    String_View line = sv_chop_by_delim(&sv, '\n');
    if (width == 0) width = line.count;
    for (size_t i = 0; i < line.count; ++i) { 
      char c = line.data[i];
      sb_appendf(&sb, "%s", c == '.' ? "0" : "1");
    }
    sb_appendf(&sb, "\n");
  }
 
  if (width == 0) {
    nob_log(ERROR, "Width must be greater than 0!");
    return 1;
  } 
  sv = sb_to_sv(sb);
  size_t sprites_dim = width / 8;
  Sprites sprites = {0};
  for (size_t y = 0; y < sprites_dim; ++y) {
    for (size_t x= 0; x < sprites_dim; ++x) {
      Sprite s = {0};
      da_append(&sprites, s);
    }
  }

  size_t sprite_x = 0;
  size_t sprite_y = 0;
  size_t row = 0;
  while (sv.count > 0) {
    String_View line = sv_chop_by_delim(&sv, '\n');
    if (line.count == 0) continue;
    while (line.count > 0) {
      String_View chunk = sv_chop_left(&line, 8);
      
      Byte* r = &sprites.items[sprite_y * sprites_dim + sprite_x].rows[row];
     
      r->hi.bin = temp_sv_to_cstr(sv_chop_left(&chunk, 4));
      char hex[2];
      strbin2strhex(r->hi.bin, hex, sizeof(hex));
      r->hi.hex = temp_strdup(hex);

      r->lo.bin = temp_sv_to_cstr(chunk);
      strbin2strhex(r->lo.bin, hex, sizeof(hex));
      r->lo.hex = temp_strdup(hex);
      
      sprite_x++; 
    }
    row++;
    sprite_x = 0;
    if (row == 8) {
      sprite_y++;
      row = 0;
    }
  }

  sb = (String_Builder){0};
  sb_appendf(&sb, "@"SV_Fmt"\n", SV_Arg(file_name));
  for (size_t y = 0; y < sprites_dim; ++y) {
    for (size_t x = 0; x < sprites_dim; ++x) {
      sb_appendf(&sb, "    ( %ld,%ld )\n", x, y);
      Sprite s = sprites.items[y * sprites_dim + x];
      for (size_t r = 0; r < 8; ++r) {
        Byte row = s.rows[r];
        sb_appendf(&sb, "    %s%s    ( %s %s )\n", row.hi.hex, row.lo.hex, row.hi.bin, row.lo.bin);
      }
      sb_appendf(&sb, "\n");
    }
  }
  
  write_entire_file(out_fp, sb.items, sb.count);

  return 0;
}
