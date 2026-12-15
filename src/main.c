#include <stdlib.h>
#include <stdio.h>
#include <string.h>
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

#define FPS_AVG_COUNT  1000
#define BALL_SIZE      0.06f
#define BALL_SPEED     0.5f
#define PADDLE_PADDING 0.04f
#define PADDLE_WIDTH   0.04f
#define PADDLE_LENGTH  0.25f
#define PADDLE_SPEED   0.6f
#define NET_RESOLUTION 8
#define NET_WIDTH      0.01f

typedef struct {
    float x;
    float y;
} Vector2f;

typedef struct {
    size_t x;
    size_t y;
} Vector2s;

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

    SDL_Color bg_color = HEX_TO_RGB(0x151020FF); // TODO: Flicker on score
    SDL_Color fg_color = HEX_TO_RGB(0x4422CCFF); // TODO: Flicker on score

    //state->ball_pos.x = PADDLE_PADDING - (BALL_SIZE / 4.0f);
    state->ball_pos.x = 0.5f - (BALL_SIZE / 2.0f);
    state->ball_pos.y = 0.5f - (BALL_SIZE / 2.0f);
    state->ball_vel.x = 0.8f;
    state->ball_vel.y = 1.0f;

    state->left_paddle_pos  = 0.5f - (PADDLE_LENGTH / 2.0f);
    state->right_paddle_pos = 0.5f - (PADDLE_LENGTH / 2.0f);

    bool left_paddle_down_key_state  = false;
    bool left_paddle_up_key_state    = false;
    bool right_paddle_down_key_state = false;
    bool right_paddle_up_key_state   = false;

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
            state->ball_pos.x = PADDLE_PADDING + PADDLE_WIDTH;
        }else if(rect_line_collides(state->ball_pos.x + (state->ball_vel.x * BALL_SPEED * state->dt), state->ball_pos.y, BALL_SIZE, BALL_SIZE, 1.0f - PADDLE_PADDING - PADDLE_WIDTH, state->right_paddle_pos, PADDLE_LENGTH)){
            state->ball_vel.x *= -1;
            state->ball_pos.x = 1.0f - PADDLE_PADDING - PADDLE_WIDTH - BALL_SIZE;
        }else{
            if(state->ball_pos.x + (state->ball_vel.x * BALL_SPEED * state->dt) > 1.0f - BALL_SIZE) {
                state->score_left++;
                printf("LEFT SCORED! SCORE: %ld:%ld\n", state->score_left, state->score_right);
                state->ball_pos.x = 0.5f - (BALL_SIZE / 2.0f);
                state->ball_pos.y = 0.5f - (BALL_SIZE / 2.0f);
            }else if(state->ball_pos.x + (state->ball_vel.x * BALL_SPEED * state->dt) < 0.0f) {
                state->score_right++;
                printf("RIGHT SCORED! SCORE: %ld:%ld\n", state->score_left, state->score_right);
                state->ball_pos.x = 0.5f - (BALL_SIZE / 2.0f);
                state->ball_pos.y = 0.5f - (BALL_SIZE / 2.0f);
            }else{
                state->ball_pos.x += state->ball_vel.x * BALL_SPEED * state->dt;
            }
        }

        SDL_SetRenderDrawColor(state->renderer, bg_color.r, bg_color.g, bg_color.b, bg_color.a);
        SDL_RenderClear(state->renderer);

        draw_net(state, &fg_color);

        draw_norm_rect(state, &fg_color, PADDLE_PADDING, state->left_paddle_pos, PADDLE_WIDTH, PADDLE_LENGTH);
        draw_norm_rect(state, &fg_color, 1.0f - PADDLE_WIDTH - PADDLE_PADDING, state->right_paddle_pos, PADDLE_WIDTH, PADDLE_LENGTH);

        draw_norm_rect(state, &fg_color, state->ball_pos.x, state->ball_pos.y, BALL_SIZE, BALL_SIZE);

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
