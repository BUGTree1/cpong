#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_stdinc.h>

#define UNUSED(v) (void)(v)
#define HEX_TO_RGB(c) ((SDL_Color){ \
    (c >> 8 * 3) & 0xFF,            \
    (c >> 8 * 2) & 0xFF,            \
    (c >> 8 * 1) & 0xFF,            \
    (c >> 8 * 0) & 0xFF             \
})

// SPEEDs are in absolute screen sizes per second
// FONT_SIZE is the default font height in absolute screen size
// FONT_SPACING is the multiplier for font width that gets the next character position

#define FPS_AVG_COUNT          1000
#define BALL_SIZE              0.06f
#define BALL_SPEED             0.75f
#define BALL_SERVE_VEL         0.90f
#define DEFLECT_STRENGTH       1.2f
#define PADDLE_PADDING         0.04f
#define PADDLE_WIDTH           0.04f
#define PADDLE_LENGTH          0.25f
#define PADDLE_SPEED           0.6f
#define NET_RESOLUTION         8
#define NET_WIDTH              0.01f
#define SCORE_PADDING          0.04f
#define SCORE_DURATION         0.4f
#define SCORE_FLICKER_SPEED    7.0f
#define SCORE_FLICKER_STRENGTH 80.0f
#define BG_HSV                 ((Vector3f){250.0f, 1.0f, 0.1f})
#define FG_HSV                 ((Vector3f){200.0f, 1.0f, 0.8f})
#define FONT_WIDTH             3
#define FONT_HEIGHT            5
#define FONT_ASPECT            ((float)FONT_WIDTH / (float)FONT_HEIGHT)
#define FONT_SPACING           (1.0f + 1.0f / (float)FONT_WIDTH)
#define FONT_SIZE              0.08f

#define WHITE 0xFF,0xFF,0xFF,0xFF
#define BLACK 0x00,0x00,0x00,0xFF

typedef struct {
    float x;
    float y;
} Vector2f;

typedef struct {
    size_t x;
    size_t y;
} Vector2s;

typedef struct {
    float x;
    float y;
    float z;
} Vector3f;

typedef struct {
    SDL_Window*   window;
    SDL_Renderer* renderer;

    Vector2s window_size;

    Vector2f ball_pos;
    Vector2f ball_vel;

    float left_paddle_pos;
    float right_paddle_pos;

    size_t score_left;
    size_t score_right;

    float dt;

    SDL_FRect tmp_rect;
} Game_State;

// RGBA8888
static uint8_t font[FONT_WIDTH * FONT_HEIGHT * 4 * 10] = {
    // 0
    WHITE, WHITE, WHITE,
    WHITE, BLACK, WHITE,
    WHITE, BLACK, WHITE,
    WHITE, BLACK, WHITE,
    WHITE, WHITE, WHITE,
    // 1
    BLACK, BLACK, WHITE,
    BLACK, WHITE, WHITE,
    BLACK, BLACK, WHITE,
    BLACK, BLACK, WHITE,
    BLACK, BLACK, WHITE,
    // 2
    WHITE, WHITE, WHITE,
    BLACK, BLACK, WHITE,
    WHITE, WHITE, WHITE,
    WHITE, BLACK, BLACK,
    WHITE, WHITE, WHITE,
    // 3
    WHITE, WHITE, WHITE,
    BLACK, BLACK, WHITE,
    WHITE, WHITE, WHITE,
    BLACK, BLACK, WHITE,
    WHITE, WHITE, WHITE,
    // 4
    WHITE, BLACK, WHITE,
    WHITE, BLACK, WHITE,
    WHITE, WHITE, WHITE,
    BLACK, BLACK, WHITE,
    BLACK, BLACK, WHITE,
    // 5
    WHITE, WHITE, WHITE,
    WHITE, BLACK, BLACK,
    WHITE, WHITE, WHITE,
    BLACK, BLACK, WHITE,
    WHITE, WHITE, WHITE,
    // 6
    WHITE, WHITE, WHITE,
    WHITE, BLACK, BLACK,
    WHITE, WHITE, WHITE,
    WHITE, BLACK, WHITE,
    WHITE, WHITE, WHITE,
    // 7
    WHITE, WHITE, WHITE,
    BLACK, BLACK, WHITE,
    BLACK, WHITE, BLACK,
    BLACK, WHITE, BLACK,
    BLACK, WHITE, BLACK,
    // 8
    WHITE, WHITE, WHITE,
    WHITE, BLACK, WHITE,
    WHITE, WHITE, WHITE,
    WHITE, BLACK, WHITE,
    WHITE, WHITE, WHITE,
    // 9
    WHITE, WHITE, WHITE,
    WHITE, BLACK, WHITE,
    WHITE, WHITE, WHITE,
    BLACK, BLACK, WHITE,
    WHITE, WHITE, WHITE
};

