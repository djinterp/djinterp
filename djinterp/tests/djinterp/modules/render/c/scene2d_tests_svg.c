/*******************************************************************************
* djinterp [render]                                          scene2d_tests_svg.c
*
* The scenes' suite, block "svg": scenes written as SVG documents.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/render/c/scene2d_tests_svg.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "./scene2d_tests.h"  // corresponding header

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // NULL, size_t
#include <string.h>   // strcspn, strncmp, strstr
// tested
#include "../../../../../inc/djinterp/modules/render/c/scene2d_svg.h"  // d_scene2d_write_svg
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


/**
 * @brief What the names of a small program are called.
 *
 * @param[in] _names   its names, three of them.
 * @param[in] _number  which.
 * @return it, or NULL for another.
 */
static
const char*
d_internal_tests_scene2d_name(
    const void* _names,
    uint32_t    _number
)
{
    const char* const* const names = (const char* const*)_names;

    return (_number < 3u) ? names[_number] : NULL;
}

/*
d_tests_scene2d_svg_whole
  - what several items share is written once, first, and is there for each that
    uses it
  - as many groups end as begin
  - words are made safe for where they are, and the title is the document's
  - a document is a file of its own, or a part of a page
*/
bool
d_tests_scene2d_svg_whole(void)
{
    static struct dj_tests_scene2d_text text;
    struct dj_scene2d                   scene;  // filled before they are read
    struct dj_scene2d_svg_options       options;
    bool                                there = true;

    D_TEST_REQUIRE(d_tests_scene2d_every(&scene));
    D_TEST_EXPECT(d_scene2d_write_svg(&scene,
                                      NULL,
                                      d_tests_scene2d_sink(&text)));
    D_TEST_EXPECT(strncmp(text.text,
                          "<?xml",
                          5u) == 0);
    D_TEST_EXPECT(d_tests_scene2d_occurs(text.text,
                                         "<g") == d_tests_scene2d_occurs(
                                                      text.text,
                                                      "</g>"));
    D_TEST_EXPECT( (d_tests_scene2d_occurs(text.text,
                                           "<defs>") == 1u) &&
                   (d_tests_scene2d_occurs(text.text,
                                           "</defs>") == 1u) );
    D_TEST_EXPECT( (d_tests_scene2d_occurs(text.text,
                                           "<radialGradient") == 1u) &&
                   (d_tests_scene2d_occurs(text.text,
                                           "<linearGradient") == 1u) );
    D_TEST_EXPECT( (d_tests_scene2d_occurs(text.text,
                                           "<clipPath") == 2u) &&
                   (d_tests_scene2d_occurs(text.text,
                                           "<filter") == 1u) );
    D_TEST_EXPECT(strstr(text.text,
                         "stroke-dasharray=\"14 6 3 6\"") != NULL);
    D_TEST_EXPECT(strstr(text.text,
                         "href=\"data:image/png;base64,") != NULL);
    D_TEST_EXPECT( (strstr(text.text,
                           ">R&amp;D &lt;3</text>") != NULL) &&
                   (strstr(text.text,
                           "<title>every paint</title>") != NULL) );

    for (const char* at = strstr(text.text,
                                 "url(#"); at; at = strstr(at + 1,
                                                           "url(#"))
    {
        char         id[80] = "id=\"";
        const size_t size   = strcspn(at + 5,
                                      ")");

        D_TEST_REQUIRE(size < 60u);
        memcpy(id + 4,
               at + 5,
               size);
        id[size + 4u] = '"';
        id[size + 5u] = '\0';
        there         = ( (there) &&
                          (d_tests_scene2d_occurs(text.text,
                                                  id) == 1u) );
    }

    D_TEST_EXPECT(there);
    d_scene2d_svg_options_init(&options);
    options.standalone = false;
    options.prefix     = "second";
    D_TEST_EXPECT(d_scene2d_write_svg(&scene,
                                      &options,
                                      d_tests_scene2d_sink(&text)));
    D_TEST_EXPECT(strncmp(text.text,
                          "<svg",
                          4u) == 0);
    D_TEST_EXPECT( (strstr(text.text,
                           "url(#second") != NULL) &&
                   (strstr(text.text,
                           "url(#dj") == NULL) );
    d_scene2d_release(&scene);

    return true;
}

