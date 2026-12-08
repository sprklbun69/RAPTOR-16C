#define SDL_MAIN_USE_CALLBACKS 1
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <time.h>
#include <string.h>

#define PROC_TIME ((float)( clock() ) / (float)( CLOCKS_PER_SEC ))

static SDL_Window *window = NULL;
static SDL_Renderer *renderer = NULL;

Uint32 screen_buffer[65536] = { 0 };

Uint32 counter = 0;

SDL_Texture* screen_tex = NULL;

enum stages     { fetch, fetch_aux, execute };
enum ppu_stages { standby, preload, evaluate, advance };

enum gp_regs { a, b, c, d, e, f, x, y };
enum index_regs { ix, iy };
enum address_modes { ri, rc, ai, ac };
enum arithmetic_modes { ff, lc, fc };

enum jump_conditions { never, always, carry, negative, nocarry, positive, xzero, yzero };

enum valid_opcodes {
	nop, jmp, jcr, jng, jnc, jps, jxz, jyz,
	add, sub, lsh, rsh, and, or,  not, xor,
	lda, ldb, ldc, ldd, lde, ldf, ldx, ldy,
	sta, stb, stc, std, ste, stf, stx, sty
};

float timer_old = 0;
float timer_new = 0;
float framerate = 0.5;
uint64_t proc_cycle_count = 0;
float proc_elapsed_time = 0;

struct Decoder {
	enum stages microstep;
	uint32_t cycle_count;

	uint8_t  pc_page;
	uint16_t pc_offset;

	uint16_t instruction_word;
	uint16_t auxillary_word;

	uint8_t inst_opcode;
	uint8_t inst_type;
	bool    inst_single_word;
	uint8_t inst_verb;
	uint8_t inst_mode;

	enum index_regs inst_index_reg;
	uint8_t inst_page;

	uint8_t reg_input_a;
	uint8_t reg_input_b;
	uint8_t reg_output;

	uint16_t inst_offset;
	uint16_t inst_aux_data;
} cpu;

struct Registers {
	uint16_t file[8];
	enum gp_regs regs;
} regs;

struct ALU {
	uint16_t input_a;
	uint16_t input_b;
	uint32_t output;

	bool carry_flag;
	bool negative_flag;
} alu;

void print_disassembly() {
		switch( cpu.inst_opcode ) {
			case nop: printf( "nop " ); break; case jmp: printf( "jmp " ); break;
			case jcr: printf( "jcr " ); break; case jng: printf( "jng " ); break;
			case jnc: printf( "jnc " ); break; case jps: printf( "jps " ); break;
			case jxz: printf( "jxz " ); break; case jyz: printf( "jyz " ); break;
			case add: printf( "add " ); break; case sub: printf( "sub " ); break;
			case lsh: printf( "lsh " ); break; case rsh: printf( "rsh " ); break;
			case and: printf( "and " ); break; case or:  printf( "or  " ); break;
			case not: printf( "not " ); break; case xor: printf( "xor " ); break;
			case lda: printf( "lda " ); break; case ldb: printf( "ldb " ); break;
			case ldc: printf( "ldc " ); break; case ldd: printf( "ldd " ); break;
			case lde: printf( "lde " ); break; case ldf: printf( "ldf " ); break;
			case ldx: printf( "ldx " ); break; case ldy: printf( "ldy " ); break;
			case sta: printf( "sta " ); break; case stb: printf( "stb " ); break;
			case stc: printf( "stc " ); break; case std: printf( "std " ); break;
			case ste: printf( "ste " ); break; case stf: printf( "stf " ); break;
			case stx: printf( "stx " ); break; case sty: printf( "sty " ); break;
		};

		switch( cpu.inst_type ) {
			case 0:
			case 2:
			case 3:
				if( cpu.inst_verb != 0 ) {
				switch( cpu.inst_mode ) {
					case ri:
						printf( "ri " );
						printf( "%c, ", cpu.inst_index_reg?0x59:0x58 );
						printf( "#%02X", cpu.inst_page );
						break;
					case rc:
						printf( "rc " );
						printf( "#%02X", cpu.inst_page );
						if( !cpu.inst_single_word ) { printf( ", $%04X", cpu.inst_offset ); }
						break;
					case ai:
						printf( "ai " );
						printf( "%c, ", cpu.inst_index_reg?0x59:0x58 );
						printf( "#%02X", cpu.inst_page );
						break;
					case ac:
						printf( "ac " );
						printf( "#%02X", cpu.inst_page );
						if( !cpu.inst_single_word ) { printf( ", $%04X", cpu.inst_offset ); }
						break;
				}
				}
			break;

			case 1:;
				bool output_idx = cpu.reg_output >= 6;
				bool input1_idx = cpu.reg_input_a >= 6;
				bool input2_idx = cpu.reg_input_b >= 6;
				switch( cpu.inst_mode ) {
					case ff: printf( "ff %c <- %c, %c", cpu.reg_output +0x41 +(output_idx *0x11), cpu.reg_input_a +0x41 +(input1_idx *0x11), cpu.reg_input_b +0x41 +(input2_idx *0x11) ); break;
					case lc: printf( "lc %c <- $%04X", cpu.reg_output +0x41 +(output_idx *0x11), cpu.inst_aux_data ); break;
					case fc: printf( "fc %c <- %c, $%04X", cpu.reg_output +0x41 +(output_idx *0x11), cpu.reg_input_a +0x41 +(input1_idx *0x11), cpu.inst_aux_data ); break;
				}
				break;
		}
}

