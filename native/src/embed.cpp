/** The data tables and the asset pack, carried inside the program. DATA_DIR comes from the build. */
#ifdef _WIN32
#define SECTION ".section .rdata,\"dr\"\n"
#else
#define SECTION ".section .rodata\n"
#endif
#define CARRY(name, file)                                                                                                   \
  asm(SECTION ".global " #name "\n.global " #name "_end\n.balign 16\n" #name ":\n.incbin \"" DATA_DIR "/" file "\"\n" #name \
              "_end:\n.byte 0\n.text\n")
CARRY(game_json, "game.json");
CARRY(assets_bin, "assets.bin");
CARRY(sounds_bin, "sounds.bin");
