/* gp_hooks.h -- force-included into the lifted program (gen/gp500_lifted_*.c, CMakeLists.txt): calls the host takes over.
 *
 * FUN_80072614, the trackside scenery's visibility (src/gp_game.c gp_cull_hook): every call site's L_80072614() goes to the host,
 * which runs the lifted function unchanged (Options > Draw distance "Original") or its own copy with a wider view (the widescreen
 * sides and the course pieces ahead). The header's own inline L_80072614 becomes an unused gp_cull_hookvoid. */
#ifndef GP_HOOKS_H
#define GP_HOOKS_H
void gp_cull_hook(void);
#define L_80072614(...) gp_cull_hook##__VA_ARGS__()
#endif
