#include "../include/cpu.h"
#include "../include/setup.h"
#include "stdint.h"
#include "stdio.h"
#include "stdlib.h"
#include "string.h"
#include "SDL3/SDL.h"


const uint32_t WIDTH = 64;
const uint32_t HEIGHT = 48;
const uint32_t INITIAL_SCALE = 10;  // startup window size; resizable afterwards

SDL_Window *window;
SDL_Renderer *renderer;
SDL_Texture *screen_texture;
uint32_t *pixel_buffer;
bool running;
SDL_Event event;
CPU *cpu;
char *filename;
bool step_mode = false; // --step: run the headless instruction debugger instead of the GUI

uint32_t black = 0x000000FF;
uint32_t white = 0xFFFFFFFF;

// uint32_t iteration = 1;
// uint32_t step = 12500;


void check_arguments(int argc, char *argv[]) {
    // Ensure the user provided a binary file to run
    if (argc < 2) {
        printf("Usage: %s <path_to_binary.bin> [--step]\n", argv[0]);
        printf("  --step, -s   Step through instructions one at a time, dumping CPU state (no GUI)\n");
        exit(1);
    }
    filename = argv[1];

    // Optional flags after the binary path
    for (int i = 2; i < argc; i++) {
        if (strcmp(argv[i], "--step") == 0 || strcmp(argv[i], "-s") == 0) {
            step_mode = true;
        }
    }
}

void initialize_sdl() {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("SDL init failed: %s", SDL_GetError());
        exit(-1);
    }

    window = SDL_CreateWindow("RV32I Emulator", WIDTH * INITIAL_SCALE, HEIGHT * INITIAL_SCALE, SDL_WINDOW_RESIZABLE);
    if (!window) exit(-1);
    renderer = SDL_CreateRenderer(window, NULL);
    if (!renderer) exit(-1);

    // Content is logically 64x48; SDL scales it to the window (any size),
    // preserving aspect ratio with letterboxing
    SDL_SetRenderLogicalPresentation(renderer, WIDTH, HEIGHT, SDL_LOGICAL_PRESENTATION_LETTERBOX);

    screen_texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_STREAMING, WIDTH, HEIGHT);
    if (!screen_texture) exit(-1);

    // Crisp chunky pixels instead of blurry linear filtering when upscaling
    SDL_SetTextureScaleMode(screen_texture, SDL_SCALEMODE_NEAREST);

    pixel_buffer = malloc(WIDTH * HEIGHT * sizeof(uint32_t));
    running = true;
}

void initialize_cpu() {
    cpu = malloc(sizeof(*cpu));
    if (cpu == NULL) {
        fprintf(stderr, "Failed to allocate memory for CPU structure.\n");
        exit(1);
    }

    initialize(cpu);
    read_program_file(cpu, filename);
}

void cleanup_sdl() {
    SDL_DestroyWindow(window);
    SDL_Quit();
}

void handle_sdl_events() {
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_QUIT) {
            running = false;
        }
    }
}

void handle_calls() {
    // hardcoded design
    // todo: could first write value into x1 then call ECALL/EBREAK
    switch (cpu->regs[1]) {
        case 0x1000: // ECALL
            // all good - environment call
            break;
        case 0x2000: // EBREAK
            // all good - debugging
            break;
        default: // something is wrong -> stop
            running = false;
            return;
    }
}

bool should_exit_gui(const bool *state) {
    if (state[SDL_SCANCODE_Q] || (state[SDL_SCANCODE_LCTRL] && state[SDL_SCANCODE_C])) {
        printf("Key combination triggered: exitting GUI\n");
        return true;
    }
    return false;
}

bool should_restart_cpu(const bool *state) {
    if (state[SDL_SCANCODE_LCTRL] && state[SDL_SCANCODE_R]) {
        printf("Key combination triggered: restarting the CPU\n");
        return true;
    }
    return false;
}