void update_terminal_old() {
	uint8_t  display_page;
	uint16_t display_offset;
	
	timer_new = (float)( clock() ) / (float)( CLOCKS_PER_SEC );
	if( (timer_new - timer_old) > framerate ) {
		timer_old = timer_new;
		
		system( "cls" );
		
		printf( "microstep: ");
		switch( cpu.microstep ) {
			case fetch:     printf( "fetch    " ); break;
			case fetch_aux: printf( "fetch_aux" ); break;
			case execute:   printf( "execute  " ); break;
		}
		printf( "\tclock: %.4f MHz\n\n", proc_cycle_count / proc_elapsed_time / 1000000 );
		
		printf( "at PC = %02X%04X:\n", cpu.pc_page, cpu.pc_offset );
		
		printf( "  %04X", cpu.instruction_word );
		printf( cpu.inst_single_word? "      | " : " %04X | ", cpu.auxillary_word );
		
		print_disassembly();
		printf( "\n\n" );
		
		printf("registers: \n");
		printf("A=%04X\tB=%04X\tC=%04X\tD=%04X\n", regs.file[a], regs.file[b], regs.file[c], regs.file[d]);
		printf("E=%04X\tF=%04X\tX=%04X\tY=%04X\n", regs.file[e], regs.file[f], regs.file[x], regs.file[y]);
		printf( "\n" );
		
		printf( "flags: " );
		printf( alu.carry_flag?      "C " : "_ " );
		printf( alu.negative_flag?   "N " : "_ " );
		printf( (regs.file[x] == 0)? "X " : "_ " );
		printf( (regs.file[y] == 0)? "Y " : "_ " );
		printf( "\n\n" );
		/*
		printf( "memory inspect:\n" );
		for(int i = -6; i < 6; i++ ) {
			printf( (i == 0)? "> " : "  " );
			display_page   = cpu.pc_page + ((cpu.pc_offset + i) >> 16 );
			display_offset = cpu.pc_offset + i;
			printf( "%02X%04X : %04X\n", display_page, display_offset, read_from_bus( display_page, display_offset ));
		}
		*/
	}
}

SDL_AppResult SDL_AppInit(void **appstate, int argc, char *argv[]) {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("Couldn't initialize SDL: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    if (!SDL_CreateWindowAndRenderer("examples/renderer/primitives", 512, 512, SDL_WINDOW_RESIZABLE, &window, &renderer)) {
        SDL_Log("Couldn't create window/renderer: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }
    SDL_SetRenderLogicalPresentation(renderer, 512, 512, SDL_LOGICAL_PRESENTATION_LETTERBOX);
    
	screen_tex = SDL_CreateTexture( renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, 256, 256 );
	
	SDL_SetTextureScaleMode( screen_tex, SDL_SCALEMODE_NEAREST );
	SDL_SetWindowFullscreen( window, false );
	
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
		screen_buffer[ bit ] = (((counter & (1 << bit)) ?0xFF :0x00) << 24) | (((bit & 0x4) ?0xFF :0x55) << 16) | (((bit & 0x2) ?0xFF :0x55) << 8) | ((bit & 0x1) ?0xFF :0x55);
	}
	
	SDL_UpdateTexture( screen_tex, NULL, screen_buffer, 256 * sizeof(Uint32) );
	SDL_RenderTexture( renderer, screen_tex, NULL, NULL );
	SDL_RenderPresent( renderer );
	
	counter++;
	
	update_terminal_old();
	
    return SDL_APP_CONTINUE;  /* carry on with the program! */
}

/* This function runs once at shutdown. */
void SDL_AppQuit(void *appstate, SDL_AppResult result) {
    /* SDL will clean up the window/renderer for us. */
}

