/* extern_c_block.hpp: an extern "C" block adds a level when it is opened
   outside any conditional, as any braced body does, and none when it is a
   guard opened inside one (ruled 2026.11.16) */

extern "C"
{
    int
    d_block_indented(
        int _a
    );
    int dj_block_indented_too;
}

extern "C"
{
int
d_block_flush(
    int _a
);
}

#if D_ENV_LANG_USING_CPP
extern "C" {
#endif

#if defined(D_GUARD_FIXTURE_FEATURE)
int dj_guard_featured;
#endif

int dj_guard_plain;

#if D_ENV_LANG_USING_CPP
}
#endif

// negative: the kit's own pair opens a guard, so what lies between keeps its
// column and is read as declarations
D_EXTERN_C_BEGIN

int
d_guard_kit(
    int _a
);

D_EXTERN_C_END

/*
d_guard_hook
  negative: a linkage before a definition opens no block, only the
function's body.
*/
extern "C"
int
d_guard_hook(
    int _a
)
{
    return _a;
}
