/* guarded.h: layout under an include guard, and under a conditional */
#ifndef D_LAYOUT_GUARDED_FIXTURE
#define D_LAYOUT_GUARDED_FIXTURE 1

#ifdef __cplusplus
extern "C" {
#endif  // __cplusplus

// dj_guarded
//   struct: positive -- a member out of its column, under the guard alone.
struct dj_guarded
{
      int member;
};

#if D_LAYOUT_SOMETHING
// dj_conditional
//   struct: negative -- the same member, inside a conditional.
struct dj_conditional
{
      int member;
};
#endif

#ifdef __cplusplus
}
#endif  // __cplusplus

#endif  // D_LAYOUT_GUARDED_FIXTURE