/*
d_tests_scene2d_svg_names
  - a number with no name is n and the number, and one its program does not name
    is not written
  - items say nothing where that is not asked
*/
bool
d_tests_scene2d_svg_names(void)
{
    static const char* const            NAMES[3] = { "", "lamp", "node.body" };
    static struct dj_tests_scene2d_text text;
    struct dj_scene2d                   scene;  // filled before they are read
    struct dj_scene2d_svg_options       options;
    struct dj_scene2d_item*             item     = NULL;

    d_scene2d_init(&scene);
    d_scene2d_set_view(&scene,
                       0.0,
                       0.0,
                       10.0,
                       10.0);
    item       = d_scene2d_rect(&scene,
                                0.0,
                                0.0,
                                5.0,
                                5.0,
                                0.0);
    item->ref  = 1u;
    item->role = 2u;
    item->key  = 77u;
    item->hit  = true;
    item->fill = d_tests_scene2d_paint(0x102030u);
    D_TEST_EXPECT(d_scene2d_finish(&scene));
    D_TEST_EXPECT(d_scene2d_write_svg(&scene,
                                      NULL,
                                      d_tests_scene2d_sink(&text)));
    D_TEST_EXPECT( (strstr(text.text,
                           "data-ref=\"n1\"") != NULL) &&
                   (strstr(text.text,
                           "data-role=\"n2\"") != NULL) );
    D_TEST_EXPECT( (strstr(text.text,
                           "data-key=\"n77\"") != NULL) &&
                   (strstr(text.text,
                           "data-hit=\"1\"") != NULL) );
    d_scene2d_svg_options_init(&options);
    options.name  = &d_internal_tests_scene2d_name;
    options.names = NAMES;
    D_TEST_EXPECT(d_scene2d_write_svg(&scene,
                                      &options,
                                      d_tests_scene2d_sink(&text)));
    D_TEST_EXPECT( (strstr(text.text,
                           "data-ref=\"lamp\"") != NULL) &&
                   (strstr(text.text,
                           "data-role=\"node.body\"") != NULL) );
    D_TEST_EXPECT(strstr(text.text,
                         "data-key") == NULL);
    options.data = false;
    D_TEST_EXPECT(d_scene2d_write_svg(&scene,
                                      &options,
                                      d_tests_scene2d_sink(&text)));
    D_TEST_EXPECT(strstr(text.text,
                         "data-") == NULL);
    d_scene2d_release(&scene);

    return true;
}

/*
d_tests_scene2d_svg_theme
  - only a colour that has a token, and only where that is asked
  - a token's dots are dashes in its variable, after what the program begins one
    with
  - a colour that is not opaque is a colour and how opaque it is
*/
bool
d_tests_scene2d_svg_theme(void)
{
    static const char* const            NAMES[3] = { "", "lamp", "node.body" };
    static struct dj_tests_scene2d_text text;
    struct dj_scene2d                   scene;  // filled before they are read
    struct dj_scene2d_svg_options       options;

    d_scene2d_init(&scene);
    d_scene2d_set_view(&scene,
                       0.0,
                       0.0,
                       10.0,
                       10.0);
    d_scene2d_rect(&scene,
                   0.0,
                   0.0,
                   5.0,
                   5.0,
                   0.0)->fill = d_scene2d_paint_solid(
                                    d_color_rgba_u8_from_rgb_hex(0x102030u),
                                    2u);
    d_scene2d_rect(&scene,
                   5.0,
                   0.0,
                   5.0,
                   5.0,
                   0.0)->fill = d_scene2d_paint_solid(d_color_rgba_u8_make(255u,
                                                                           0u,
                                                                           0u,
                                                                           51u),
                                                      0u);
    D_TEST_EXPECT(d_scene2d_finish(&scene));
    d_scene2d_svg_options_init(&options);
    options.name  = &d_internal_tests_scene2d_name;
    options.names = NAMES;
    D_TEST_EXPECT(d_scene2d_write_svg(&scene,
                                      &options,
                                      d_tests_scene2d_sink(&text)));
    D_TEST_EXPECT( (strstr(text.text,
                           "var(") == NULL) &&
                   (strstr(text.text,
                           "fill=\"#102030\"") != NULL) );
    D_TEST_EXPECT( (strstr(text.text,
                           "fill=\"#ff0000\"") != NULL) &&
                   (strstr(text.text,
                           "fill-opacity=\"0.2\"") != NULL) );
    options.themable  = true;
    options.variables = "my-";
    D_TEST_EXPECT(d_scene2d_write_svg(&scene,
                                      &options,
                                      d_tests_scene2d_sink(&text)));
    D_TEST_EXPECT(d_tests_scene2d_occurs(text.text,
                                         "var(--my-node-body, #102030)") == 1u);
    D_TEST_EXPECT(d_tests_scene2d_occurs(text.text,
                                         "var(") == 1u);
    D_TEST_EXPECT(d_scene2d_write_svg_variable(2u,
                                               &options,
                                               d_tests_scene2d_sink(&text)));
    D_TEST_EXPECT(strcmp(text.text,
                         "--my-node-body") == 0);
    d_scene2d_release(&scene);

    return true;
}

