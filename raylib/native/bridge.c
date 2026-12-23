#include "raylib.h"
#include "rlgl.h"
#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define MAX_TEXTURES 16
#define MAX_SOUNDS 32
#define SOUND_VOICES 6

typedef struct {
    float x;
    float y;
    float w;
    float h;
    float rot;
    uint16_t cell;
    uint8_t r;
    uint8_t g;
    uint8_t b;
    uint8_t a;
    uint8_t flip_x;
    uint8_t pad;
} HsSpriteCmd;

typedef struct {
    float x;
    float y;
    float radius;
    float inner_radius;
    uint8_t r;
    uint8_t g;
    uint8_t b;
    uint8_t a;
} HsRingCmd;

typedef struct {
    float x1;
    float y1;
    float x2;
    float y2;
    float thick;
    uint8_t r;
    uint8_t g;
    uint8_t b;
    uint8_t a;
} HsBeamCmd;

static Texture2D g_textures[MAX_TEXTURES];
static bool g_tex_used[MAX_TEXTURES];

static Sound g_sounds[MAX_SOUNDS];
static Sound g_aliases[MAX_SOUNDS][SOUND_VOICES];
static int g_alias_cursor[MAX_SOUNDS];
static bool g_sound_used[MAX_SOUNDS];
static bool g_audio_ready = false;

void hs_init_window(int width, int height, const char *title) {
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
    InitWindow(width, height, title ? title : "HECKSWARM");
    SetExitKey(0);
}

void hs_close_window(void) {
    for (int i = 0; i < MAX_TEXTURES; i++) {
        if (g_tex_used[i]) {
            UnloadTexture(g_textures[i]);
            g_tex_used[i] = false;
        }
    }
    CloseWindow();
}

bool hs_window_should_close(void) {
    return WindowShouldClose();
}

void hs_set_target_fps(int fps) {
    SetTargetFPS(fps);
}

float hs_get_frame_time(void) {
    float dt = GetFrameTime();
    if (dt <= 0.0f) return 1.0f / 60.0f;
    if (dt > 0.05f) return 0.05f;
    return dt;
}

int hs_get_fps(void) {
    return GetFPS();
}

int hs_get_screen_width(void) {
    return GetScreenWidth();
}

int hs_get_screen_height(void) {
    return GetScreenHeight();
}

void hs_begin_drawing(void) {
    BeginDrawing();
}

void hs_end_drawing(void) {
    EndDrawing();
}

void hs_clear_background(uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    Color c = { r, g, b, a };
    ClearBackground(c);
}

void hs_begin_camera2d(float off_x, float off_y, float tgt_x, float tgt_y, float rot, float zoom) {
    Camera2D cam;
    cam.offset.x = off_x;
    cam.offset.y = off_y;
    cam.target.x = tgt_x;
    cam.target.y = tgt_y;
    cam.rotation = rot;
    cam.zoom = zoom;
    BeginMode2D(cam);
}

void hs_end_camera2d(void) {
    EndMode2D();
}

void hs_begin_additive(void) {
    BeginBlendMode(BLEND_ADDITIVE);
}

void hs_end_blend(void) {
    EndBlendMode();
}

uint32_t hs_upload_rgba_texture(const uint8_t *pixels, size_t byte_len, int w, int h) {
    if (!pixels || w <= 0 || h <= 0) return 0;
    size_t need = (size_t)w * (size_t)h * 4;
    if (byte_len < need) return 0;
    int slot = -1;
    for (int i = 1; i < MAX_TEXTURES; i++) {
        if (!g_tex_used[i]) {
            slot = i;
            break;
        }
    }
    if (slot < 0) return 0;

    Image img;
    img.data = (void *)pixels;
    img.width = w;
    img.height = h;
    img.mipmaps = 1;
    img.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;

    Texture2D tex = LoadTextureFromImage(img);
    SetTextureFilter(tex, TEXTURE_FILTER_POINT);
    SetTextureWrap(tex, TEXTURE_WRAP_CLAMP);
    g_textures[slot] = tex;
    g_tex_used[slot] = true;
    return (uint32_t)slot;
}

