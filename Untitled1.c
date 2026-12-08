#define SDL_MAIN_USE_CALLBACKS 1
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <time.h>
#include <stdint.h>

static SDL_Window *window = NULL;
static SDL_Renderer *renderer = NULL;

Uint32 screen_buffer[65536] = { 0 };

Uint32 counter = 0;

SDL_Texture* screen_tex = NULL;

SDL_AppResult SDL_AppInit(void **appstate, int argc, char *argv[]) {

    SDL_SetAppMetadata("RAPTOR-16_emulator", "1.0", "");

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("Couldn't initialize SDL: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    if (!SDL_CreateWindowAndRenderer("examples/renderer/primitives", 768, 768, SDL_WINDOW_RESIZABLE, &window, &renderer)) {
        SDL_Log("Couldn't create window/renderer: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }
    SDL_SetRenderLogicalPresentation(renderer, 768, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX);
    
	screen_tex = SDL_CreateTexture( renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, 256, 256 );
	
	SDL_SetTextureScaleMode( screen_tex, SDL_SCALEMODE_NEAREST );
	SDL_SetWindowFullscreen( window, true );
	
    return SDL_APP_CONTINUE;  /* carry on with the program! */
}

/* This function runs when a new event (mouse input, keypresses, etc) occurs. */
SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event)
{
    if (event->type == SDL_EVENT_QUIT) {
        return SDL_APP_SUCCESS;  /* end the program, reporting success to the OS. */
    }
    return SDL_APP_CONTINUE;  /* carry on with the program! */
}

/* This function runs once per frame, and is the heart of the program. */
SDL_AppResult SDL_AppIterate(void *appstate)
{
	SDL_RenderClear(renderer);
	
	for( int bit = 0; bit < 32; bit++ ) {
		screen_buffer[ bit ] = (counter & (1 << bit)) ?0xFFffFFff :0x00000000;
	}
	
	SDL_UpdateTexture( screen_tex, NULL, screen_buffer, 256 * sizeof(Uint32) );
	
	SDL_RenderTexture( renderer, screen_tex, NULL, NULL );

	SDL_RenderPresent( renderer );
	
	counter++;
	
    return SDL_APP_CONTINUE;  /* carry on with the program! */
}

/* This function runs once at shutdown. */
void SDL_AppQuit(void *appstate, SDL_AppResult result) {
    /* SDL will clean up the window/renderer for us. */
}

