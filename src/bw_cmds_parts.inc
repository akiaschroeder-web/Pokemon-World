// Black's script commands, split by area. bw_script.c includes this file four times, with one of
// BW_CMDS_ENUM (inside the wait enum), BW_CMDS_HELPERS (file scope, before Waiting()),
// BW_CMDS_WAITS (inside Waiting()'s switch) or BW_CMDS_CASES (inside Run()'s command switch)
// defined. Each part file guards its own sections with those macros.
#include "bw_cmds_a.inc"
#include "bw_cmds_b.inc"
#include "bw_cmds_c.inc"
#include "bw_cmds_d.inc"
#include "bw_cmds_e.inc"
#include "bw_cmds_f.inc"
#include "bw_cmds_g.inc"
#include "bw_cmds_h.inc"
#include "bw_cmds_i.inc"
