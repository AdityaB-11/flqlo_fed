/*
 * fliqlo - Fliqlo-style flip clock screensaver for Linux
 *
 * A flip clock screensaver inspired by Fliqlo, built with SDL2.
 * Displays time with large white numerals on a black background
 * with animated flip transitions.
 *
 * License: MIT
 */

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>
#include <unistd.h>
#include <signal.h>

/* Configuration */
#define DEFAULT_FONT_PATH "/usr/share/fonts/liberation-mono-fonts/LiberationMono-Bold.ttf"
#define FALLBACK_FONT_PATH "/usr/share/fonts/adwaita-mono-fonts/AdwaitaMono-Bold.ttf"
#define FLIP_DURATION_MS 300
#define DIGIT_GAP 8
#define COLON_WIDTH_RATIO 0.3
#define CARD_ASPECT_RATIO 0.65
#define CARD_COLOR_R 30
#define CARD_COLOR_G 30
#define CARD_COLOR_B 30
#define CARD_BORDER_R 50
#define CARD_BORDER_G 50
#define CARD_BORDER_B 50
#define DIVIDER_COLOR_R 20
#define DIVIDER_COLOR_G 20
#define DIVIDER_COLOR_B 20
#define TEXT_COLOR_R 255
#define TEXT_COLOR_G 255
#define TEXT_COLOR_B 255

typedef struct {
    int hour;
    int minute;
    int second;
} ClockTime;

typedef struct {
    int old_value;
    int new_value;
    Uint32 start_time;
    int flipping;
} DigitState;

typedef struct {
    SDL_Window *window;
    SDL_Renderer *renderer;
    TTF_Font *font;
    int font_size;
    char font_path[512];
    int screen_w;
    int screen_h;
    int fullscreen;
    int use_24h;
    int show_seconds;
    ClockTime current_time;
    DigitState digits[6];
    Uint32 last_update;
    int running;
} AppState;

static volatile int g_running = 1;

static void signal_handler(int sig) {
    (void)sig;
    g_running = 0;
}

static void find_font(char *path, size_t len) {
    const char *candidates[] = {
        DEFAULT_FONT_PATH,
        FALLBACK_FONT_PATH,
        "/usr/share/fonts/adwaita-mono-fonts/AdwaitaMono-Regular.ttf",
        "/usr/share/fonts/liberation-mono-fonts/LiberationMono-Regular.ttf",
        "/usr/share/fonts/google-droid-sans-fonts/DroidSans-Bold.ttf",
        "/usr/share/fonts/dejavu-sans-mono-fonts/DejaVuSansMono-Bold.ttf",
        "/usr/share/fonts/dejavu/DejaVuSansMono-Bold.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationMono-Bold.ttf",
        "/usr/share/fonts/TTF/DejaVuSansMono-Bold.ttf",
        NULL
    };

    for (int i = 0; candidates[i]; i++) {
        FILE *f = fopen(candidates[i], "r");
        if (f) {
            fclose(f);
            snprintf(path, len, "%s", candidates[i]);
            return;
        }
    }
    snprintf(path, len, "%s", DEFAULT_FONT_PATH);
}

static void get_time(ClockTime *t) {
    time_t now = time(NULL);
    struct tm *tm = localtime(&now);
    t->hour = tm->tm_hour;
    t->minute = tm->tm_min;
    t->second = tm->tm_sec;
}

static void draw_rounded_rect(SDL_Renderer *r, int x, int y, int w, int h, int radius, Uint8 cr, Uint8 cg, Uint8 cb, Uint8 a) {
    SDL_SetRenderDrawColor(r, cr, cg, cb, a);

    SDL_Rect rect = {x + radius, y, w - 2 * radius, h};
    SDL_RenderFillRect(r, &rect);

    rect = (SDL_Rect){x, y + radius, w, h - 2 * radius};
    SDL_RenderFillRect(r, &rect);

    SDL_RenderFillRect(r, &(SDL_Rect){x, y, radius, radius});
    SDL_SetRenderDrawColor(r, cr, cg, cb, a);
    SDL_RenderFillRect(r, &(SDL_Rect){x + w - radius, y, radius, radius});
    SDL_RenderFillRect(r, &(SDL_Rect){x, y + h - radius, radius, radius});
    SDL_RenderFillRect(r, &(SDL_Rect){x + w - radius, y + h - radius, radius, radius});
}

