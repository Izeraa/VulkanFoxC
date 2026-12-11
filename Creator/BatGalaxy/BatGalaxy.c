/*
 * BatGalaxy — backend do WolfStorm (VulkanFoxC)
 * Implementacao do contrato descrito em BatGalaxy.h.
 * C11 puro, sem dependencias alem da biblioteca padrao (glibc).
 */

#include "BatGalaxy.h"

#include <string.h>

#define BATGALAXY_ABI_VERSION 1

static const BatGalaxyEvent *g_events = NULL;
static size_t g_count = 0;

int batgalaxy_bloco_recolhido(float largura_px, float altura_px)
{
    if (largura_px < BATGALAXY_BREAKPOINT_PX) return 1;
    if (altura_px > largura_px) return 1; /* celular em pe */
    return 0;
}

int batgalaxy_abi_version(void)
{
    return BATGALAXY_ABI_VERSION;
}

void batgalaxy_start(const BatGalaxyEvent *events, size_t count)
{
    g_events = events;
    g_count = (events != NULL) ? count : 0;
}

void batgalaxy_stop(void)
{
    g_events = NULL;
    g_count = 0;
}

const char *batgalaxy_action_for(const char *element_id)
{
    size_t i;

    if (element_id == NULL || g_events == NULL) {
        return NULL;
    }
    for (i = 0; i < g_count; i++) {
        if (g_events[i].element_id != NULL &&
            strcmp(g_events[i].element_id, element_id) == 0) {
            return g_events[i].action;
        }
    }
    return NULL;
}

static int has_prefix(const char *text, const char *prefix)
{
    size_t n = strlen(prefix);
    return strncmp(text, prefix, n) == 0 && text[n] != '\0';
}

int batgalaxy_dispatch(BatGalaxyState *state, const char *action)
{
    if (state == NULL || action == NULL) {
        return 0;
    }

    if (strcmp(action, "toggle_sidebar") == 0) {
        state->sidebar_open = !state->sidebar_open;
        return 1;
    }
    if (strcmp(action, "toggle_sidebar_right") == 0) {
        state->sidebar_right_open = !state->sidebar_right_open;
        return 1;
    }
    if (strcmp(action, "toggle_menu_baixo") == 0) {
        state->menu_baixo_open = !state->menu_baixo_open;
        return 1;
    }
    if (strcmp(action, "toggle_dropdown") == 0) {
        state->dropdown_open = !state->dropdown_open;
        return 1;
    }
    if (has_prefix(action, "layer:")) {
        state->current_layer = action + strlen("layer:");
        return 1;
    }
    if (has_prefix(action, "screen:")) {
        state->current_screen = action + strlen("screen:");
        return 1;
    }
    if (strcmp(action, "window:close") == 0) {
        state->should_close = 1;
        return 1;
    }

    /* Acao propria da aplicacao: quem chamou decide. */
    return 0;
}

int batgalaxy_click(BatGalaxyState *state, const char *element_id,
                    const char **action_out)
{
    const char *action = batgalaxy_action_for(element_id);

    if (action_out != NULL) {
        *action_out = action;
    }
    if (action == NULL) {
        return 0;
    }
    return batgalaxy_dispatch(state, action);
}
