/* One adapter per ported routine, the recorded call's registers into the C function's arguments,
 * the call, and its register results checked. Most are generated from game.h's prototypes
 * (tools/gen_ports.py, build/ports_gen.inc), the ones that need more are written here, their
 * prototypes marked "manual". */
#include "game.h"
#include "ports.h"
#include "stubs.h"
#include "ports_gen.inc"

const Port ports[] = {
    PORTS_GEN
    { 0, NULL, NULL },
};

/* labels whose code the C has inside another routine's port, names.txt's inner labels */
const uint32_t inner_labels[] = { INNER_GEN 0 };