static void draw_card(SDL_Renderer *renderer, int x, int y, int w, int h) {
    int radius = 6;
    draw_rounded_rect(renderer, x, y, w, h, radius, CARD_COLOR_R, CARD_COLOR_G, CARD_COLOR_B, 255);

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 15);
    SDL_RenderFillRect(renderer, &(SDL_Rect){x + radius, y, w - 2 * radius, 2});
    SDL_RenderFillRect(renderer, &(SDL_Rect){x + radius, y + h - 2, w - 2 * radius, 2});

    draw_rounded_rect(renderer, x, y, w, h, radius, CARD_BORDER_R, CARD_BORDER_G, CARD_BORDER_B, 100);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

static void draw_text_centered(SDL_Renderer *renderer, TTF_Font *font, const char *text, int cx, int cy, int w, int h) {
    SDL_Color color = {TEXT_COLOR_R, TEXT_COLOR_G, TEXT_COLOR_B, 255};
    SDL_Surface *surface = TTF_RenderText_Blended(font, text, color);
    if (!surface) return;

    SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, surface);
    if (!texture) {
        SDL_FreeSurface(surface);
        return;
    }

    int tx = cx + (w - surface->w) / 2;
    int ty = cy + (h - surface->h) / 2;
    SDL_Rect dst = {tx, ty, surface->w, surface->h};
    SDL_RenderCopy(renderer, texture, NULL, &dst);

    SDL_DestroyTexture(texture);
    SDL_FreeSurface(surface);
}

static void draw_half_card(SDL_Renderer *renderer, int x, int y, int w, int h, int top_half) {
    int radius = 6;
    draw_rounded_rect(renderer, x, y, w, h, radius, CARD_COLOR_R, CARD_COLOR_G, CARD_COLOR_B, 255);

    SDL_SetRenderDrawColor(renderer, DIVIDER_COLOR_R, DIVIDER_COLOR_G, DIVIDER_COLOR_B, 255);
    if (top_half) {
        SDL_RenderFillRect(renderer, &(SDL_Rect){x, y + h - 2, w, 3});
    } else {
        SDL_RenderFillRect(renderer, &(SDL_Rect){x, y, w, 3});
    }

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    if (top_half) {
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 12);
        SDL_RenderFillRect(renderer, &(SDL_Rect){x + radius, y, w - 2 * radius, 2});
    } else {
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 20);
        SDL_RenderFillRect(renderer, &(SDL_Rect){x + radius, y, w - 2 * radius, 2});
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