double min(double a, double b) {
    return a < b ? a : b;
}
float minf(float a, float b) {
    return a < b ? a : b;
}
int mini(int a, int b) {
    return a < b ? a : b;
}
double max(double a, double b) {
    return a > b ? a : b;
}
float maxf(float a, float b) {
    return a > b ? a : b;
}
int maxi(int a, int b) {
    return a > b ? a : b;
}
double clamp(double v, double a, double b) {
    return minf(maxf(v, a), b);
}
float clampf(float v, float a, float b) {
    return minf(maxf(v, a), b);
}
int clampi(int v, int a, int b) {
    return minf(maxf(v, a), b);
}

Vector2f v2f_add(Vector2f a, Vector2f b) {
    return (Vector2f){a.x + b.x, a.y + b.y};
}
Vector2f v2f_sub(Vector2f a, Vector2f b) {
    return (Vector2f){a.x - b.x, a.y - b.y};
}
Vector2f v2f_mul(Vector2f a, Vector2f b) {
    return (Vector2f){a.x * b.x, a.y * b.y};
}
Vector2f v2f_div(Vector2f a, Vector2f b) {
    return (Vector2f){a.x / b.x, a.y / b.y};
}
void v2fpnp_add(Vector2f* a, Vector2f b) {
    a->x = a->x + b.x; a->y = a->y + b.y;
}
void v2fpnp_sub(Vector2f* a, Vector2f b) {
    a->x = a->x - b.x; a->y = a->y - b.y;
}
void v2fpnp_mul(Vector2f* a, Vector2f b) {
    a->x = a->x * b.x; a->y = a->y * b.y;
}
void v2fpnp_div(Vector2f* a, Vector2f b) {
    a->x = a->x / b.x; a->y = a->y / b.y;
}
void v2fp_add(Vector2f* a, Vector2f* b) {
    a->x = a->x + b->x; a->y = a->y + b->y;
}
void v2fp_sub(Vector2f* a, Vector2f* b) {
    a->x = a->x - b->x; a->y = a->y - b->y;
}
void v2fp_mul(Vector2f* a, Vector2f* b) {
    a->x = a->x * b->x; a->y = a->y * b->y;
}
void v2fp_div(Vector2f* a, Vector2f* b) {
    a->x = a->x / b->x; a->y = a->y / b->y;
}

Vector3f v3f_add(Vector3f a, Vector3f b) {
    return (Vector3f){a.x + b.x, a.y + b.y, a.z + b.z};
}
Vector3f v3f_sub(Vector3f a, Vector3f b) {
    return (Vector3f){a.x - b.x, a.y - b.y, a.z - b.z};
}
Vector3f v3f_mul(Vector3f a, Vector3f b) {
    return (Vector3f){a.x * b.x, a.y * b.y, a.z * b.z};
}
Vector3f v3f_div(Vector3f a, Vector3f b) {
    return (Vector3f){a.x / b.x, a.y / b.y, a.z / b.z};
}
void v3fpnp_add(Vector3f* a, Vector3f b) {
    a->x = a->x + b.x; a->y = a->y + b.y; a->z = a->z + b.z;
}
void v3fpnp_sub(Vector3f* a, Vector3f b) {
    a->x = a->x - b.x; a->y = a->y - b.y; a->z = a->z - b.z;
}
void v3fpnp_mul(Vector3f* a, Vector3f b) {
    a->x = a->x * b.x; a->y = a->y * b.y; a->z = a->z * b.z;
}
void v3fpnp_div(Vector3f* a, Vector3f b) {
    a->x = a->x / b.x; a->y = a->y / b.y; a->z = a->z / b.z;
}
void v3fp_add(Vector3f* a, Vector3f* b) {
    a->x = a->x + b->x; a->y = a->y + b->y; a->z = a->z + b->z;
}
void v3fp_sub(Vector3f* a, Vector3f* b) {
    a->x = a->x - b->x; a->y = a->y - b->y; a->z = a->z - b->z;
}
void v3fp_mul(Vector3f* a, Vector3f* b) {
    a->x = a->x * b->x; a->y = a->y * b->y; a->z = a->z * b->z;
}
void v3fp_div(Vector3f* a, Vector3f* b) {
    a->x = a->x / b->x; a->y = a->y / b->y; a->z = a->z / b->z;
}