void hs_unload_texture(uint32_t handle) {
    if (handle > 0 && handle < MAX_TEXTURES && g_tex_used[handle]) {
        UnloadTexture(g_textures[handle]);
        g_tex_used[handle] = false;
    }
}

void hs_draw_sprites_batch(
    uint32_t tex_handle,
    int grid_cols,
    int grid_rows,
    const HsSpriteCmd *cmds,
    size_t count
) {
    if (!cmds || count == 0) return;
    if (tex_handle == 0 || tex_handle >= MAX_TEXTURES || !g_tex_used[tex_handle]) return;
    if (grid_cols <= 0 || grid_rows <= 0) return;

    Texture2D tex = g_textures[tex_handle];
    float inv_cols = 1.0f / (float)grid_cols;
    float inv_rows = 1.0f / (float)grid_rows;
    float pad_u = 0.0005f;
    float pad_v = 0.0005f;

    // Emit in chunks of 1024 quads to stay well inside rlgl's vertex buffer without stalls
    const size_t CHUNK = 1024;
    for (size_t start = 0; start < count; start += CHUNK) {
        size_t end = start + CHUNK;
        if (end > count) end = count;

        rlCheckRenderBatchLimit((int)((end - start) * 4));
        rlSetTexture(tex.id);
        rlBegin(RL_QUADS);

        for (size_t i = start; i < end; i++) {
            const HsSpriteCmd *s = &cmds[i];
            int col = (int)(s->cell % (uint16_t)grid_cols);
            int row = (int)(s->cell / (uint16_t)grid_cols);

            float u0 = (float)col * inv_cols + pad_u;
            float u1 = (float)(col + 1) * inv_cols - pad_u;
            float v0 = (float)row * inv_rows + pad_v;
            float v1 = (float)(row + 1) * inv_rows - pad_v;

            if (s->flip_x) {
                float tmp = u0;
                u0 = u1;
                u1 = tmp;
            }

            float hw = s->w * 0.5f;
            float hh = s->h * 0.5f;
            float cx = s->x;
            float cy = s->y;

            rlColor4ub(s->r, s->g, s->b, s->a);

            if (s->rot == 0.0f) {
                float x0 = cx - hw;
                float y0 = cy - hh;
                float x1 = cx + hw;
                float y1 = cy + hh;

                rlTexCoord2f(u0, v0); rlVertex2f(x0, y0);
                rlTexCoord2f(u0, v1); rlVertex2f(x0, y1);
                rlTexCoord2f(u1, v1); rlVertex2f(x1, y1);
                rlTexCoord2f(u1, v0); rlVertex2f(x1, y0);
            } else {
                float cs = cosf(s->rot);
                float sn = sinf(s->rot);
                float dx_w = hw * cs;
                float dy_w = hw * sn;
                float dx_h = -hh * sn;
                float dy_h = hh * cs;

                rlTexCoord2f(u0, v0); rlVertex2f(cx - dx_w - dx_h, cy - dy_w - dy_h);
                rlTexCoord2f(u0, v1); rlVertex2f(cx - dx_w + dx_h, cy - dy_w + dy_h);
                rlTexCoord2f(u1, v1); rlVertex2f(cx + dx_w + dx_h, cy + dy_w + dy_h);
                rlTexCoord2f(u1, v0); rlVertex2f(cx + dx_w - dx_h, cy + dy_w - dy_h);
            }
        }

        rlEnd();
    }
    rlSetTexture(0);
}

void hs_draw_rings_batch(const HsRingCmd *cmds, size_t count) {
    if (!cmds || count == 0) return;
    for (size_t i = 0; i < count; i++) {
        const HsRingCmd *rc = &cmds[i];
        Vector2 center = { rc->x, rc->y };
        Color col = { rc->r, rc->g, rc->b, rc->a };
        if (rc->inner_radius <= 0.5f) {
            DrawCircleV(center, rc->radius, col);
        } else {
            DrawRing(center, rc->inner_radius, rc->radius, 0.0f, 360.0f, 24, col);
        }
    }
}