static void render_flip_digit(SDL_Renderer *renderer, TTF_Font *font, const char *font_path,
                              int x, int y, int w, int h,
                              int old_val, int new_val, double progress) {
    char old_str[4], new_str[4];
    snprintf(old_str, sizeof(old_str), "%d", old_val);
    snprintf(new_str, sizeof(new_str), "%d", new_val);

    int half_h = h / 2;

    if (progress <= 0.0) {
        draw_card(renderer, x, y, w, h);
        draw_text_centered(renderer, font, old_str, x, y, w, h);
        return;
    }

    if (progress >= 1.0) {
        draw_card(renderer, x, y, w, h);
        draw_text_centered(renderer, font, new_str, x, y, w, h);
        return;
    }

    draw_card(renderer, x, y, w, h);

    /* Top half static: old value */
    SDL_RenderSetClipRect(renderer, &(SDL_Rect){x, y, w, half_h});
    draw_text_centered(renderer, font, old_str, x, y, w, h);
    SDL_RenderSetClipRect(renderer, NULL);

    /* Bottom half static: new value */
    SDL_RenderSetClipRect(renderer, &(SDL_Rect){x, y + half_h, w, half_h});
    draw_text_centered(renderer, font, new_str, x, y, w, h);
    SDL_RenderSetClipRect(renderer, NULL);

    double flip_angle = progress * M_PI;

    /* Flipping top half (old digit falling) */
    double scale_y = cos(flip_angle);
    if (scale_y > 0.01) {
        int panel_h = (int)(half_h * scale_y);
        if (panel_h > 4) {
            int panel_y = y + half_h - panel_h;
            SDL_RenderSetClipRect(renderer, &(SDL_Rect){x, y, w, half_h});
            draw_half_card(renderer, x, panel_y, w, panel_h, 1);

            if (panel_h > 12) {
                int scaled_size = (int)(TTF_FontHeight(font) * scale_y);
                if (scaled_size < 8) scaled_size = 8;
                TTF_Font *small_font = TTF_OpenFont(font_path, scaled_size);
                if (small_font) {
                    SDL_Color color = {TEXT_COLOR_R, TEXT_COLOR_G, TEXT_COLOR_B, 255};
                    SDL_Surface *surface = TTF_RenderText_Blended(small_font, old_str, color);
                    if (surface) {
                        SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, surface);
                        if (texture) {
                            int tx = x + (w - surface->w) / 2;
                            int ty = panel_y + (panel_h - surface->h) / 2;
                            SDL_Rect dst = {tx, ty, surface->w, surface->h};
                            SDL_RenderCopy(renderer, texture, NULL, &dst);
                            SDL_DestroyTexture(texture);
                        }
                        SDL_FreeSurface(surface);
                    }
                    TTF_CloseFont(small_font);
                }
            }
            SDL_RenderSetClipRect(renderer, NULL);
        }
    }

    /* Bottom half flipping up (new digit rising) */
    double sin_val = sin(flip_angle);
    if (sin_val > 0.01) {
        int panel_h = (int)(half_h * sin_val);
        if (panel_h > 4) {
            int panel_y = y + half_h;
            SDL_RenderSetClipRect(renderer, &(SDL_Rect){x, y + half_h, w, half_h});
            draw_half_card(renderer, x, panel_y, w, panel_h, 0);

            if (panel_h > 12) {
                int scaled_size = (int)(TTF_FontHeight(font) * sin_val);
                if (scaled_size < 8) scaled_size = 8;
                TTF_Font *small_font = TTF_OpenFont(font_path, scaled_size);
                if (small_font) {
                    SDL_Color color = {TEXT_COLOR_R, TEXT_COLOR_G, TEXT_COLOR_B, 255};
                    SDL_Surface *surface = TTF_RenderText_Blended(small_font, new_str, color);
                    if (surface) {
                        SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, surface);
                        if (texture) {
                            int tx = x + (w - surface->w) / 2;
                            int ty = panel_y + (panel_h - surface->h) / 2;
                            SDL_Rect dst = {tx, ty, surface->w, surface->h};
                            SDL_RenderCopy(renderer, texture, NULL, &dst);
                            SDL_DestroyTexture(texture);
                        }
                        SDL_FreeSurface(surface);
                    }
                    TTF_CloseFont(small_font);
                }
            }
            SDL_RenderSetClipRect(renderer, NULL);
        }
    }

    /* Shadow */
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, (Uint8)(80 * (1.0 - progress)));
    SDL_RenderFillRect(renderer, &(SDL_Rect){x + 2, y + half_h + 1, w - 4, (int)(4 * (1.0 - progress))});
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

static void init_digits(AppState *app) {
    for (int i = 0; i < 6; i++) {
        app->digits[i].old_value = -1;
        app->digits[i].new_value = -1;
        app->digits[i].start_time = 0;
        app->digits[i].flipping = 0;
    }
}