size_t num_digits(size_t number) {
    if(number == 0) return 1;
    size_t i = 0;
    while(number > 0) {
        number /= 10;
        i++;
    }
    return i;
}

void hsv_to_rgb(Vector3f* hsv, float alpha, SDL_Color* color)
{
    // Red channel
    float k = fmodf((5.0f + hsv->x/60.0f), 6);
    float t = 4.0f - k;
    k = (t < k)? t : k;
    k = (k < 1)? k : 1;
    k = (k > 0)? k : 0;
    color->r = (unsigned char)((hsv->z - hsv->z*hsv->y*k)*255.0f + 0.5f);

    // Green channel
    k = fmodf((3.0f + hsv->x/60.0f), 6);
    t = 4.0f - k;
    k = (t < k)? t : k;
    k = (k < 1)? k : 1;
    k = (k > 0)? k : 0;
    color->g = (unsigned char)((hsv->z - hsv->z*hsv->y*k)*255.0f + 0.5f);

    // Blue channel
    k = fmodf((1.0f + hsv->x/60.0f), 6);
    t = 4.0f - k;
    k = (t < k)? t : k;
    k = (k < 1)? k : 1;
    k = (k > 0)? k : 0;
    color->b = (unsigned char)((hsv->z - hsv->z*hsv->y*k)*255.0f + 0.5f);

    color->a = (unsigned char)(alpha * 255.0f);
}

void error(const char* msg) {
    fprintf(stdout, "%s\n", msg);
    exit(1);
}

void error_sdl(const char* msg) {
    fprintf(stdout, "%s\nSDL_Error: %s\n", msg, SDL_GetError());
    exit(1);
}

bool rect_line_collides(float rx, float ry, float rw, float rh, float lx, float ly, float llen) {
    return rx < lx && rx + rw > lx && ry + rh > ly && ry < ly + llen;
}

void draw_norm_rect(Game_State* state, SDL_Color* c, float x, float y, float w, float h) {
    state->tmp_rect.x = x * state->window_size.x;
    state->tmp_rect.y = y * state->window_size.y;
    state->tmp_rect.w = w * state->window_size.x;
    state->tmp_rect.h = h * state->window_size.y;
    SDL_SetRenderDrawColor(state->renderer, c->r, c->g, c->b, c->a);
    SDL_RenderFillRect(state->renderer, &state->tmp_rect);
}

void draw_net(Game_State* state, SDL_Color* c) {
    for(size_t i = 0; i < NET_RESOLUTION; i++) {
        draw_norm_rect(state, c, 0.5f - (NET_WIDTH / 2.0f), (1.0f / (NET_RESOLUTION * 2)) * i * 2, NET_WIDTH, 1.0f / (NET_RESOLUTION * 2));
    }
}

void draw_texture_norm_color(Game_State* state, SDL_Texture* texture, SDL_Color* c, float x, float y, float w, float h) {
    state->tmp_rect.x = x * state->window_size.x;
    state->tmp_rect.y = y * state->window_size.y;
    state->tmp_rect.w = w * state->window_size.x;
    state->tmp_rect.h = h * state->window_size.y;
    SDL_SetTextureColorMod(texture, c->r, c->g, c->b);
    SDL_SetTextureAlphaMod(texture, c->a);
    SDL_RenderTexture(state->renderer, texture, NULL, &state->tmp_rect);
}

float draw_number_width(SDL_Texture** font_textures, float h, size_t number) {
    size_t number_len = num_digits(number);
    float tex_w = 0;
    float tex_h = 0;
    SDL_GetTextureSize(font_textures[0], &tex_w, &tex_h);
    return number_len * (FONT_ASPECT * h) + (number_len - 1) * ((FONT_SPACING - 1.0f) * FONT_ASPECT * h);
}

