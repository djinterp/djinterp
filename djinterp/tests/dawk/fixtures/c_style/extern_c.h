/* extern_c.h: the linkage form the converted env headers use */
#ifndef D_EXTERN_C_FIXTURE
#define D_EXTERN_C_FIXTURE 1

#if D_ENV_LANG_USING_CPP
extern "C" {
#endif

int
d_extern_c_fixture(
    int _a
);

#if D_ENV_LANG_USING_CPP
}
#endif

D_EXTERN_C_BEGIN

// dj_extern_c_hidden
//   type: positive -- hides a struct, and D_EXTERN_C_BEGIN, on a line of its
//   own, is no part of it.
typedef struct dj_extern_c_shown dj_extern_c_hidden;

D_EXTERN_C_END


#endif  // D_EXTERN_C_FIXTURE