/*
d_tests_scene2d_svg_shapes
  - a box, a circle and a path by its data, their numbers to the decimals asked
    and no zeros after
  - a text's size, weight and anchor, only where they are not what is so anyway
  - a group's move, its transform and its opacity
*/
bool
d_tests_scene2d_svg_shapes(void)
{
    static struct dj_tests_scene2d_text text;
    struct dj_scene2d                   scene;  // filled before they are read
    struct dj_path2d                    path;
    struct dj_scene2d_item*             item = NULL;

    d_scene2d_init(&scene);
    d_scene2d_set_view(&scene,
                       -5.0,
                       0.0,
                       100.0,
                       50.5);
    d_scene2d_rect(&scene,
                   1.0,
                   2.25,
                   3.123456,
                   4.0,
                   1.5)->fill = d_tests_scene2d_paint(0x010203u);
    d_scene2d_circle(&scene, 7.0, 8.0, 9.0)->fill               =
        d_tests_scene2d_paint(0x010203u);
    d_path2d_init(&path);
    d_path2d_move_to(&path,
                     0.0,
                     0.0);
    d_path2d_line_to(&path,
                     10.0,
                     0.5);
    d_path2d_close(&path);
    item         = d_scene2d_path(&scene,
                                  &path);
    item->stroke = d_scene2d_stroke_round(d_tests_scene2d_paint(0x010203u),
                                          2.0);
    d_path2d_release(&path);
    item          = d_scene2d_begin(&scene,
                                    0u,
                                    10.0,
                                    20.0);
    item->opacity = 0.25;
    d_scene2d_transform(&scene,
                        item,
                        d_affine2d_make_scale(2.0,
                                              3.0));
    item       = d_scene2d_text(&scene,
                                5.0,
                                6.0,
                                "end",
                                3u,
                                12.5,
                                700,
                                D_SCENE2D_ANCHOR_END);
    item->fill = d_tests_scene2d_paint(0x010203u);
    d_scene2d_end(&scene);
    D_TEST_EXPECT(d_scene2d_finish(&scene));
    D_TEST_EXPECT(d_scene2d_write_svg(&scene,
                                      NULL,
                                      d_tests_scene2d_sink(&text)));
    D_TEST_EXPECT(strstr(text.text,
                         "viewBox=\"-5 0 100 50.5\"") != NULL);
    D_TEST_EXPECT(strstr(
        text.text,
        "<rect x=\"1\" y=\"2.25\" width=\"3.12\" height=\"4\" rx=\"1.5\"") !=
                  NULL);
    D_TEST_EXPECT(strstr(text.text,
                         "<circle cx=\"7\" cy=\"8\" r=\"9\"") != NULL);
    D_TEST_EXPECT(strstr(text.text,
                         "d=\"M0 0") != NULL);
    D_TEST_EXPECT( (strstr(text.text,
                           "stroke-linecap=\"round\"") != NULL) &&
                   (strstr(text.text,
                           "stroke-linejoin=\"round\"") != NULL) );
    D_TEST_EXPECT( (strstr(text.text,
                           "opacity=\"0.25\"") != NULL) &&
                   (strstr(text.text,
                           "translate(10 20)") != NULL) );
    D_TEST_EXPECT( (strstr(text.text,
                           "font-size=\"12.5\"") != NULL)   &&
                   (strstr(text.text,
                           "font-weight=\"700\"") != NULL)  &&
                   (strstr(text.text,
                           "text-anchor=\"end\"") != NULL) );
    d_scene2d_release(&scene);

    return true;
}