static void update_digits(AppState *app, ClockTime *new_time) {
    int vals[6];
    vals[0] = new_time->hour / 10;
    vals[1] = new_time->hour % 10;
    vals[2] = new_time->minute / 10;
    vals[3] = new_time->minute % 10;
    vals[4] = new_time->second / 10;
    vals[5] = new_time->second % 10;

    Uint32 now = SDL_GetTicks();

    for (int i = 0; i < 6; i++) {
        if (app->digits[i].new_value != vals[i]) {
            if (!app->digits[i].flipping) {
                app->digits[i].old_value = app->digits[i].new_value >= 0 ? app->digits[i].new_value : vals[i];
                app->digits[i].new_value = vals[i];
                app->digits[i].start_time = now;
                app->digits[i].flipping = 1;
            } else {
                double elapsed = (double)(now - app->digits[i].start_time);
                double progress = elapsed / (double)FLIP_DURATION_MS;
                if (progress >= 1.0) {
                    app->digits[i].old_value = app->digits[i].new_value;
                    app->digits[i].new_value = vals[i];
                    if (app->digits[i].old_value == vals[i]) {
                        app->digits[i].flipping = 0;
                    } else {
                        app->digits[i].start_time = now;
                    }
                }
            }
        } else {
            if (app->digits[i].flipping) {
                double elapsed = (double)(now - app->digits[i].start_time);
                double progress = elapsed / (double)FLIP_DURATION_MS;
                if (progress >= 1.0) {
                    app->digits[i].flipping = 0;
                    app->digits[i].old_value = app->digits[i].new_value;
                }
            }
        }
    }

    app->current_time = *new_time;
}

static void calculate_layout(AppState *app, int *card_w, int *card_h, int *total_w, int *total_h, int *start_x, int *start_y) {
    int digits = app->show_seconds ? 6 : 4;
    int colons = app->show_seconds ? 2 : 1;
    int gaps = (digits - 1) + colons;

    *card_h = (int)(app->screen_h * 0.55);
    if (*card_h > 400) *card_h = 400;
    if (*card_h < 80) *card_h = 80;
    *card_w = (int)(*card_h * CARD_ASPECT_RATIO);

    int colon_w = (int)(*card_w * COLON_WIDTH_RATIO);
    *total_w = digits * (*card_w) + colons * colon_w + gaps * DIGIT_GAP;
    *total_h = *card_h;

    *start_x = (app->screen_w - *total_w) / 2;
    *start_y = (app->screen_h - *total_h) / 2;
}

static void render(AppState *app) {
    SDL_SetRenderDrawColor(app->renderer, 0, 0, 0, 255);
    SDL_RenderClear(app->renderer);

    ClockTime t = app->current_time;
    if (!app->use_24h) {
        t.hour = t.hour % 12;
        if (t.hour == 0) t.hour = 12;
    }

    int card_w, card_h, total_w, total_h, start_x, start_y;
    calculate_layout(app, &card_w, &card_h, &total_w, &total_h, &start_x, &start_y);

    int colon_w = (int)(card_w * COLON_WIDTH_RATIO);

    int font_size = (int)(card_h * 0.75);
    if (font_size != app->font_size || !app->font) {
        if (app->font) TTF_CloseFont(app->font);
        app->font = TTF_OpenFont(app->font_path, font_size);
        app->font_size = font_size;
        if (!app->font) {
            fprintf(stderr, "Failed to open font at size %d\n", font_size);
            return;
        }
    }

    int vals[6];
    vals[0] = t.hour / 10;
    vals[1] = t.hour % 10;
    vals[2] = t.minute / 10;
    vals[3] = t.minute % 10;
    vals[4] = t.second / 10;
    vals[5] = t.second % 10;

    int x = start_x;
    int y = start_y;

    Uint32 now = SDL_GetTicks();

    int digit_idx = 0;
    int num_colons = app->show_seconds ? 2 : 1;

    for (int c = 0; c <= num_colons; c++) {
        int digits_per_group = 2;
        for (int d = 0; d < digits_per_group; d++) {
            int digit_val = vals[digit_idx];
            int is_flipping = app->digits[digit_idx].flipping;
            double progress = 0.0;
            if (is_flipping) {
                progress = (double)(now - app->digits[digit_idx].start_time) / (double)FLIP_DURATION_MS;
                if (progress > 1.0) progress = 1.0;
            }

            if (is_flipping && progress < 1.0) {
                render_flip_digit(app->renderer, app->font, app->font_path,
                                x, y, card_w, card_h,
                                app->digits[digit_idx].old_value,
                                app->digits[digit_idx].new_value,
                                progress);
            } else {
                char digit_str[4];
                snprintf(digit_str, sizeof(digit_str), "%d", digit_val);
                draw_card(app->renderer, x, y, card_w, card_h);
                draw_text_centered(app->renderer, app->font, digit_str, x, y, card_w, card_h);
            }

            x += card_w + DIGIT_GAP;
            digit_idx++;
        }

        if (c < num_colons) {
            int dot_size = (int)(card_h * 0.08);
            int dot_gap = (int)(card_h * 0.12);
            int cx = x + colon_w / 2;
            int cy = y + card_h / 2;

            SDL_SetRenderDrawColor(app->renderer, TEXT_COLOR_R, TEXT_COLOR_G, TEXT_COLOR_B, 255);
            SDL_RenderFillRect(app->renderer, &(SDL_Rect){cx - dot_size / 2, cy - dot_gap - dot_size / 2, dot_size, dot_size});
            SDL_RenderFillRect(app->renderer, &(SDL_Rect){cx - dot_size / 2, cy + dot_gap - dot_size / 2, dot_size, dot_size});

            x += colon_w + DIGIT_GAP;
        }
    }

    if (!app->use_24h) {
        const char *period = app->current_time.hour >= 12 ? "PM" : "AM";
        int indicator_size = (int)(card_h * 0.10);
        if (indicator_size < 14) indicator_size = 14;

        TTF_Font *small_font = TTF_OpenFont(app->font_path, indicator_size);
        if (small_font) {
            SDL_Color color = {TEXT_COLOR_R, TEXT_COLOR_G, TEXT_COLOR_B, 180};
            SDL_Surface *surface = TTF_RenderText_Blended(small_font, period, color);
            if (surface) {
                SDL_Texture *texture = SDL_CreateTextureFromSurface(app->renderer, surface);
                if (texture) {
                    int tx = start_x + total_w + (int)(card_w * 0.15);
                    int ty = y + card_h - surface->h - (int)(card_h * 0.05);
                    SDL_Rect dst = {tx, ty, surface->w, surface->h};
                    SDL_RenderCopy(app->renderer, texture, NULL, &dst);
                    SDL_DestroyTexture(texture);
                }
                SDL_FreeSurface(surface);
            }
            TTF_CloseFont(small_font);
        }
    }

    SDL_RenderPresent(app->renderer);
}

