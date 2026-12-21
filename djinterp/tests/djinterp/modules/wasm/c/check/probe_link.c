/*******************************************************************************
* djinterp [wasm]                                                   probe_link.c
*
* A function nothing defines: with imports.txt as the link's allow-list, the
* link must fail, naming it, rather than make it an import no host has.
* libc.sh links this file and passes only when the link fails so.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/wasm/c/check/probe_link.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.18
*                                                            revised: 2026.12.21
*******************************************************************************/

// declared, and defined nowhere
int
d_probe_link_nowhere(
    int _value
);

int
main(void)
{
    return d_probe_link_nowhere(1);
}
