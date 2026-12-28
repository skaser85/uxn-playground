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

bool convert_file(const char* input_path, String_Builder* output_sb) {

  if (!read_entire_file(input_path, output_sb)) return false;
 
  String_View sv = sb_to_sv(*output_sb);
  *output_sb = (String_Builder){0};
  size_t width = 0;
  while (sv.count > 0) {
    String_View line = sv_chop_by_delim(&sv, '\n');
    if (width == 0) width = line.count;
    for (size_t i = 0; i < line.count; ++i) { 
      char c = line.data[i];
      sb_appendf(output_sb, "%s", c == '.' ? "0" : "1");
    }
    sb_appendf(output_sb, "\n");
  }
 
  if (width == 0) {
    nob_log(ERROR, "Width must be greater than 0!");
    return false;
  } 

  sv = sb_to_sv(*output_sb);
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

  String_View file_name = sv_from_cstr(temp_file_name(input_path));
  file_name = sv_chop_by_delim(&file_name, '.');
  *output_sb = (String_Builder){0};
  sb_appendf(output_sb, "@"SV_Fmt"\n", SV_Arg(file_name));
  for (size_t y = 0; y < sprites_dim; ++y) {
    for (size_t x = 0; x < sprites_dim; ++x) {
      sb_appendf(output_sb, "    ( %ld,%ld )\n", x, y);
      Sprite s = sprites.items[y * sprites_dim + x];
      for (size_t r = 0; r < 8; ++r) {
        Byte row = s.rows[r];
        sb_appendf(output_sb, "    %s%s    ( %s %s )\n", row.hi.hex, row.lo.hex, row.hi.bin, row.lo.bin);
      }
      sb_appendf(output_sb, "\n");
    }
  }

  sb_appendf(output_sb, "\n");

  return true;
}

int main(int argc, char** argv) {
  bool* help = flag_bool("help", false, "Print this help message");
  char** input_path = flag_str("i", "", "Input ASCII sprite file path or directory path");
  char** output_path = flag_str("o", "", "Output Uxntal .tal file path or directory path");
  char** combined_output_fp = flag_str("c", "", "File path to output file that will contain all .tal sprites in one file");
  
  if (!flag_parse(argc, argv)) {
      usage(stderr);
      flag_print_error(stderr);
      exit(1);
  }

  if (*help) {
      usage(stdout);
      exit(0);
  }

  // Allow either `-i path` or positional `path`
  if (*input_path == NULL || strlen(*input_path) == 0) {
      if (flag_rest_argc() > 0) {
          *input_path = flag_rest_argv()[0];
      } else {
          usage(stderr);
          fprintf(stderr, "[ERROR]: Missing input file path (-i)!\n");
          exit(1);
      }
  }

  File_Type input_file_type = get_file_type(*input_path);    
  
  String_View file_name = sv_from_cstr(temp_file_name(*input_path));
  file_name = sv_chop_by_delim(&file_name, '.');
  if (*output_path == NULL || strlen(*output_path) == 0) {
    if (flag_rest_argc() > 1) {
      *output_path = flag_rest_argv()[1];
    } else {
      usage(stderr);
      fprintf(stderr, "[ERROR]: Missing output file path (-o)!\n");
      exit(1);
    }
  }

  File_Type output_file_type = get_file_type(*output_path);
  if ((output_file_type == FILE_DIRECTORY || input_file_type == FILE_DIRECTORY) &&
      !(output_file_type == FILE_DIRECTORY && input_file_type == FILE_DIRECTORY)) {
    usage(stderr);
    fprintf(stderr, "[ERROR]: If input or output is a directory, both must be a directory!");
    exit(1);
  }

  bool use_dir = output_file_type == FILE_DIRECTORY && input_file_type == FILE_DIRECTORY;

  if (*combined_output_fp == NULL || strlen(*combined_output_fp) == 0) {
    if (use_dir && flag_rest_argc() < 3) {
      usage(stderr);
      fprintf(stderr, "[ERROR]: combined_output_fp flag (-c) must be used if both input and output are directories!\n");
      exit(1);
    } else if (flag_rest_argc() >= 3) {
      *combined_output_fp = flag_rest_argv()[2];
    }
  }

  if (use_dir) {
    File_Paths files = {0};
    if (!read_entire_dir(*input_path, &files)) return 1;

    String_Builder output = {0};
    String_Builder sb = {0};
    for (size_t i = 0; i < files.count; ++i) {
      const char* file_name = files.items[i];
      if (strcmp(file_name, ".") == 0 || strcmp(file_name, "..") == 0) continue;
      const char* f = temp_sprintf("%s/%s", *input_path, file_name);
      sb.count = 0;
      if (!convert_file(f, &sb)) return 1;
      nob_log(INFO, "[ascii2uxnsprites] Successfully converted file %s!", file_name);
      const char* out_fp = temp_sprintf("%s/%s.tal", *output_path, file_name);
      if (!write_entire_file(out_fp, sb.items, sb.count)) return 1;
      sb_appendf(&output, "\n");
      for (size_t k = 0; k < sb.count; ++k) {
        da_append(&output, sb.items[k]);
      }
    }

    if (!write_entire_file(*combined_output_fp, output.items, output.count)) return 1;
  } else {
    String_Builder sb = {0};
    if (!convert_file(*input_path, &sb)) return 1;
    nob_log(INFO, "[ascii2uxnsprites] Successfully converted file %s!", temp_file_name(*input_path));
    if (!write_entire_file(*output_path, sb.items, sb.count)) return 1;
  }

  return 0;
}