void draw_number(Game_State* state, SDL_Texture** font_textures, SDL_Color* color, float x, float y, float h, size_t number) {
    size_t number_len = num_digits(number) - 1;
    size_t i = 0;
    if(number == 0) {
        draw_texture_norm_color(state, font_textures[0], color, x, y, FONT_ASPECT * h, h);
    }
    while(number > 0) {
        draw_texture_norm_color(state, font_textures[number % 10], color, x + (number_len - i) * (FONT_SPACING * FONT_ASPECT * h), y, FONT_ASPECT * h, h);
        number /= 10;
        i++;
    }
}

int main(int argc, char** argv) {
    UNUSED(argc);UNUSED(argv);

    Game_State* state = malloc(sizeof(Game_State));
    memset(state, 0, sizeof(Game_State));

    state->window_size.x = 800;
    state->window_size.y = 600;

    if(!SDL_Init(SDL_INIT_VIDEO)) error_sdl("Could not initialize SDL3!");

    state->window = SDL_CreateWindow("Ping Poggers", state->window_size.x, state->window_size.y, SDL_WINDOW_RESIZABLE);
    if(!state->window) error_sdl("Could not create the window!");
        
    state->renderer = SDL_CreateRenderer(state->window, NULL);
    if(!state->renderer) error_sdl("Could not create the renderer!");

    printf("Renderer: %s\n", SDL_GetRendererName(state->renderer));

    SDL_Texture* font_textures[10];

    for(size_t i = 0; i < 10; i++) {
        SDL_Surface* surface = SDL_CreateSurfaceFrom(FONT_WIDTH, FONT_HEIGHT, SDL_PIXELFORMAT_RGBA8888, &font[FONT_WIDTH * FONT_HEIGHT * 4 * i], FONT_WIDTH * 4);
        if(!surface) error_sdl("Could not create the surface!");
        SDL_Texture* texture = SDL_CreateTextureFromSurface(state->renderer, surface);
        if(!texture) error_sdl("Could not create the texture!");
        SDL_DestroySurface(surface);

        SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
        font_textures[i] = texture;
    }

    //SDL_Color bg_color = HEX_TO_RGB(0x151020FF); // TODO: Flicker on score
    //SDL_Color fg_color = HEX_TO_RGB(0x4422CCFF); // TODO: Flicker on score
    SDL_Color bg_color;
    SDL_Color fg_color;
    Vector3f bg_color_hsv = BG_HSV;
    Vector3f fg_color_hsv = FG_HSV;

    //state->ball_pos.x = PADDLE_PADDING - (BALL_SIZE / 4.0f);
    state->ball_pos.x = 0.5f - (BALL_SIZE / 2.0f);
    state->ball_pos.y = 0.5f - (BALL_SIZE / 2.0f);
    state->ball_vel.x = BALL_SERVE_VEL;
    state->ball_vel.y = BALL_SERVE_VEL;

    state->left_paddle_pos  = 0.5f - (PADDLE_LENGTH / 2.0f);
    state->right_paddle_pos = 0.5f - (PADDLE_LENGTH / 2.0f);

    bool left_paddle_down_key_state  = false;
    bool left_paddle_up_key_state    = false;
    bool right_paddle_down_key_state = false;
    bool right_paddle_up_key_state   = false;

    float score_timer = 0.0f;

    uint64_t pc_prev = SDL_GetPerformanceCounter();
    uint64_t pc_now  = SDL_GetPerformanceCounter();
    uint64_t pc_freq = SDL_GetPerformanceFrequency();
    uint64_t pc_dt   = 0;
    float fps = 0.0f;

    size_t fps_counter = 0;
    float fps_arr[FPS_AVG_COUNT];
    float fps_avg = 0.0f;

    bool quit = false;
    while(!quit) {
        pc_now  = SDL_GetPerformanceCounter();
        pc_dt   = pc_now - pc_prev;
        pc_prev = pc_now;
        state->dt = (float)((double)pc_dt / (double)pc_freq);
        fps = 1 / state->dt;

        if(fps_counter >= FPS_AVG_COUNT) {
            fps_counter = 0;
            fps_avg = 0.0f;
            for (size_t i = 0; i < FPS_AVG_COUNT; i++) {
                fps_avg += fps_arr[i];
            }
            fps_avg /= FPS_AVG_COUNT;
            //printf("FPS: %f (DT: %f)\n", fps_avg, state->dt);
            UNUSED(fps_avg);
        }else{
            fps_arr[fps_counter] = fps;
            fps_counter++;
        }

        if(left_paddle_down_key_state && state->left_paddle_pos + state->dt * PADDLE_SPEED < 1.0f - PADDLE_LENGTH) {
            state->left_paddle_pos  += state->dt * PADDLE_SPEED;
            //state->ball_pos.x += state->dt * PADDLE_SPEED; 
        }
        if(left_paddle_up_key_state && state->left_paddle_pos + state->dt * PADDLE_SPEED > 0.0f) { 
            state->left_paddle_pos  -= state->dt * PADDLE_SPEED; 
            //state->ball_pos.x -= state->dt * PADDLE_SPEED; 
        }
        if(right_paddle_down_key_state && state->right_paddle_pos + state->dt * PADDLE_SPEED < 1.0f - PADDLE_LENGTH) { 
            state->right_paddle_pos += state->dt * PADDLE_SPEED; 
            //state->ball_pos.y += state->dt * PADDLE_SPEED; 
        }
        if(right_paddle_up_key_state && state->right_paddle_pos + state->dt * PADDLE_SPEED > 0.0f) { 
            state->right_paddle_pos -= state->dt * PADDLE_SPEED; 
            //state->ball_pos.y -= state->dt * PADDLE_SPEED; 
        }

        if(state->ball_pos.y + (state->ball_vel.y * BALL_SPEED * state->dt) > 1.0f - BALL_SIZE){
            state->ball_vel.y *= -1;
            state->ball_pos.y = 1.0f - BALL_SIZE;
        } else if(state->ball_pos.y + (state->ball_vel.y * BALL_SPEED * state->dt) < 0.0f) {
            state->ball_vel.y *= -1;
            state->ball_pos.y = 0.0f;
        }else{
            state->ball_pos.y += state->ball_vel.y * BALL_SPEED * state->dt;
        }

        if(rect_line_collides(state->ball_pos.x + (state->ball_vel.x * BALL_SPEED * state->dt), state->ball_pos.y, BALL_SIZE, BALL_SIZE, PADDLE_PADDING + PADDLE_WIDTH, state->left_paddle_pos, PADDLE_LENGTH)) {
            state->ball_vel.x *= -1;
            state->ball_vel.y = (((state->ball_pos.y - state->left_paddle_pos + BALL_SIZE) / (PADDLE_LENGTH + BALL_SIZE)) * 2 - 1) * DEFLECT_STRENGTH;
            state->ball_pos.x = PADDLE_PADDING + PADDLE_WIDTH;
        }else if(rect_line_collides(state->ball_pos.x + (state->ball_vel.x * BALL_SPEED * state->dt), state->ball_pos.y, BALL_SIZE, BALL_SIZE, 1.0f - PADDLE_PADDING - PADDLE_WIDTH, state->right_paddle_pos, PADDLE_LENGTH)){
            state->ball_vel.x *= -1;
            state->ball_vel.y = (((state->ball_pos.y - state->right_paddle_pos + BALL_SIZE) / (PADDLE_LENGTH + BALL_SIZE)) * 2 - 1) * DEFLECT_STRENGTH;
            state->ball_pos.x = 1.0f - PADDLE_PADDING - PADDLE_WIDTH - BALL_SIZE;
        }else{
            if(state->ball_pos.x + (state->ball_vel.x * BALL_SPEED * state->dt) > 1.0f - BALL_SIZE) {
                state->score_left++;
                //printf("LEFT SCORED! SCORE: %ld:%ld\n", state->score_left, state->score_right);
                state->ball_pos.x = 0.5f - (BALL_SIZE / 2.0f);
                state->ball_pos.y = 0.5f - (BALL_SIZE / 2.0f);
                state->ball_vel.x = BALL_SERVE_VEL;
                state->ball_vel.y = BALL_SERVE_VEL;
                score_timer = SCORE_DURATION;
            }else if(state->ball_pos.x + (state->ball_vel.x * BALL_SPEED * state->dt) < 0.0f) {
                state->score_right++;
                //printf("RIGHT SCORED! SCORE: %ld:%ld\n", state->score_left, state->score_right);
                state->ball_pos.x = 0.5f - (BALL_SIZE / 2.0f);
                state->ball_pos.y = 0.5f - (BALL_SIZE / 2.0f);
                state->ball_vel.x = BALL_SERVE_VEL;
                state->ball_vel.y = BALL_SERVE_VEL;
                score_timer = SCORE_DURATION;
            }else{
                state->ball_pos.x += state->ball_vel.x * BALL_SPEED * state->dt;
            }
        }

        if(score_timer > 0.0f) score_timer = maxf(score_timer - state->dt, 0.0f);

        fg_color_hsv.x = FG_HSV.x + sin(score_timer * SCORE_FLICKER_SPEED) * SCORE_FLICKER_STRENGTH;
        hsv_to_rgb(&bg_color_hsv, 1.0f, &bg_color);
        hsv_to_rgb(&fg_color_hsv, 1.0f, &fg_color);

        float window_ratio = (float)state->window_size.x / (float)state->window_size.y;
        float game_ratio = 16.0f / 9.0f;
        //printf("wr: %f, gr: %f\n", window_ratio, game_ratio);
        //printf("ww: %ld, wh: %ld\n", state->window_size.x, state->window_size.y);
        float playfield_width  = game_ratio * (float)state->window_size.y;
        float playfield_height = (float)state->window_size.y;
        if(playfield_width > state->window_size.x) {
            playfield_width  = (float)state->window_size.x;
            playfield_height = (float)state->window_size.x / game_ratio;
        }

        SDL_SetRenderDrawColor(state->renderer, bg_color.r, bg_color.g, bg_color.b, bg_color.a);
        SDL_RenderClear(state->renderer);

        draw_net(state, &fg_color);

        draw_norm_rect(state, &fg_color, PADDLE_PADDING, state->left_paddle_pos, PADDLE_WIDTH, PADDLE_LENGTH);
        draw_norm_rect(state, &fg_color, 1.0f - PADDLE_WIDTH - PADDLE_PADDING, state->right_paddle_pos, PADDLE_WIDTH, PADDLE_LENGTH);

        draw_norm_rect(state, &fg_color, state->ball_pos.x, state->ball_pos.y, BALL_SIZE, BALL_SIZE);

        draw_number(state, font_textures, &fg_color, 0.5f - SCORE_PADDING - draw_number_width(font_textures, FONT_SIZE, state->score_left), 0.0f, FONT_SIZE, state->score_left);
        draw_number(state, font_textures, &fg_color, 0.5f + SCORE_PADDING, 0.0f, FONT_SIZE, state->score_right);

        draw_number(state, font_textures, &fg_color, 1.0f - draw_number_width(font_textures, 0.02f, fps_avg), 0.0f, 0.02f, fps_avg);

        state->tmp_rect.x = (float)state->window_size.x > playfield_width ? (((float)state->window_size.x - playfield_width) / 2.0f) : 0.0f;
        state->tmp_rect.y = (float)state->window_size.y > playfield_width ? (((float)state->window_size.y - playfield_height) / 2.0f) : 0.0f;
        state->tmp_rect.w = playfield_width;
        state->tmp_rect.h = playfield_height;
        SDL_SetRenderDrawColor(state->renderer, fg_color.r, fg_color.g, fg_color.b, fg_color.a);
        SDL_RenderRect(state->renderer, &state->tmp_rect);

        SDL_RenderPresent(state->renderer);

        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if(event.type == SDL_EVENT_QUIT) {
                quit = true;
            }else if(event.type == SDL_EVENT_WINDOW_RESIZED) {
                state->window_size.x = event.window.data1;
                state->window_size.y = event.window.data2;
            }else if(event.type == SDL_EVENT_KEY_DOWN) {
                if(event.key.key == SDLK_W) {
                    left_paddle_up_key_state = true;
                }
                if(event.key.key == SDLK_S) {
                    left_paddle_down_key_state = true;
                }
                if(event.key.key == SDLK_UP) {
                    right_paddle_up_key_state = true;
                }
                if(event.key.key == SDLK_DOWN) {
                    right_paddle_down_key_state = true;
                }
            }else if(event.type == SDL_EVENT_KEY_UP) {
                if(event.key.key == SDLK_W) {
                    left_paddle_up_key_state = false;
                }
                if(event.key.key == SDLK_S) {
                    left_paddle_down_key_state = false;
                }
                if(event.key.key == SDLK_UP) {
                    right_paddle_up_key_state = false;
                }
                if(event.key.key == SDLK_DOWN) {
                    right_paddle_down_key_state = false;
                }
            }
        }
    }

    SDL_DestroyRenderer(state->renderer);
    SDL_DestroyWindow(state->window);

    SDL_Quit();

    return 0;
}
