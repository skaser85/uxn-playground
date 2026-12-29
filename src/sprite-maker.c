
#include "./third-party/raylib/src/raylib.h"

#define NOB_IMPLEMENTATION
#include "./third-party/nob.h"

#define CANVAS_DIM 800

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

bool DrawButton(size_t x, size_t y, const char* text, Vector2 mouse_pos) {
  int font_size = 30;
  size_t pad = 10;
  int text_width = MeasureText(text, font_size);
  size_t w = text_width + pad*2;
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

void InitTiles(Tiles* tiles, size_t canvas_res) {
  tiles->count = 0;
  for (size_t y = 0; y < canvas_res; ++y) {
    for (size_t x = 0; x < canvas_res; ++x) {
      Tile t = { .row = y, .col = x, .index = (y * canvas_res)+x, .filled = false };
      da_append(tiles, t);
    }
  }
}

int main(void) {
  InitWindow(1200, 960, "Uxn Sprite Maker");

  size_t CANVAS_RESOLUTION = 8;
  Tiles tiles = {0};
  InitTiles(&tiles, CANVAS_RESOLUTION);

  while (!WindowShouldClose()) {
    ClearBackground(GetColor(0x181818FF));
    BeginDrawing();

    Rectangle canvas = { .x = GetScreenWidth()/2-CANVAS_DIM/2, .y = GetScreenHeight()/2-CANVAS_DIM/2, .width = CANVAS_DIM, .height = CANVAS_DIM };
    DrawRectangleLinesEx(canvas, 1, WHITE);

    Vector2 m = GetMousePosition();
    size_t gap = CANVAS_DIM / CANVAS_RESOLUTION;
    size_t w = canvas.x + canvas.width;
    size_t h = canvas.y + canvas.height;
    for (size_t y = 0; y < CANVAS_RESOLUTION; ++y) {
      size_t y_pos = canvas.y + (y * gap);
      DrawLine(canvas.x, (int)y_pos, w, (int)y_pos, GRAY);
      for (size_t x = 0; x < CANVAS_RESOLUTION; ++x) {
        size_t x_pos = canvas.x + (x * gap);
        DrawLine((int)x_pos, canvas.y, (int)x_pos, (int)h, GRAY);
        Tile* t = &tiles.items[y * CANVAS_RESOLUTION + x];
        Rectangle r = { .x = x_pos, .y = y_pos, .width = gap, .height = gap};
        if (t->filled) DrawRectangleRec(r, WHITE);
        if (CheckCollisionPointRec(m, r)) {
          if (t->filled) {
            DrawRectangleLinesEx(r, 5, LIME);
          } else {
            DrawRectangleRec(r, GREEN);
          }
          if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            t->filled = !t->filled;
          }
        }
      }
    }

    size_t y = 100;
    if (DrawButton(10, y, "08", m)) {
      CANVAS_RESOLUTION = 8;
      InitTiles(&tiles, CANVAS_RESOLUTION);
    }
   
    y += 100; 
    if (DrawButton(10, y, "16", m)) {
      CANVAS_RESOLUTION = 16;
      InitTiles(&tiles, CANVAS_RESOLUTION);
    }
   
    y += 100; 
    if (DrawButton(10, y, "32", m)) {
      CANVAS_RESOLUTION = 32;
      InitTiles(&tiles, CANVAS_RESOLUTION);
    }
   
    y += 100; 
    if (DrawButton(10, y, "64", m)) {
      CANVAS_RESOLUTION = 64;
      InitTiles(&tiles, CANVAS_RESOLUTION);
    }

    EndDrawing();
  }

  CloseWindow();
}