uint8_t get_keys_pressed(const bool *state) {
    return 
        (state[SDL_SCANCODE_W] << 7) +
        (state[SDL_SCANCODE_S] << 6) +
        (state[SDL_SCANCODE_A] << 5) +
        (state[SDL_SCANCODE_D] << 4) +

        (state[SDL_SCANCODE_UP] << 3) +
        (state[SDL_SCANCODE_DOWN] << 2) +
        (state[SDL_SCANCODE_LEFT] << 1) +
        state[SDL_SCANCODE_RIGHT];
}

void sdl_update_screen_buffer() {
    uint32_t offset = SCREEN_BUFFER_BASE - DRAM_BASE;

    // testing
    // for (uint32_t i = step * (iteration - 1); i < step * iteration; i++) {
    //      cpu->bus.dram.mem_array[i + offset] = (iteration % 2) ? black : white;
    // }
    // iteration++;

    for (uint32_t index = 0; index < SCREEN_BUFFER_SIZE; index++) {
        // Framebuffer byte = luminance (0 = black .. 255 = white), RGBA8888
        uint32_t v = cpu->bus.dram.mem_array[index + offset];
        pixel_buffer[index] = (v << 24) | (v << 16) | (v << 8) | 0xFF;
    }

    SDL_UpdateTexture(
        screen_texture,
        NULL,
        pixel_buffer,
        WIDTH * sizeof(uint32_t) // # bytes per row
    );

    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);

    // todo [..] update/copy textures
    SDL_RenderTexture(renderer, screen_texture, NULL, NULL);
    SDL_RenderPresent(renderer);
}

void update_after_interrupt() {

    // Only interpret x1 as an ECALL/EBREAK sentinel when the CPU actually
    // halted; mid-program x1 is the guest's return-address register
    if (cpu->halt) {
        handle_calls();
        cpu->halt = false; // resume next frame (ECALL/EBREAK continue execution)
    }

    const bool* state = SDL_GetKeyboardState(NULL);

    if (should_exit_gui(state)) {
        running = false;
        return;
    }
    if (should_restart_cpu(state)) {
        reset(cpu);
        read_program_file(cpu, filename);
    }

    uint8_t keys = get_keys_pressed(state);
    cpu->bus.uart.reception_buffer = keys;
}


// Headless interactive debugger: dumps CPU state and advances one instruction
// per keypress. Satisfies Objective C (state visualization) without the GUI.
void run_step_mode() {
    char line[16];

    printf("=== STEP MODE ===\n");
    printf("Enter = execute next instruction | q + Enter = quit\n");

    while (!cpu->halt) {
        cpu_dump_state(cpu);

        uint32_t next = bus_read(&cpu->bus, cpu->pc, 32);
        printf("Next @ 0x%08X: 0x%08X\n> ", cpu->pc, next);
        fflush(stdout);

        if (fgets(line, sizeof(line), stdin) == NULL) break; // EOF (e.g. piped input)
        if (line[0] == 'q' || line[0] == 'Q') break;

        step(cpu);
    }

    printf(cpu->halt ? "\n=== CPU halted - final state ===" : "\n=== Debugger stopped - final state ===");
    cpu_dump_state(cpu);
}

int main(int argc, char *argv[]) {

    check_arguments(argc, argv);

    // Headless debugger path: no window, just the terminal state dump
    if (step_mode) {
        initialize_cpu();
        run_step_mode();
        cleanup(cpu);
        return 0;
    }

    initialize_sdl();
    initialize_cpu();

    printf("Starting emulation execution loop...\n");
    printf("-----------------------------------------\n");

    while (running) {
        handle_sdl_events();

        run(cpu);

        update_after_interrupt();

        sdl_update_screen_buffer();

        // 30 FPS max
        SDL_Delay(32);
    }

    printf("-----------------------------------------\n");
    printf("Emulation halted cleanly.\n");

    cleanup_sdl();
    cleanup(cpu);
    return 0;
}