static void print_usage(const char *prog) {
    printf("Usage: %s [options]\n", prog);
    printf("\nA Fliqlo-style flip clock screensaver for Linux.\n\n");
    printf("Options:\n");
    printf("  -f, --fullscreen      Run in fullscreen mode\n");
    printf("  -w, --windowed        Run in windowed mode (default)\n");
    printf("  -24, --24hour         Use 24-hour format (default)\n");
    printf("  -12, --12hour         Use 12-hour format\n");
    printf("  -s, --seconds         Show seconds\n");
    printf("  -S, --no-seconds      Hide seconds (default)\n");
    printf("  -r, --root            Draw on root window (for xscreensaver)\n");
    printf("  -root                 Same as --root\n");
    printf("  -n, --no-saver        Disable screensaver blanking\n");
    printf("  -h, --help            Show this help\n");
    printf("\nKeyboard shortcuts (interactive mode):\n");
    printf("  F                     Toggle fullscreen\n");
    printf("  2                     Toggle 12/24 hour format\n");
    printf("  S                     Toggle seconds display\n");
    printf("  Q / ESC               Quit\n");
    printf("\nXscreensaver integration:\n");
    printf("  Add to ~/.xscreensaver under 'programs:' section:\n");
    printf("    fliqlo -root \\\\\n");
    printf("\nDirect usage:\n");
    printf("  fliqlo                 Windowed mode, 24h, no seconds\n");
    printf("  fliqlo -f              Fullscreen mode\n");
    printf("  fliqlo -f -12 -s       Fullscreen, 12h, with seconds\n");
}

