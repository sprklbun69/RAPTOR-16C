#define SDL_MAIN_USE_CALLBACKS 1
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <stdio.h>
#include <time.h>

#include "raptor.h"

static SDL_Window *window = NULL;
static SDL_Renderer *renderer = NULL;

SDL_Texture* screen_tex = NULL;

// default configs for program behavior
bool load_from_file = false;
bool enable_ansi = true;
bool enable_video = true;

float renderer_clock = 0.0f;
float renderer_next = 0.0f;
const float renderer_interval = 1.0 / 30.0; 

SDL_AppResult SDL_AppInit(void **appstate, int argc, char *argv[]) {
    // look for -no-ansi flag in program arguments
	// alternatively, load specified file as a rom binary into memory space
	char *user_rom_file = NULL;
	if( argc > 1 ) {
		for( int i = 1; i < argc; i++ ) {
			if( strcmp( argv[i], "-no-ansi" ) == 0 ) {
				// disable escape sequence usage
				enable_ansi = false;
			} else if( strcmp( argv[i], "-no-video" ) == 0 ) {
				// disable video output initialization and rendering
				enable_video = false;
			} else {
				// toggle flag for rom_loader to load from file instead
				load_from_file = true;
				user_rom_file = argv[i];
			}
		}
	}
	// call cartridge rom loader
	rom_loader( load_from_file, user_rom_file, cartridge_rom, 0x40000, true ); // rom loader for user programs

	// load other necessary rom files from filesystem into memory
	rom_loader( true, "firmware_rom.bin", firmware_rom, 0x10000, true );
	rom_loader( true, "charsheet_rom.bin", ppu_charsheet_0, 0x400, false );

	if( enable_ansi ) { printf( "\e[2J" ); } // clears screen

	if( enable_video ) {
		if (!SDL_Init(SDL_INIT_VIDEO)) {
    	    SDL_Log("Couldn't initialize SDL: %s", SDL_GetError());
    	    return SDL_APP_FAILURE;
    	}

    	if (!SDL_CreateWindowAndRenderer("RAPTOR-16C video output", 512, 512, SDL_WINDOW_RESIZABLE, &window, &renderer)) {
    	    SDL_Log("Couldn't create window/renderer: %s", SDL_GetError());
    	    return SDL_APP_FAILURE;
    	}
    	SDL_SetRenderLogicalPresentation(renderer, 512, 512, SDL_LOGICAL_PRESENTATION_LETTERBOX);
    
		screen_tex = SDL_CreateTexture( renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, 256, 256 );
	
		SDL_SetTextureScaleMode( screen_tex, SDL_SCALEMODE_NEAREST );
		SDL_SetWindowFullscreen( window, false );
	}

    return SDL_APP_CONTINUE;  /* carry on with the program! */
}

/* This function runs when a new event (mouse input, keypresses, etc) occurs. */
SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event) {
    if (event->type == SDL_EVENT_QUIT) {
        return SDL_APP_SUCCESS;  /* end the program, reporting success to the OS. */
    }
    return SDL_APP_CONTINUE;  /* carry on with the program! */
}

/* This function runs once per frame, and is the heart of the program. */
SDL_AppResult SDL_AppIterate(void *appstate) {
	renderer_clock = PROC_TIME;

	if( enable_video && (renderer_clock >= renderer_next) ) {
		renderer_next += renderer_interval;

		SDL_RenderClear(renderer);

		SDL_UpdateTexture( screen_tex, NULL, ppu_mainbuffer, 256 * sizeof(uint32_t) );
		SDL_RenderTexture( renderer, screen_tex, NULL, NULL );
		SDL_RenderPresent( renderer );
	}
	if( enable_ansi ) { update_terminal(); }
	else              { update_terminal_old(); }

	next_cycle();

	count_cycles();
	
    return SDL_APP_CONTINUE;  /* carry on with the program! */
}

/* This function runs once at shutdown. */
void SDL_AppQuit(void *appstate, SDL_AppResult result) {
    /* SDL will clean up the window/renderer for us. */
}

