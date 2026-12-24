/*******************************************************************************
* djinterp [tools]                                                  settings.cpp
*
* The settings registries, and settings files.
*   A sheet's settings are the model's, each given a write that takes a
* payload. The window's own are made here by a small factory per kind, from
* a function that reaches the field in the shell. One reach serves both
* directions: reading takes the field, writing assigns it, so the two
* cannot disagree on which field a path names.
*   A settings file is JSON: its format and version, then the window's own
* settings and a sheet's preferences, each an object of values by path -
* a flag as a boolean, a choice or an integer as a number, a real as a
* number, a colour as #RRGGBBAA and text as a string. Reading it gives back
* the payloads a "set" of each would post, so a file is applied exactly as
* the controls would apply it.
*
*
* requires:  C++17 <--> C++26
* path:      /src/ui/bitwisedom/settings.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.22
*******************************************************************************/
#include "../../../inc/ui/bitwisedom/settings.hpp"  // corresponding header

// std
#include <algorithm>  // std::clamp
#include <cmath>      // std::lround
#include <utility>    // std::move
// bitwisedom
#include "../../../inc/djinterp/tools/bitwisedom/json.hpp"  // DJsonValue
#include "../../../inc/ui/bitwisedom/elements.hpp"          // tab_row_places


namespace bitwisedom
{
namespace gui
{

namespace
{

using uxoxo::option_set;

/**
 * @brief The window's setting for one of the sheet model's settings.
 *
 * @param[in] _model  the model's setting, which lives as long as the program,
 *                    so the setting's write may keep a reference to it.
 * @return the setting.
 *
 * Given the write the window posts to: the payload's "value" - or, for a
 * colour, its "r", "g", "b" and "a" - in the form the model's write takes, each
 * part the payload leaves out the setting's own, as it was.
 */
DSetting
windowed(
    const DSheetSetting& _model
)
{
    DSetting made;

    made.path      = _model.path;
    made.label     = _model.label;
    made.kind      = _model.kind;
    made.low       = _model.low;
    made.high      = _model.high;
    made.choices   = _model.choices;
    made.help      = _model.help;
    made.read      = _model.read;
    made.read_text = _model.read_text;

    switch (_model.kind)
    {
        case DSettingKind::flag:
            made.write = [&_model](DSheet& _sheet, const option_set& _payload)
            {
                const bool held = (_model.read(_sheet) != 0.0);

                _model.write(_sheet,
                             _payload.as_bool("value",
                                              held) ? 1.0 : 0.0);
            };
            break;

        case DSettingKind::integer:
        case DSettingKind::choice:
            made.write = [&_model](DSheet& _sheet, const option_set& _payload)
            {
                const long held = std::lround(_model.read(_sheet));

                _model.write(_sheet,
                             static_cast<double>(
                                 _payload.as_long("value",
                                                  held)));
            };
            break;

        case DSettingKind::real:
            made.write = [&_model](DSheet& _sheet, const option_set& _payload)
            {
                _model.write(_sheet,
                             _payload.as_double("value",
                                                _model.read(_sheet)));
            };
            break;

        case DSettingKind::colour:
            made.write = [&_model](DSheet& _sheet, const option_set& _payload)
            {
                const DRgba held = static_cast<DRgba>(_model.read(_sheet));
                const DRgba made_colour =
                    make_rgba(static_cast<float>(_payload.as_double("r",
                                                                    channel(
                                                                        held,
                                                                        0))),
                              static_cast<float>(_payload.as_double("g",
                                                                    channel(
                                                                        held,
                                                                        1))),
                              static_cast<float>(_payload.as_double("b",
                                                                    channel(
                                                                        held,
                                                                        2))),
                              static_cast<float>(_payload.as_double("a",
                                                                    channel(
                                                                        held,
                                                                        3))));

                _model.write(_sheet,
                             static_cast<double>(made_colour));
            };
            break;

        case DSettingKind::text:
            made.write = [&_model](DSheet& _sheet, const option_set& _payload)
            {
                _model.write_text(_sheet,
                                  _payload.as_string("value",
                                                     _model.read_text(
                                                         _sheet)));
            };
            break;
    }

    return made;
}

/**
 * @brief The window's table of the sheet's settings: the model's, entry for
 *        entry, in its order.
 *
 * @return the table.
 */
std::vector<DSetting>
make_settings()
{
    std::vector<DSetting> out;

    // the model's entries live as long as the program, so a write may keep
    // a reference to its own
    for (const DSheetSetting& each : sheet_settings())
    {
        out.push_back(windowed(each));
    }

    return out;
}

}  // anonymous namespace

/*
settings
  Made once, on first use, and kept for the program's life.
*/
const std::vector<DSetting>&
settings()
{
    static const std::vector<DSetting> table = make_settings();

    return table;
}

/*
find_setting
  A search over the table, which is short.
*/
const DSetting*
find_setting(
    const std::string& _path
)
{
    for (const DSetting& each : settings())
    {
        if (each.path == _path)
        {
            return &each;
        }
    }

    return nullptr;
}

// ------------------------------------------------ the window's own settings

namespace
{

// ADD_KIND_NAMES / ADD_KIND_OF
//   constants: each kind a row may be added as, in ADD_KINDS's order: its
// name, and the kind "edit.add" takes for it.
const char* const ADD_KIND_NAMES[ADD_KINDS] = {
    "Bit", "Range", "Value in a range", "Literal", "Expression", "Macro",
    "Group" };
const int ADD_KIND_OF[ADD_KINDS] = { 0, 1, 2, 3, 4, 5, -1 };

/**
 * @brief One of the window's own settings, over a bool.
 *
 * @param[in] _path   its path, under ENVIRONMENT.
 * @param[in] _label  its label in the Options window.
 * @param[in] _help   its help, under the label.
 * @param[in] _reach  a callable that, given the window's state, returns a
 *                    reference to the bool.
 * @return the setting.
 */
template<typename Reach>
DEnvSetting
env_flag(
    const char* _path,
    const char* _label,
    const char* _help,
    Reach       _reach
)
{
    DEnvSetting made;
    made.path  = _path;
    made.label = _label;
    made.kind  = DSettingKind::flag;
    made.help  = _help;
    made.read  = [_reach](const DShellState& _shell)
    {
        return _reach(const_cast<DShellState&>(_shell)) ? 1.0 : 0.0;
    };
    made.write = [_reach](DShellState& _shell, const option_set& _payload)
    {
        bool& field = _reach(_shell);
        field = _payload.as_bool("value",
                                 field);
    };

    return made;
}

/**
 * @brief One of the window's own settings, over a small whole number held to
 *        its choices.
 *
 * @param[in] _path     its path, under ENVIRONMENT.
 * @param[in] _label    its label in the Options window.
 * @param[in] _choices  each choice's label, in order.
 * @param[in] _help     its help, under the label.
 * @param[in] _get      a callable that reads the setting from the window's
 *                      state, as its choice's index.
 * @param[in] _set      a callable that writes a choice's index to the window's
 *                      state; an index outside the choices is first taken as
 *                      the nearest end.
 * @return the setting.
 */
template<typename Get,
         typename Set>
DEnvSetting
env_choice(
    const char*              _path,
    const char*              _label,
    std::vector<std::string> _choices,
    const char*              _help,
    Get                      _get,
    Set                      _set
)
{
    DEnvSetting made;
    made.path    = _path;
    made.label   = _label;
    made.kind    = DSettingKind::choice;
    made.high    = static_cast<double>(_choices.size()) - 1.0;
    made.choices = std::move(_choices);
    made.help    = _help;
    made.read    = [_get](const DShellState& _shell)
    {
        return static_cast<double>(_get(_shell));
    };
    made.write   = [_set, count = made.choices.size()](
                       DShellState&      _shell,
                       const option_set& _payload)
    {
        const long index = std::clamp<long>(_payload.as_long("value",
                                                             0),
                                            0,
                                            static_cast<long>(count) - 1);

        _set(_shell,
             static_cast<int>(index));
    };

    return made;
}

/**
 * @brief The window's own settings, in the order the Options window lists them.
 *
 * @return the table.
 *
 * Long on purpose: a table of the settings, an entry each.
 */
std::vector<DEnvSetting>
make_environment()
{
    std::vector<DEnvSetting> out;
    std::vector<std::string> themes;
    std::vector<std::string> schemes;
    std::vector<std::string> kinds;

    // each theme's name
    for (int i = 0; i < THEME_COUNT; ++i)
    {
        themes.emplace_back(theme_name(i));
    }

    // each colour scheme's name
    for (int i = 0; i < SCHEME_COUNT; ++i)
    {
        schemes.emplace_back(scheme_name(i));
    }

    // each kind of row the split button can add
    for (const char* each : ADD_KIND_NAMES)
    {
        kinds.emplace_back(each);
    }

    out.push_back(env_choice("environment.theme",
                             "Theme",
                             themes,
                             "the window's theme: every sheet is drawn in it",
                             [](const DShellState& _shell)
                             {
                                 return _shell.theme;
                             },
                             [](DShellState& _shell,
                                int          _index)
                             {
                                 _shell.theme = _index;
                             }));
    out.push_back(env_choice(
        "environment.scheme",
        "Colour scheme",
        schemes,
        "the window's colours, and the palette rows take theirs from when "
        "they leave it to the scheme",
        [](const DShellState& _shell)
        {
            return _shell.scheme;
        },
        [](DShellState& _shell,
           int          _index)
        {
            _shell.scheme = _index;
        }));
    out.push_back(env_flag(
        "environment.restore",
        "Open where I left off",
        "the window opens as it was closed: its workspaces, every sheet in "
        "them - unsaved changes too - and how they were laid out",
        [](DShellState& _shell) -> bool&
        {
            return _shell.prefs.restore;
        }));
    out.push_back(env_choice(
        "environment.merged",
        "The symbols tree",
        { "in the grid's symbols column",
          "in a window of its own" },
        "the grid's symbols column is the tree: its groups open and close, "
        "and its rows drag and take children there. Its own window shows "
        "the tree beside the grid as well",
        [](const DShellState& _shell)
        {
            return _shell.prefs.merged ? 0 : 1;
        },
        [](DShellState& _shell,
           int          _index)
        {
            _shell.prefs.merged = (_index == 0);
        }));
    out.push_back(env_choice(
        "environment.add",
        "Add rows with",
        { "one button, and a menu of what to add",
          "a split button: what it shows, or another kind" },
        "how the window offers to add a row: a button whose menu lists what "
        "to add, or a button that adds the kind it shows beside an arrow "
        "that chooses another",
        [](const DShellState& _shell)
        {
            return static_cast<int>(_shell.prefs.add);
        },
        [](DShellState& _shell,
           int          _index)
        {
            _shell.prefs.add = static_cast<DAddStyle>(_index);
        }));
    out.push_back(env_choice(
        "environment.add_kind",
        "The split button adds",
        kinds,
        "what the split button adds until its arrow chooses another kind",
        [](const DShellState& _shell)
        {
            return _shell.prefs.add_kind;
        },
        [](DShellState& _shell,
           int          _index)
        {
            _shell.prefs.add_kind = _index;
        }));
    out.push_back(env_choice(
        "environment.child",
        "Under a group's rows",
        { "the Add child field, and a + for the Add node window",
          "the Add child field",
          "a + for the Add node window" },
        "what ends a group's or a range's rows, to add one more: a field "
        "where a name typed is a bit, and a + that opens the Add node "
        "window, where any kind of row is made in full",
        [](const DShellState& _shell)
        {
            return static_cast<int>(_shell.prefs.child);
        },
        [](DShellState& _shell,
           int          _index)
        {
            _shell.prefs.child = static_cast<DChildOffer>(_index);
        }));
    out.push_back(env_flag(
        "environment.child_fill",
        "The Add child field fills its column",
        "the field reaches the column's right edge; off, it is as wide as "
        "what it holds",
        [](DShellState& _shell) -> bool&
        {
            return _shell.prefs.child_fill;
        }));
    out.push_back(env_choice(
        "environment.tabs_over",
        "The sheets' tabs run over",
        { "every column",
          "the bits",
          "the symbols column",
          "the value column" },
        (tab_row_places() >= 1)
            ? "the row of a sheet's tabs: across the whole width, as it "
              "always was; or over one of the sheet's columns, as Visual "
              "Studio's code tabs run over the code - the rest of the row "
              "the grid's, up to the window's top. A column hidden is "
              "every column"
            : "the row of a sheet's tabs: across the whole width, whatever "
              "this says, with the Dear ImGui this window was built with",
        [](const DShellState& _shell)
        {
            return static_cast<int>(_shell.prefs.tabs_over);
        },
        [](DShellState& _shell,
           int          _index)
        {
            _shell.prefs.tabs_over = static_cast<DTabRow>(_index);
        }));
    out.push_back(env_choice(
        "environment.tabs_align",
        "The sheets' tabs keep to",
        { "the left",
          "the right" },
        (tab_row_places() >= 2)
            ? "which end of what they run over the sheets' tabs keep to"
            : "which end of what they run over the sheets' tabs keep to: "
              "the left, whatever this says, with the Dear ImGui this "
              "window was built with",
        [](const DShellState& _shell)
        {
            return _shell.prefs.tabs_right ? 1 : 0;
        },
        [](DShellState& _shell,
           int          _index)
        {
            _shell.prefs.tabs_right = (_index == 1);
        }));
    out.push_back(env_choice(
        "environment.node_as",
        "The Add node window opens",
        { "as a tab, among the sheets",
          "as a window of its own" },
        "where the + under a group's rows, and Edit > Add node, open the "
        "Add node window",
        [](const DShellState& _shell)
        {
            return static_cast<int>(_shell.prefs.node_as);
        },
        [](DShellState& _shell,
           int          _index)
        {
            _shell.prefs.node_as = static_cast<DNodeWindow>(_index);
        }));
    out.push_back(env_choice(
        "environment.new_colour",
        "New rows' colour",
        { "none: their bits drawn plain",
          "each its own, from the palette",
          "the colour below, every one alike" },
        "the colour a row takes when it is added, until the inspector gives "
        "it another",
        [](const DShellState& _shell)
        {
            return static_cast<int>(_shell.prefs.colour);
        },
        [](DShellState& _shell,
           int          _index)
        {
            _shell.prefs.colour = static_cast<DNewColour>(_index);
        }));

    DEnvSetting rgba_setting;
    rgba_setting.path  = "environment.new_rgba";
    rgba_setting.label = "Colour for new rows";
    rgba_setting.kind  = DSettingKind::colour;
    rgba_setting.help  = "the colour every new row takes, when new rows "
                         "take the colour below";
    rgba_setting.read  = [](const DShellState& _shell)
    {
        return static_cast<double>(_shell.prefs.colour_rgba);
    };
    rgba_setting.write = [](DShellState&      _shell,
                            const option_set& _payload)
    {
        DRgba&      field = _shell.prefs.colour_rgba;
        const float red   =
            static_cast<float>(_payload.as_double("r",
                                                  channel(field,
                                                          0)));
        const float green =
            static_cast<float>(_payload.as_double("g",
                                                  channel(field,
                                                          1)));
        const float blue  =
            static_cast<float>(_payload.as_double("b",
                                                  channel(field,
                                                          2)));
        const float alpha =
            static_cast<float>(_payload.as_double("a",
                                                  channel(field,
                                                          3)));

        field = make_rgba(red,
                          green,
                          blue,
                          alpha);

        // a colour with no alpha would be no colour at all
        if (channel(field,
                    3) <= 0.0f)
        {
            field = with_alpha(field,
                               1.0f);
        }
    };

    out.push_back(std::move(rgba_setting));

    return out;
}

/**
 * @brief A packed colour as the payload a colour field posts.
 *
 * @param[in] _colour  the colour.
 * @return its "r", "g", "b" and "a", each from 0 to 1.
 */
option_set
colour_payload(
    DRgba _colour
)
{
    option_set made;

    made.set("r",
             static_cast<double>(channel(_colour,
                                         0)));
    made.set("g",
             static_cast<double>(channel(_colour,
                                         1)));
    made.set("b",
             static_cast<double>(channel(_colour,
                                         2)));
    made.set("a",
             static_cast<double>(channel(_colour,
                                         3)));

    return made;
}

/**
 * @brief A setting's value, read as a number, as a settings file writes it.
 *
 * @param[in] _kind   the setting's kind.
 * @param[in] _value  its value, as the setting's read returns it.
 * @return a boolean for a flag; a whole number for an integer or a choice; a
 *         number for a real; a colour's text for a colour; null for text, which
 *         a setting's read cannot give as a number.
 */
DJsonValue
json_of(
    DSettingKind _kind,
    double       _value
)
{
    switch (_kind)
    {
        case DSettingKind::flag:
            return DJsonValue::boolean(_value != 0.0);

        case DSettingKind::integer:
        case DSettingKind::choice:
            return DJsonValue::number(static_cast<DI64>(std::lround(_value)));

        case DSettingKind::real:
            return DJsonValue::real(_value);

        case DSettingKind::colour:
            return DJsonValue::string(rgba_text(static_cast<DRgba>(_value)));

        case DSettingKind::text:
            break;
    }

    return DJsonValue();
}

/**
 * @brief A value a settings file holds, as the payload a "set" of a setting of
 *        that kind posts.
 *
 * @param[in]  _kind     the setting's kind.
 * @param[in]  _value    the file's value.
 * @param[out] _payload  the payload, its "value" - or, for a colour, its "r",
 *                       "g", "b" and "a"; left as it was when the value is of
 *                       another kind.
 * @return `true` if the value is of the setting's kind.
 */
bool
payload_of(
    DSettingKind      _kind,
    const DJsonValue& _value,
    option_set&       _payload
)
{
    switch (_kind)
    {
        case DSettingKind::flag:
            if (_value.type != DJsonType::boolean)
            {
                return false;
            }

            _payload.set("value",
                         _value.flag);

            return true;

        case DSettingKind::integer:
        case DSettingKind::choice:
            if (_value.type != DJsonType::number)
            {
                return false;
            }

            _payload.set("value",
                         static_cast<long>(_value.as_int(0)));

            return true;

        case DSettingKind::real:
            if (_value.type != DJsonType::number)
            {
                return false;
            }

            _payload.set("value",
                         _value.as_real(0.0));

            return true;

        case DSettingKind::colour:
        {
            DRgba colour = 0;

            if ( (_value.type != DJsonType::string) ||
                 (!parse_rgba(_value.as_string(""),
                              colour)) )
            {
                return false;
            }

            _payload = colour_payload(colour);

            return true;
        }

        case DSettingKind::text:
            if (_value.type != DJsonType::string)
            {
                return false;
            }

            _payload.set("value",
                         _value.as_string(""));

            return true;
    }

    return false;
}

}  // anonymous namespace

/*
add_kind_name
  An index outside ADD_KINDS is clamped to its nearest end.
*/
const char*
add_kind_name(
    int _index
)
{
    return ADD_KIND_NAMES[std::clamp(_index,
                                     0,
                                     ADD_KINDS - 1)];
}

/*
add_kind_of
  An index outside ADD_KINDS is clamped to its nearest end.
*/
int
add_kind_of(
    int _index
)
{
    return ADD_KIND_OF[std::clamp(_index,
                                  0,
                                  ADD_KINDS - 1)];
}

/*
environment_settings
  Made once, on first use, and kept for the program's life.
*/
const std::vector<DEnvSetting>&
environment_settings()
{
    static const std::vector<DEnvSetting> table = make_environment();

    return table;
}

/*
find_env_setting
  A search over the table, which is short.
*/
const DEnvSetting*
find_env_setting(
    const std::string& _path
)
{
    for (const DEnvSetting& each : environment_settings())
    {
        if (each.path == _path)
        {
            return &each;
        }
    }

    return nullptr;
}

/*
is_environment
  By the path's first part, ENVIRONMENT.
*/
bool
is_environment(
    const std::string& _path
)
{
    const std::string head = ENVIRONMENT;

    return (_path.compare(0,
                          head.size(),
                          head) == 0);
}

/*
is_preference
  By the setting's path, as the sheet's own settings decide it.
*/
bool
is_preference(
    const DSetting& _setting
)
{
    return bitwisedom::is_preference(_setting.path);
}

/*
write_settings
  The window's own settings, each by its path under "environment", and the
sheet's preferences under "sheet": what the sheet holds that is its content is
left out.
*/
std::string
write_settings(
    const DShellState& _shell,
    const DSheet&      _sheet
)
{
    DJsonValue root        = DJsonValue::object();
    DJsonValue environment = DJsonValue::object();
    DJsonValue own         = DJsonValue::object();

    root.set("format",
             DJsonValue::string(SETTINGS_FORMAT));
    root.set("version",
             DJsonValue::number(SETTINGS_VERSION));

    for (const DEnvSetting& each : environment_settings())
    {
        environment.set(each.path,
                        json_of(each.kind,
                                each.read(_shell)));
    }

    for (const DSetting& each : settings())
    {
        if (!is_preference(each))
        {
            continue;
        }

        own.set(each.path,
                (each.kind == DSettingKind::text)
                    ? DJsonValue::string(each.read_text(_sheet))
                    : json_of(each.kind,
                              each.read(_sheet)));
    }

    root.set("environment",
             std::move(environment));
    root.set("sheet",
             std::move(own));

    return write_json(root) + "\n";
}

/*
read_settings
  A file that is not JSON, that does not call itself a settings file, or that a
newer bitwisedom wrote, is refused with why. Each value is returned by its path,
for the caller to apply.
*/
bool
read_settings(
    const std::string&          _text,
    std::vector<DSettingValue>& _values,
    std::string&                _error
)
{
    DJsonValue root;

    _values.clear();

    if (!parse_json(_text,
                    root,
                    _error))
    {
        return false;
    }

    if ( (root.type != DJsonType::object)  ||
         (root.find("format") == nullptr)  ||
         (root.find("format")->as_string("") != SETTINGS_FORMAT) )
    {
        _error = "not a bitwisedom settings file";

        return false;
    }

    const DJsonValue* version = root.find("version");

    if ( (version != nullptr) &&
         (version->as_int(0) > SETTINGS_VERSION) )
    {
        _error = "a settings file from a newer bitwisedom";

        return false;
    }

    const DJsonValue* environment = root.find("environment");
    const DJsonValue* own         = root.find("sheet");

    if ( (environment != nullptr) &&
         (environment->type == DJsonType::object) )
    {
        for (const DJsonMember& each : environment->members)
        {
            const DEnvSetting* found = find_env_setting(each.key);
            DSettingValue      made;

            made.path = each.key;

            if ( (found != nullptr) &&
                 (payload_of(found->kind,
                             each.value,
                             made.payload)) )
            {
                _values.push_back(std::move(made));
            }
        }
    }

    if ( (own != nullptr) &&
         (own->type == DJsonType::object) )
    {
        for (const DJsonMember& each : own->members)
        {
            const DSetting* found = find_setting(each.key);
            DSettingValue   made;

            made.path = each.key;

            if ( (found != nullptr)       &&
                 (is_preference(*found))  &&
                 (payload_of(found->kind,
                             each.value,
                             made.payload)) )
            {
                _values.push_back(std::move(made));
            }
        }
    }

    return true;
}

}  // namespace gui
}  // namespace bitwisedom
