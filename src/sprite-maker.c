#include "math.h"

#include "./third-party/raylib/src/raylib.h"

#define NOB_IMPLEMENTATION
#include "./third-party/nob.h"

#define CANVAS_DIM 832

#define RESOLUTION_BUTTON_WIDTH 100
#define RESOLUTION_BUTTON_FONT_SIZE 60 

#define FUNCTION_BUTTON_FONT_SIZE 45

#define TEXT_BOX_FONT_SIZE 45

typedef struct {
  char bin[5];
  char hex[2];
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

typedef struct {
  size_t row;
  size_t col;
  size_t index;
  bool filled;  
} Tile;

typedef struct {
  Tile *items;
  size_t count;
  size_t capacity;
} Tiles;
typedef enum { 
  MODAL_NONE, 
  MODAL_SAVE, 
  MODAL_LOAD 
} ModalMode;

void strbin2strhex(const char *strbin, char *out, size_t out_size) {
  long val = strtol(strbin, NULL, 2);
  snprintf(out, out_size, "%01lx", val);
}

void InitTiles(Tiles* tiles, size_t canvas_res) {
  tiles->count = 0;
  for (size_t y = 0; y < canvas_res; ++y) {
    for (size_t x = 0; x < canvas_res; ++x) {
      Tile t = { .row = y, .col = x, .index = (y * canvas_res)+x, .filled = false };
      da_append(tiles, t);
    }
  }
}

bool SaveTilesToTal(const Tiles *tiles, size_t canvas_res, const char *output_path) {
  size_t sprites_dim = canvas_res / 8;
  Sprites sprites = {0};
  for (size_t i = 0; i < sprites_dim * sprites_dim; ++i) {
    Sprite s = {0};
    da_append(&sprites, s);
  }

  for (size_t sy = 0; sy < sprites_dim; ++sy) {
    for (size_t sx = 0; sx < sprites_dim; ++sx) {
      Sprite *s = &sprites.items[sy * sprites_dim + sx];
      for (size_t r = 0; r < 8; ++r) {
        Byte *row = &s->rows[r];
        size_t py = sy * 8 + r;

        for (size_t b = 0; b < 4; ++b) {
          size_t px_hi = sx * 8 + b;
          size_t px_lo = sx * 8 + 4 + b;
          row->hi.bin[b] = tiles->items[py * canvas_res + px_hi].filled ? '1' : '0';
          row->lo.bin[b] = tiles->items[py * canvas_res + px_lo].filled ? '1' : '0';
        }
        row->hi.bin[4] = '\0';
        row->lo.bin[4] = '\0';

        strbin2strhex(row->hi.bin, row->hi.hex, sizeof(row->hi.hex));
        strbin2strhex(row->lo.bin, row->lo.hex, sizeof(row->lo.hex));
      }
    }
  }

  String_View label = sv_from_cstr(temp_file_name(output_path));
  label = sv_chop_by_delim(&label, '.');

  String_Builder sb = {0};
  sb_appendf(&sb, "@"SV_Fmt"\n", SV_Arg(label));
  for (size_t sy = 0; sy < sprites_dim; ++sy) {
    for (size_t sx = 0; sx < sprites_dim; ++sx) {
      sb_appendf(&sb, "    ( %zu,%zu )\n", sx, sy);
      Sprite s = sprites.items[sy * sprites_dim + sx];
      for (size_t r = 0; r < 8; ++r) {
        Byte row = s.rows[r];
        sb_appendf(&sb, "    %s%s    ( %s %s )\n", row.hi.hex, row.lo.hex, row.hi.bin, row.lo.bin);
      }
      sb_appendf(&sb, "\n");
    }
  }
  sb_appendf(&sb, "\n");

  bool ok = write_entire_file(output_path, sb.items, sb.count);
  da_free(sprites);
  sb_free(sb);
  return ok;
}

bool LoadTilesFromTal(Tiles *tiles, size_t *canvas_res, const char *input_path) {
  String_Builder sb = {0};
  if (!read_entire_file(input_path, &sb)) return false;

  // Collect all 2-digit hex bytes while skipping @labels and ( comments )
  unsigned char *bytes = NULL;
  size_t byte_count = 0;
  size_t byte_cap = 0;

  bool in_comment = false;
  for (size_t i = 0; i < sb.count; ++i) {
    char c = sb.items[i];
    if (c == '(') { in_comment = true; continue; }
    if (c == ')') { in_comment = false; continue; }
    if (in_comment) continue;

    // Skip @label lines
    if (c == '@') {
      while (i < sb.count && sb.items[i] != '\n') i++;
      continue;
    }

    if (isxdigit((unsigned char)c) && i + 1 < sb.count && isxdigit((unsigned char)sb.items[i + 1])) {
      char hex[3] = { c, sb.items[i + 1], '\0' };
      unsigned char val = (unsigned char)strtol(hex, NULL, 16);
      if (byte_count >= byte_cap) {
        byte_cap = byte_cap ? byte_cap * 2 : 64;
        bytes = realloc(bytes, byte_cap);
      }
      bytes[byte_count++] = val;
      i++; // advance past second hex digit
    }
  }
  sb_free(sb);

  // Detect resolution from total byte count (8, 32, 128, or 512 bytes)
  size_t new_res = 0;
  if (byte_count == 8)        new_res = 8;
  else if (byte_count == 32)  new_res = 16;
  else if (byte_count == 128) new_res = 32;
  else if (byte_count == 512) new_res = 64;
  else {
    nob_log(ERROR, "Unsupported sprite byte count (%zu) in %s", byte_count, input_path);
    free(bytes);
    return false;
  }

  *canvas_res = new_res;
  InitTiles(tiles, new_res);

  size_t sprites_dim = new_res / 8;
  size_t idx = 0;
  for (size_t sy = 0; sy < sprites_dim; ++sy) {
    for (size_t sx = 0; sx < sprites_dim; ++sx) {
      for (size_t r = 0; r < 8; ++r) {
        unsigned char b = bytes[idx++];
        size_t py = sy * 8 + r;
        for (size_t bit = 0; bit < 8; ++bit) {
          size_t px = sx * 8 + bit;
          tiles->items[py * new_res + px].filled = ((b >> (7 - bit)) & 1) != 0;
        }
      }
    }
  }

  free(bytes);
  return true;
}

bool DrawButton(size_t x, size_t y, const char* text, Vector2 mouse_pos, size_t font_size, size_t button_width) {
  size_t pad = 10;
  int text_width = MeasureText(text, font_size);
  size_t w = button_width;
  if (w == 0) w = text_width + pad*2;
  size_t h = font_size + pad*2;
  Rectangle r = { .x = x, .y = y, .width = w, .height = h };
  bool clicked = false;
  if (CheckCollisionPointRec(mouse_pos, r)) {
    clicked = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    DrawRectangleRec(r, BLACK);
    DrawText(text, (x+w/2)-(text_width/2), (y+h/2)-(font_size/2), font_size, WHITE);
  } else {
    DrawRectangleRec(r, WHITE);
    DrawText(text, (x+w/2)-(text_width/2), (y+h/2)-(font_size/2), font_size, BLACK);
  }
  DrawRectangleLinesEx(r, 5, PURPLE);
  return clicked;
}

void FlipTilesHorizontal(Tiles *tiles, size_t canvas_res) {
  for (size_t y = 0; y < canvas_res; ++y) {
    for (size_t x = 0; x < canvas_res / 2; ++x) {
      size_t left_idx = y * canvas_res + x;
      size_t right_idx = y * canvas_res + (canvas_res - 1 - x);
      bool tmp = tiles->items[left_idx].filled;
      tiles->items[left_idx].filled = tiles->items[right_idx].filled;
      tiles->items[right_idx].filled = tmp;
    }
  }
}

int main(void) {
  InitWindow(1620, 1080, "Uxn Sprite Maker");

  size_t CANVAS_RESOLUTION = 8;
  Tiles tiles = {0};
  InitTiles(&tiles, CANVAS_RESOLUTION);

  size_t pen_multiplier = 2;

  bool show_save_modal = false;
  char filename[128] = "sprite.tal";
  size_t filename_len = strlen(filename);

  ModalMode modal_mode = MODAL_NONE;

  while (!WindowShouldClose()) {
    ClearBackground(GetColor(0x181818FF));
    BeginDrawing();

    Vector2 m = GetMousePosition();
    
    if (show_save_modal) {
      int key = GetCharPressed();
      while (key > 0) {
        if (key >= 32 && key <= 125) {
          filename[filename_len] = key;
          filename_len++;
        }
        key = GetCharPressed();
      }

      if (IsKeyPressed(KEY_BACKSPACE) && filename_len > 0) {
        filename[--filename_len] = '\0'; 
      } else if (IsKeyPressed(KEY_ENTER) && filename_len > 0) {
        if (modal_mode == MODAL_SAVE) {
          if (SaveTilesToTal(&tiles, CANVAS_RESOLUTION, filename)) {
            nob_log(INFO, "Saved sprite to %s", filename);
          }
          show_save_modal = false;
        } else if (modal_mode == MODAL_LOAD) {
          if (LoadTilesFromTal(&tiles, &CANVAS_RESOLUTION, filename)) {
            if (pen_multiplier > CANVAS_RESOLUTION) pen_multiplier = CANVAS_RESOLUTION;
            nob_log(INFO, "Loaded sprite from %s", filename);
          }
          show_save_modal = false;
        }
        modal_mode = MODAL_NONE;
      } else if (IsKeyPressed(KEY_ESCAPE)) {
        show_save_modal = false;
      }

      size_t w = GetScreenWidth()/2;
      size_t h = GetScreenHeight()/8;
      
      Rectangle r = { .x = GetScreenWidth()/2-w/2, .y = GetScreenHeight()/2-h/2, .width = w, .height = h };
      
      DrawText(
          modal_mode == MODAL_SAVE ? "Save file name..." : "Load tal file...", 
          r.x, 
          r.y-TEXT_BOX_FONT_SIZE*1.5, 
          TEXT_BOX_FONT_SIZE, 
          BLUE);
      
      DrawRectangleRec(r, GRAY);
      DrawRectangleLinesEx(r, 3, YELLOW);
      
      DrawText(TextFormat("%s", filename), r.x+10, r.y+r.height/2-TEXT_BOX_FONT_SIZE/2, TEXT_BOX_FONT_SIZE, BLACK);
      
      r.x = r.x+MeasureText(TextFormat("%s", filename), TEXT_BOX_FONT_SIZE)+TEXT_BOX_FONT_SIZE/4;
      r.y = r.y+r.height/3-TEXT_BOX_FONT_SIZE/3;
      r.width = TEXT_BOX_FONT_SIZE/2;
      r.height = TEXT_BOX_FONT_SIZE*1.5;
      DrawRectangleRec(r, YELLOW);
    } else {
      Rectangle canvas = { 
        .x = GetScreenWidth()/2-CANVAS_DIM/2, 
        .y = GetScreenHeight()/2-CANVAS_DIM/2, 
        .width = CANVAS_DIM, 
        .height = CANVAS_DIM 
      };
      DrawRectangleLinesEx(canvas, 1, WHITE);

      float wheel = GetMouseWheelMove();
      if (wheel > 0.0f) {
        if (pen_multiplier < CANVAS_RESOLUTION) pen_multiplier++;
      } else if (wheel < 0.0f) {
        if (pen_multiplier > 1) pen_multiplier--;
      }

      float gap = (float)CANVAS_DIM / (float)CANVAS_RESOLUTION;
      float pen_size = gap * (float)pen_multiplier;
      float w = canvas.x + canvas.width;
      float h = canvas.y + canvas.height;

      // 1. Compute hovered grid bounds BEFORE the tile loop
      bool mouse_in_canvas = CheckCollisionPointRec(m, canvas);
      int hover_x = (int)floorf((m.x - canvas.x) / gap);
      int hover_y = (int)floorf((m.y - canvas.y) / gap);
      int half = (int)(pen_multiplier - 1) / 2;
      int start_x = hover_x - half;
      int start_y = hover_y - half;
      int end_x = start_x + (int)pen_multiplier - 1;
      int end_y = start_y + (int)pen_multiplier - 1;

      for (size_t y = 0; y < CANVAS_RESOLUTION; ++y) {
        float y_pos = canvas.y + (y * gap);
        DrawLine((int)canvas.x, (int)y_pos, (int)w, (int)y_pos, GRAY);
        for (size_t x = 0; x < CANVAS_RESOLUTION; ++x) {
          float x_pos = canvas.x + (x * gap);
          DrawLine((int)x_pos, (int)canvas.y, (int)x_pos, (int)h, GRAY);
          Tile* t = &tiles.items[y * CANVAS_RESOLUTION + x];
          Rectangle r = { .x = x_pos, .y = y_pos, .width = gap, .height = gap };
          if (t->filled) DrawRectangleRec(r, WHITE);

          // 2. Check if this cell is inside the snapped pen bounds
          bool in_pen = mouse_in_canvas &&
                        (int)x >= start_x && (int)x <= end_x &&
                        (int)y >= start_y && (int)y <= end_y;

          if (in_pen) {
            if (t->filled) {
              DrawRectangleLinesEx(r, 3, LIME);
            } else {
              DrawRectangleRec(r, GREEN);
            }
            if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
              t->filled = true;
            } else if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) {
              t->filled = false;
            }
          }
        }
      }

      DrawLine(canvas.x+canvas.width/2, canvas.y, canvas.x+canvas.width/2, canvas.y+canvas.height, BLUE);
      DrawLine(canvas.x, canvas.y+canvas.height/2, canvas.x+canvas.width, canvas.y+canvas.height/2, GREEN);

      size_t y = canvas.y+20; 
      size_t x = canvas.x/2-MeasureText("Resolution:", FUNCTION_BUTTON_FONT_SIZE)/2;
      DrawText("Resolution:", x, y, FUNCTION_BUTTON_FONT_SIZE, WHITE);

      y += FUNCTION_BUTTON_FONT_SIZE*2;
      x = canvas.x/2 - RESOLUTION_BUTTON_WIDTH/2;
      if (DrawButton(x, y, "08", m, RESOLUTION_BUTTON_FONT_SIZE, RESOLUTION_BUTTON_WIDTH)) {
        CANVAS_RESOLUTION = 8;
        if (pen_multiplier > CANVAS_RESOLUTION) pen_multiplier = CANVAS_RESOLUTION;
        InitTiles(&tiles, CANVAS_RESOLUTION);
      }
     
      y += RESOLUTION_BUTTON_FONT_SIZE*2; 
      if (DrawButton(x, y, "16", m, RESOLUTION_BUTTON_FONT_SIZE, RESOLUTION_BUTTON_WIDTH)) {
        CANVAS_RESOLUTION = 16;
        if (pen_multiplier > CANVAS_RESOLUTION) pen_multiplier = CANVAS_RESOLUTION;
        InitTiles(&tiles, CANVAS_RESOLUTION);
      }
     
      y += RESOLUTION_BUTTON_FONT_SIZE*2; 
      if (DrawButton(x, y, "32", m, RESOLUTION_BUTTON_FONT_SIZE, RESOLUTION_BUTTON_WIDTH)) {
        CANVAS_RESOLUTION = 32;
        if (pen_multiplier > CANVAS_RESOLUTION) pen_multiplier = CANVAS_RESOLUTION;
        InitTiles(&tiles, CANVAS_RESOLUTION);
      }
     
      y += RESOLUTION_BUTTON_FONT_SIZE*2; 
      if (DrawButton(x, y, "64", m, RESOLUTION_BUTTON_FONT_SIZE, RESOLUTION_BUTTON_WIDTH)) {
        CANVAS_RESOLUTION = 64;
        if (pen_multiplier > CANVAS_RESOLUTION) pen_multiplier = CANVAS_RESOLUTION;
        InitTiles(&tiles, CANVAS_RESOLUTION);
      }

      y = canvas.y;
      x = canvas.x+canvas.width+20;
      if (DrawButton(x, y, "Clear", m, FUNCTION_BUTTON_FONT_SIZE, 0)) {
        for (size_t y = 0; y < CANVAS_RESOLUTION; ++y) {
          for (size_t x = 0; x < CANVAS_RESOLUTION; ++x) {
            Tile* t = &tiles.items[y * CANVAS_RESOLUTION + x];
            if (t->filled) t->filled = false;
          }
        }
      }

      y += FUNCTION_BUTTON_FONT_SIZE*2;
      if (DrawButton(x, y, "Save", m, FUNCTION_BUTTON_FONT_SIZE, 0)) {
        modal_mode = MODAL_SAVE;
        show_save_modal = true;
      }
      
      y += FUNCTION_BUTTON_FONT_SIZE * 2;
      if (DrawButton(x, y, "Load", m, FUNCTION_BUTTON_FONT_SIZE, 0)) {
        modal_mode = MODAL_LOAD;
        show_save_modal = true;
      }
      
      y += FUNCTION_BUTTON_FONT_SIZE*2;
      if (DrawButton(x, y, "Flip Horizontal", m, FUNCTION_BUTTON_FONT_SIZE, 0)) {
        FlipTilesHorizontal(&tiles, CANVAS_RESOLUTION);
      }

      // 3. Draw snapped pen outline AFTER the tile loop
      if (mouse_in_canvas) {
        Rectangle pen = {
          .x = canvas.x + (start_x * gap),
          .y = canvas.y + (start_y * gap),
          .width = pen_size,
          .height = pen_size
        };
        DrawRectangleLinesEx(pen, 5, PINK);
      }

      DrawText(TextFormat("Pen: %zux%zu", pen_multiplier, pen_multiplier), 10, 20, 40, WHITE);
    }

    EndDrawing();
  }

  CloseWindow();
}
