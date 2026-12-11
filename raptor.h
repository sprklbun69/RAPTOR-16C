#define PROC_TIME ((float)( clock() ) / (float)( CLOCKS_PER_SEC ))

// processor architecture definition; syntactic sugar for numbers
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

enum ppu_regs {
	S0_coords, S1_coords, S2_coords, S3_coords, S4_coords, S5_coords, S6_coords, S7_coords,
	S0_index,  S1_index,  S2_index,  S3_index,  S4_index,  S5_index,  S6_index,  S7_index,
	L3_color, L0_pan, L2_pan, render_start, render_end
};

// data structures for CPU and PPU emulation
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
};

struct Registers {
	uint16_t file[8];
	enum gp_regs regs;
};

struct ALU {
	uint16_t input_a;
	uint16_t input_b;
	uint32_t output;

	bool carry_flag;
	bool negative_flag;
};

struct PPU {
	bool is_busy;
	bool L1_allow_skip;
	enum ppu_stages compositor_step;

	uint16_t layer_0_index;
	uint16_t layer_1_index;
	uint16_t layer_2_index;
	uint16_t layer_3_index;

	uint8_t layer_0_offset;
	uint8_t layer_1_offset;
	uint8_t layer_2_offset;
	uint8_t layer_3_offset_u;
	uint8_t layer_3_offset_v;

	uint16_t layer_0_color;
	uint16_t layer_1_color;
	uint16_t layer_2_color;
	uint16_t layer_3_color;

	uint8_t  active_layer;
	uint8_t  compositor_u;
	uint8_t  compositor_v;
	uint16_t buffer_address;

	uint16_t layer_0_u;
	uint16_t layer_0_v;
	uint16_t layer_2_u;
	uint16_t layer_2_v;

	uint16_t compositor_tilesheet_address;
	uint16_t compositor_charsheet_address;
	uint16_t compositor_output_color;
};

// allocate memory space for devices on the system bus
// base system hardware
extern uint16_t firmware_rom[0x10000];  // 64K firmware rom (readonly)
extern uint16_t cartridge_rom[0x40000];  // 256K cartridge rom (readonly)
extern uint16_t base_ram[0x100000];     // 1M base ram
// picture processor unit vram
extern uint32_t ppu_mainbuffer[0x10000]; // 64K 256x256 screen buffer (inaccessible via bus, read by frontend)
extern uint16_t ppu_tilesheet[0x10000];  // 64K PPU tilesheet
extern uint8_t  ppu_tilemap_0[0x400];    // 1K layer 0 tilemap (32x32)
extern uint8_t  ppu_tilemap_1[0x400];    // 1K layer 2 tilemap (32x32)
extern uint8_t  ppu_charmap[0x400];      // 1K layer 3 fixed charmap (32x32)
extern uint8_t  ppu_charsheet_0[0x400];  // 1K default charsheet (chars 0x00 >> 0x7F)
extern uint8_t  ppu_charsheet_1[0x400];  // 1K custom charsheet (chars 0x80 >> 0xFF)
extern uint16_t ppu_registers[0x15];     // 20 parameter registers
// programmable peripheral interface registers
extern uint16_t ppi_address;
extern uint16_t ppi_data;

// variables for address math
extern uint8_t calculated_address_page;
extern uint16_t calculated_address_offset;

// benchmarking statistics
extern float timer_old;
extern float timer_new;
extern uint64_t proc_cycle_count;
extern float proc_elapsed_time;
extern float framerate;

void update_terminal_old();
void update_terminal();

void rom_loader( bool read_from_file, char *rom_file_name, void *rom_ptr, int max_size, bool word_mode );

void next_cycle();
void count_cycles();