int main(int argc, char *argv[]) {
    AppState app = {0};
    app.use_24h = 1;
    app.running = 1;
    int draw_on_root = 0;
    int disable_saver = 0;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-f") == 0 || strcmp(argv[i], "--fullscreen") == 0) {
            app.fullscreen = 1;
        } else if (strcmp(argv[i], "-w") == 0 || strcmp(argv[i], "--windowed") == 0) {
            app.fullscreen = 0;
        } else if (strcmp(argv[i], "-24") == 0 || strcmp(argv[i], "--24hour") == 0) {
            app.use_24h = 1;
        } else if (strcmp(argv[i], "-12") == 0 || strcmp(argv[i], "--12hour") == 0) {
            app.use_24h = 0;
        } else if (strcmp(argv[i], "-s") == 0 || strcmp(argv[i], "--seconds") == 0) {
            app.show_seconds = 1;
        } else if (strcmp(argv[i], "-S") == 0 || strcmp(argv[i], "--no-seconds") == 0) {
            app.show_seconds = 0;
        } else if (strcmp(argv[i], "-r") == 0 || strcmp(argv[i], "--root") == 0 || strcmp(argv[i], "-root") == 0) {
            draw_on_root = 1;
        } else if (strcmp(argv[i], "-n") == 0 || strcmp(argv[i], "--no-saver") == 0) {
            disable_saver = 1;
        } else if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            print_usage(argv[0]);
            return 0;
        }
    }

    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    if (TTF_Init() < 0) {
        fprintf(stderr, "TTF_Init failed: %s\n", TTF_GetError());
        SDL_Quit();
        return 1;
    }

    find_font(app.font_path, sizeof(app.font_path));

    Uint32 flags = SDL_WINDOW_SHOWN;
    if (app.fullscreen) {
        flags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
    }
    if (draw_on_root) {
        flags = SDL_WINDOW_SHOWN | SDL_WINDOW_BORDERLESS;
    }

    app.screen_w = 1280;
    app.screen_h = 720;

    app.window = SDL_CreateWindow(
        "Fliqlo",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        app.screen_w, app.screen_h,
        flags
    );

    if (!app.window) {
        fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        TTF_Quit();
        SDL_Quit();
        return 1;
    }

    if (app.fullscreen) {
        SDL_GetWindowSize(app.window, &app.screen_w, &app.screen_h);
    }

    app.renderer = SDL_CreateRenderer(app.window, -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!app.renderer) {
        app.renderer = SDL_CreateRenderer(app.window, -1, SDL_RENDERER_SOFTWARE);
    }
    if (!app.renderer) {
        fprintf(stderr, "SDL_CreateRenderer failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(app.window);
        TTF_Quit();
        SDL_Quit();
        return 1;
    }

    SDL_SetRenderDrawBlendMode(app.renderer, SDL_BLENDMODE_BLEND);

    if (disable_saver) {
        SDL_DisableScreenSaver();
    }

    app.font_size = 0;
    app.font = NULL;

    init_digits(&app);

    get_time(&app.current_time);
    update_digits(&app, &app.current_time);

    app.last_update = SDL_GetTicks();

    while (app.running && g_running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            switch (event.type) {
                case SDL_QUIT:
                    app.running = 0;
                    break;
                case SDL_KEYDOWN:
                    if (event.key.keysym.sym == SDLK_ESCAPE ||
                        event.key.keysym.sym == SDLK_q) {
                        app.running = 0;
                    } else if (event.key.keysym.sym == SDLK_f) {
                        app.fullscreen = !app.fullscreen;
                        if (app.fullscreen) {
                            SDL_SetWindowFullscreen(app.window, SDL_WINDOW_FULLSCREEN_DESKTOP);
                        } else {
                            SDL_SetWindowFullscreen(app.window, 0);
                        }
                        SDL_GetWindowSize(app.window, &app.screen_w, &app.screen_h);
                        app.font_size = 0;
                    } else if (event.key.keysym.sym == SDLK_2) {
                        app.use_24h = !app.use_24h;
                    } else if (event.key.keysym.sym == SDLK_s) {
                        app.show_seconds = !app.show_seconds;
                    }
                    break;
            }
        }

        Uint32 now = SDL_GetTicks();
        if (now - app.last_update >= 100) {
            get_time(&app.current_time);
            update_digits(&app, &app.current_time);
            app.last_update = now;
        }

        render(&app);
        SDL_Delay(16);
    }

    if (app.font) TTF_CloseFont(app.font);
    SDL_DestroyRenderer(app.renderer);
    SDL_DestroyWindow(app.window);
    TTF_Quit();
    SDL_Quit();

    return 0;
}
