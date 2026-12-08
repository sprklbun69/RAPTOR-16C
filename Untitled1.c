#define SDL_MAIN_USE_CALLBACKS 1
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#define WINDOW_WIDTH 1024
#define WINDOW_HEIGHT 1024

static SDL_Window *window = NULL;
static SDL_Renderer *renderer = NULL;

void gen_color( int *r, int *g, int *b ) {
	*r = rand() & 0xFF;
	*g = rand() & 0xFF;
	*b = rand() & 0xFF;
}

SDL_AppResult SDL_AppInit(void **appstate, int argc, char *argv[]) {

    SDL_SetAppMetadata("RAPTOR-16_emulator", "1.0", "");

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("Couldn't initialize SDL: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    if (!SDL_CreateWindowAndRenderer("examples/renderer/primitives", WINDOW_WIDTH, WINDOW_HEIGHT, SDL_WINDOW_RESIZABLE, &window, &renderer)) {
        SDL_Log("Couldn't create window/renderer: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }
    SDL_SetRenderLogicalPresentation(renderer, WINDOW_WIDTH, WINDOW_HEIGHT, SDL_LOGICAL_PRESENTATION_LETTERBOX);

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
	SDL_FRect pixel = {0, 0, 4, 4};
	
	int r, g, b;
	for( int y = 0; y < WINDOW_HEIGHT; y++ ) {
		for( int x = 0; x < WINDOW_WIDTH; x++ ) {
			gen_color( &r, &r, &r );
			SDL_SetRenderDrawColor(renderer, r, r, r, SDL_ALPHA_OPAQUE);  /* blue, full alpha */
			pixel.x = x << 2;
			pixel.y = y << 2;
			SDL_RenderFillRect(renderer, &pixel);
		}
	}

	SDL_RenderPresent(renderer);
    return SDL_APP_CONTINUE;  /* carry on with the program! */
}

/* This function runs once at shutdown. */
void SDL_AppQuit(void *appstate, SDL_AppResult result) {
    /* SDL will clean up the window/renderer for us. */
}

