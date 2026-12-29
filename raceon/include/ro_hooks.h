/* ro_hooks.h -- force-included into the lifted program (gen/raceon_lifted_*.c, CMakeLists.txt): calls the host takes over.
 * FUN_8004fca8, the set-up of a view's visibility test (src/ro_game.c ro_view_hook): every call site's L_8004FCA8() goes to the host. */
#ifndef RO_HOOKS_H
#define RO_HOOKS_H
void ro_view_hook(void);
#define L_8004FCA8(...) ro_view_hook##__VA_ARGS__()
#endif
