/* Mission script engine: walks the sct.c token tree, groups tokens into
 * SCRIPT <name> ... ENDSCRIPT blocks, and within each block turns each
 * command (a token whose children are its args) into a gc_action_t. */
#include "script.h"
#include "sct.h"
#include <string.h>
#include <strings.h>

/* Collect all direct-child tokens of node idx into args[] (flat token list,
 * including multi-word values as separate tokens - the handler joins them). */
static int collect_args(const gc_sct_t *t, int idx, gc_action_t *act) {
    act->arg_count = 0;
    for (int c = t->nodes[idx].child; c >= 0 && act->arg_count < GC_SCRIPT_MAX_ARGS;
         c = t->nodes[c].next) {
        strncpy(act->args[act->arg_count], t->nodes[c].token, GC_SCRIPT_MAX_ARG_LEN - 1);
        act->args[act->arg_count][GC_SCRIPT_MAX_ARG_LEN - 1] = '\0';
        act->arg_count++;
    }
    return act->arg_count;
}

int script_db_parse(const char *data, size_t size, gc_script_db_t *db) {
    static gc_sct_t tree;
    int n = sct_parse(data, size, &tree);
    if (n < 0) return -1;
    db->script_count = 0;
    db->action_count = 0;

    /* Top-level token stream looks like: SCRIPT <name> ... ENDSCRIPT ...
     * where <name> and ENDSCRIPT are siblings of SCRIPT at indent 0, and the
     * commands are children (indent 1) of the <name> node. */
    for (int i = tree.root; i >= 0; i = tree.nodes[i].next) {
        if (strcasecmp(tree.nodes[i].token, "SCRIPT") != 0) continue;
        int name_node = tree.nodes[i].next;
        if (name_node < 0) continue;
        if (strcasecmp(tree.nodes[name_node].token, "ENDSCRIPT") == 0) continue;
        if (db->script_count >= GC_SCRIPT_MAX_SCRIPTS) return -1;
        gc_script_t *sc = &db->scripts[db->script_count];
        memset(sc, 0, sizeof *sc);
        strncpy(sc->name, tree.nodes[name_node].token, sizeof(sc->name) - 1);
        sc->first_action = db->action_count;
        /* commands = children of the name node */
        for (int c = tree.nodes[name_node].child; c >= 0; c = tree.nodes[c].next) {
            if (db->action_count >= GC_SCRIPT_MAX_ACTIONS) return -1;
            gc_action_t *act = &db->actions[db->action_count];
            memset(act, 0, sizeof *act);
            strncpy(act->command, tree.nodes[c].token, sizeof(act->command) - 1);
            act->line = tree.nodes[c].line;
            collect_args(&tree, c, act);
            db->action_count++;
            sc->action_count++;
        }
        db->script_count++;
    }
    return db->script_count;
}

int script_find(const gc_script_db_t *db, const char *name) {
    /* exact match first */
    for (int i = 0; i < db->script_count; i++)
        if (strcasecmp(db->scripts[i].name, name) == 0) return i;
    /* multi-word names are split into separate tokens by the tree parser, so
     * the stored name is just the first word; match on that prefix */
    for (int i = 0; i < db->script_count; i++) {
        size_t nl = strlen(db->scripts[i].name);
        if (nl > 0 && strncasecmp(db->scripts[i].name, name, nl) == 0 &&
            (name[nl] == '\0' || name[nl] == ' '))
            return i;
    }
    return -1;
}

int script_run(gc_script_db_t *db, const char *name, gc_action_handler fn, void *game) {
    int idx = script_find(db, name);
    if (idx < 0) return -1;
    gc_script_t *sc = &db->scripts[idx];
    for (int i = 0; i < sc->action_count; i++) {
        gc_action_t *act = &db->actions[sc->first_action + i];
        if (!fn(act, game)) return 0;
    }
    return 1;
}