void hs_draw_beams_batch(const HsBeamCmd *cmds, size_t count) {
    if (!cmds || count == 0) return;
    for (size_t i = 0; i < count; i++) {
        const HsBeamCmd *b = &cmds[i];
        Vector2 p1 = { b->x1, b->y1 };
        Vector2 p2 = { b->x2, b->y2 };
        Color col = { b->r, b->g, b->b, b->a };
        DrawLineEx(p1, p2, b->thick, col);
    }
}

void hs_draw_rect(int x, int y, int w, int h, uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    Color c = { r, g, b, a };
    DrawRectangle(x, y, w, h, c);
}

void hs_draw_rect_lines(int x, int y, int w, int h, int thick, uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    Rectangle rec = { (float)x, (float)y, (float)w, (float)h };
    Color c = { r, g, b, a };
    DrawRectangleLinesEx(rec, (float)thick, c);
}

void hs_draw_text(const char *text, int x, int y, int size, uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    if (!text) return;
    Color c = { r, g, b, a };
    DrawText(text, x, y, size, c);
}

int hs_measure_text(const char *text, int size) {
    if (!text) return 0;
    return MeasureText(text, size);
}

bool hs_is_key_down(int key) {
    return IsKeyDown(key);
}

bool hs_is_key_pressed(int key) {
    return IsKeyPressed(key);
}

bool hs_is_mouse_down(int btn) {
    return IsMouseButtonDown(btn);
}

bool hs_is_mouse_pressed(int btn) {
    return IsMouseButtonPressed(btn);
}

float hs_get_mouse_x(void) {
    return (float)GetMouseX();
}

float hs_get_mouse_y(void) {
    return (float)GetMouseY();
}

float hs_get_mouse_wheel(void) {
    return GetMouseWheelMove();
}

void hs_init_audio(void) {
    if (!g_audio_ready) {
        InitAudioDevice();
        g_audio_ready = IsAudioDeviceReady();
    }
}

void hs_unload_all_sounds(void) {
    if (!g_audio_ready) return;
    for (int i = 1; i < MAX_SOUNDS; i++) {
        if (g_sound_used[i]) {
            for (int v = 0; v < SOUND_VOICES; v++) {
                UnloadSoundAlias(g_aliases[i][v]);
            }
            UnloadSound(g_sounds[i]);
            g_sound_used[i] = false;
        }
    }
}

void hs_close_audio(void) {
    if (g_audio_ready) {
        hs_unload_all_sounds();
        CloseAudioDevice();
        g_audio_ready = false;
    }
}

uint32_t hs_load_sound_pcm(const int16_t *samples, size_t sample_count, int sample_rate) {
    if (!g_audio_ready || !samples || sample_count == 0 || sample_rate <= 0) return 0;
    int slot = -1;
    for (int i = 1; i < MAX_SOUNDS; i++) {
        if (!g_sound_used[i]) {
            slot = i;
            break;
        }
    }
    if (slot < 0) return 0;

    size_t bytes = sample_count * sizeof(int16_t);
    void *copy = malloc(bytes);
    if (!copy) return 0;
    memcpy(copy, samples, bytes);

    Wave wave;
    wave.frameCount = (unsigned int)sample_count;
    wave.sampleRate = (unsigned int)sample_rate;
    wave.sampleSize = 16;
    wave.channels = 1;
    wave.data = copy;

    g_sounds[slot] = LoadSoundFromWave(wave);
    free(copy);

    for (int v = 0; v < SOUND_VOICES; v++) {
        g_aliases[slot][v] = LoadSoundAlias(g_sounds[slot]);
    }
    g_alias_cursor[slot] = 0;
    g_sound_used[slot] = true;
    return (uint32_t)slot;
}

void hs_play_sound(uint32_t handle, float volume, float pitch) {
    if (!g_audio_ready || handle == 0 || handle >= MAX_SOUNDS || !g_sound_used[handle]) return;
    int voice = g_alias_cursor[handle];
    g_alias_cursor[handle] = (voice + 1) % SOUND_VOICES;
    Sound s = g_aliases[handle][voice];
    SetSoundVolume(s, volume);
    SetSoundPitch(s, pitch);
    PlaySound(s);
}
