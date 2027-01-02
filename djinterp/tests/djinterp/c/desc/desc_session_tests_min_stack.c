/*******************************************************************************
* djinterp [desc]                                 desc_session_tests_min_stack.c
*
*   A min_stack spoken to in words, tested: a conversation of commands,
* questions and descriptions, with its refusals and suggestions, in the default
* style and with echo; sums, pushed as their values and counted; the stack
* named, its name a live word that comes and goes; a construction preferred;
* each way to say a thing answered as one; every reply read back to the term it
* was written from; and every shape it does not handle refused, never done.
*
*
* requires:  C17
* path:      /tests/djinterp/c/desc/desc_session_tests_min_stack.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "./desc_session_tests.h"  // corresponding header
// std
#include <stddef.h>  // NULL, size_t
#include <string.h>  // memcpy, memset, strcmp, strlen
// djinterp
#include "../../../../inc/djinterp/c/desc/desc_en.h"  // English
#include "../../../../inc/djinterp/c/desc/desc_fr.h"  // French
#include "../../../../inc/djinterp/c/container/stack/min_stack_desc.h"  // the stack
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t


//==============================================================================
// 1.  CONVERSATIONS
//==============================================================================

struct dj_tests_desc_exchange
{
    const char* said;
    const char* replied;   // lines joined by '\n'
};

static const struct dj_tests_desc_exchange dj_internal_tests_desc_talk[] =
{
    { "describe the stack",       "The stack is empty." },
    { "push 5",                   "I pushed 5; 5 is on top." },
    { "push 3, 8 and 13",         "I pushed 3, 8, and 13; 13 is on top." },
    { "what is on top?",          "13 is on top." },
    { "how many numbers are on the stack?",
                                  "The stack holds four numbers." },
    { "is the stack empty?",      "No, the stack is not empty." },
    { "is the stack not empty?",  "No, the stack is not empty." },
    { "is 8 on the stack?",       "Yes, the stack holds 8." },
    { "is 9 on the stack?",       "No, the stack does not hold 9." },
    { "describe the stack",       "The stack holds four numbers: 13, 8, 3, "
                                  "and 5; 13 is on top." },
    { "pop",                      "I popped 13; 8 is on top." },
    { "pop two numbers",          "I popped 8 and 3; 5 is on top." },
    { "what is on the stack?",    "The stack holds one number: 5." },
    { "psh 5",                    "I don't know the word 'psh'.\n"
                                  "Did you mean: push 5?" },
    { "pop 2 nubmers",            "I don't know the word 'nubmers'.\n"
                                  "Did you mean: pop 2 numbers?" },
    { "is the stack emty?",       "I don't know the word 'emty'.\n"
                                  "Did you mean: is the stack empty?" },
    { "push the frobnicator",     "I don't know the word 'frobnicator'." },
    { "push 3; pop",              "I pushed 3; 3 is on top.\n"
                                  "I popped 3; 5 is on top." },
    { "push 1, push 2, and pop 2 numbers",
                                  "I pushed 1; 1 is on top.\n"
                                  "I pushed 2; 2 is on top.\n"
                                  "I popped 2 and 1; 5 is on top." },
    { "please push 1.5",          "I pushed 1.5; 1.5 is on top." },
    { "pop 9 numbers",            "The stack holds two numbers." },
    { "pop 2",                    "A stack pops from its top; say how many: "
                                  "pop 2 numbers." },
    { "clear the stack",          "I cleared the stack; it is empty." },
    { "pop",                      "The stack is empty. There is nothing to "
                                  "pop." },
    { "is the stack empty?",      "Yes, the stack is empty." },
    { "is the stack not empty?",  "Yes, the stack is empty." },
    { "isn't the stack empty?",   "Yes, the stack is empty." },
    { "pop; push 1",              "The stack is empty. There is nothing to "
                                  "pop. I did none of it." },
    { "push 1, then pop",         "I pushed 1; 1 is on top.\n"
                                  "I popped 1; the stack is empty." },
    { "push -3 and 4",            "I pushed -3 and 4; 4 is on top." },
    { "is -3 on the stack?",      "Yes, the stack holds -3." },
    { "pop -1 numbers",           "I pop a whole number of numbers, at least "
                                  "one." },
    { NULL, NULL }
};

static const struct dj_tests_desc_exchange dj_internal_tests_desc_echoed[] =
{
    { "push twenty-one",          "I pushed twenty-one; twenty-one is on "
                                  "top." },
    { "push 3, 8 and 13",         "I pushed 3, 8 and 13; 13 is on top." },
    { "Push 1,234 onto the stack.",
                                  "I pushed 1,234; 1,234 is on top." },
    { "how many numbers are there?",
                                  "The stack holds five numbers." },
    { "what is on top?",          "1,234 is on top." },
    { "pop 2 numbers",            "I popped 1,234 and 13; 8 is on top." },
    { "how many numbers are on the stack?",
                                  "The stack holds 3 numbers." },
    { "push seven",               "I pushed seven; seven is on top." },
    { NULL, NULL }
};

// sums (desc_calc.h): pushed as their values, said back as desc says them;
// refused where they have no value a stack holds; asked about; counted
static const struct dj_tests_desc_exchange dj_internal_tests_desc_sums[] =
{
    { "push 2 plus 3",            "I pushed 2 plus 3; 5 is on top." },
    { "push 2 plus 3 times 4",    "I pushed 2 plus the product of 3 and 4; "
                                  "14 is on top." },
    { "push the sum of 3, 4 and 5",
                                  "I pushed the sum of 3, 4, and 5; 12 is "
                                  "on top." },
    { "push 10 divided by 4",     "I pushed 10 divided by 4; 2.5 is on "
                                  "top." },
    { "push 1 divided by 3",      "1 divided by 3 has no exact value, and a "
                                  "stack of numbers holds exact numbers "
                                  "only." },
    { "push 1 divided by 0",      "1 divided by 0 has no value: it divides "
                                  "by 0." },
    { "push 1234567891 times 9876543211",
                                  "1,234,567,891 times 9,876,543,211 needs "
                                  "more digits than a number holds: 18 at "
                                  "most." },
    { "is 2 plus 3 on the stack?",
                                  "Yes, the stack holds 2 plus 3." },
    { "is 1 divided by 3 on the stack?",
                                  "No, the stack does not hold 1 divided by "
                                  "3." },
    { "pop 2 plus 1 numbers",     "I popped 2.5, 12, and 14; 5 is on top." },
    { "pop 1 divided by 3 numbers",
                                  "I pop a whole number of numbers, at "
                                  "least one." },
    { "push minus 5",             "I pushed -5; -5 is on top." },
    { "push 2 + 2",               "I pushed 2 plus 2; 4 is on top." },
    { NULL, NULL }
};

// the stack named: its name a word only while it is the stack's
static const struct dj_tests_desc_exchange dj_internal_tests_desc_named[] =
{
    { "push 5 onto todo",         "I don't know the word 'todo'." },
    { "call the stack todo",      "I called the stack todo." },
    { "push 3 onto todo",         "I pushed 3; 3 is on top." },
    { "what is on todo?",         "The stack holds one number: 3." },
    { "push 4 onto tood",         "I don't know the word 'tood'.\n"
                                  "Did you mean: push 4 onto todo?" },
    { "is todo empty?",           "No, the stack is not empty." },
    { "call the stack",           "Call it what? Say a name: call the stack "
                                  "todo." },
    { "call the stack top",       "I know 'top' as a word already; call the "
                                  "stack something that is not one." },
    { "call 5 todo",              "I know one stack: say the stack." },
    { "call it scratchpad",       "I called the stack scratchpad." },
    { "push 1 onto todo",         "I don't know the word 'todo'." },
    { "push 1 onto scratchpad",   "I pushed 1; 1 is on top." },
    { "name the stack ToDo",      "I called the stack ToDo." },
    { "call the stack todo",      "I called the stack todo." },
    { "describe todo",            "The stack holds two numbers: 1 and 3; 1 "
                                  "is on top." },
    // a name with a capital past ASCII, read in either case; a word one
    // letter from it, by characters, not bytes, suggests it
    { "call the stack \xC3\x89lan", "I called the stack \xC3\x89lan." },
    { "push 2 onto \xC3\xA9lan",     "I pushed 2; 2 is on top." },
    { "push 4 onto \xC3\xA9lam",     "I don't know the word '\xC3\xA9lam'.\n"
                                     "Did you mean: push 4 onto \xC3\x89lan?" },
    { "call the frobnicator box", "I don't know the word 'frobnicator'." },
    { NULL, NULL }
};

// D_TESTS_DESC_CAN_SAY
//   constant: what the stack says it can say, its answer to a question it
// does not handle.
#define D_TESTS_DESC_CAN_SAY   "I can say what is on top, how many numbers " \
                               "are on the stack, whether it is empty, " \
                               "whether a number is on it, and how its top " \
                               "compares with a number."

// D_TESTS_DESC_NOW
//   constant: the stack's answer to a question of another time.
#define D_TESTS_DESC_NOW "I can say only how the stack is now."

// T7's safety probes (bindings.html): every wrapped or marked shape
// the stack does not handle is refused, or is not its own, and none is done
// or answered as if it were not there (M1, M2); a sequence with one command
// the stack can't do is refused whole, none of it done (L28 A); the stack is
// the same after
static const struct dj_tests_desc_exchange dj_internal_tests_desc_probes[] =
{
    { "push 3 and 5",             "I pushed 3 and 5; 5 is on top." },
    // a command not to do a thing is refused, and one with a condition done
    // only where it holds (DS114 A): their exchanges'
    { "do not pop",               "I keep no rule not to do a thing; I do "
                                  "what I am told, when I am told." },
    { "if the stack is empty, push 1",
                                  "No, the stack is not empty.\n"
                                  "I did nothing." },
    { "push 7 and open the file", "Open the file. That is not for the "
                                  "stack, so I did none of it." },
    { "push 7; pop 9 numbers",    "Pop nine numbers. By then the stack would "
                                  "hold too few for that, so I did none of "
                                  "it." },
    { "push the file and pop",    "A stack of numbers takes numbers only. I "
                                  "did none of it." },
    { "push 7 and clear the stack twice",
                                  "I do that once, now; say it without "
                                  "'twice'. I did none of it." },
    { "push 1; push 2; push 3; push 4; push 5; push 6; push 7; push 8; push 9",
                                  "I do at most 8 things at a time, so I did "
                                  "none of it." },
    { "was the stack empty?",     D_TESTS_DESC_NOW },
    { "was the stack not empty?", D_TESTS_DESC_NOW },
    { "will the stack be empty?", D_TESTS_DESC_NOW },
    { "what will be on top?",     D_TESTS_DESC_NOW },
    { "how many numbers will be on the stack?",
                                  D_TESTS_DESC_NOW },
    { "was 5 on the stack?",      D_TESTS_DESC_NOW },
    { "what was on top?",         D_TESTS_DESC_NOW },
    { "how many numbers were on the stack?",
                                  D_TESTS_DESC_NOW },
    { "how many numbers were there?",
                                  D_TESTS_DESC_NOW },
    { "is the program running?",  D_TESTS_DESC_CAN_SAY },
    { "was the stack cleared?",   D_TESTS_DESC_CAN_SAY },
    { "is 5 not on the stack?",   "Yes, the stack holds 5." },
    { "is the big stack empty?",  D_TESTS_DESC_CAN_SAY },
    { "is my stack empty?",       D_TESTS_DESC_CAN_SAY },
    { "is the stack very empty?", D_TESTS_DESC_CAN_SAY },
    { "does the stack hold the file?",
                                  D_TESTS_DESC_CAN_SAY },
    { "where is the stack?",      D_TESTS_DESC_CAN_SAY },
    { "the stack is always empty",
                                  "Tell me what to do with the stack, or ask "
                                  "me about it." },
    // a push or a pop told how many times is done (DS118 A): its
    // exchanges'; a clear is done once
    { "clear the stack twice",    "I do that once, now; say it without "
                                  "'twice'." },
    { "describe the stack carefully",
                                  "I do that once, now; say it without "
                                  "'carefully'." },
    { "pop 2 numbers from the list",
                                  "I know one stack: say the stack." },
    { "describe the stack",       "The stack holds two numbers: 5 and 3; 5 "
                                  "is on top." },
    { "what is on top of the stack?",
                                  "5 is on top." },
    { "pop now",                  "I popped 5; 3 is on top." },
    { "pop a number from the stack",
                                  "I popped 3; the stack is empty." },
    { NULL, NULL }
};

// the top compared with a number or a sum (DS64 A): yes or no, said back
// in the words desc writes; an empty stack says so; a sum with no value, and
// what is no number, refused. "greater than" and "between" read as the
// relation first (DS66 A), so the sum's own why is the one said
static const struct dj_tests_desc_exchange dj_internal_tests_desc_compared[] =
{
    { "is the top greater than 5?",
                                  "The stack is empty." },
    { "push 3, 8 and 13",         "I pushed 3, 8, and 13; 13 is on top." },
    { "is the top greater than 5?",
                                  "Yes, the top is greater than 5." },
    { "is the top less than 5?",  "No, the top is not less than 5." },
    { "is the top at least 13?",  "Yes, the top is at least 13." },
    { "is the top at most 12?",   "No, the top is not at most 12." },
    { "is the top equal to 13?",  "Yes, 13 is on top." },
    { "is the top more than 20?", "No, the top is not greater than 20." },
    { "is the top fewer than 20?",
                                  "Yes, the top is less than 20." },
    { "is the top between 10 and 20?",
                                  "Yes, the top is between 10 and 20." },
    { "is the top between 20 and 13?",
                                  "Yes, the top is between 20 and 13." },
    { "is the top between 1 and 5?",
                                  "No, the top is not between 1 and 5." },
    { "is the top greater than 2 plus 3?",
                                  "Yes, the top is greater than 2 plus 3." },
    { "is the top of the stack less than 13.5?",
                                  "Yes, the top is less than 13.5." },
    { "is the top greater than 1 divided by 0?",
                                  "1 divided by 0 has no value: it divides "
                                  "by 0." },
    { "is the top greater than the file?",
                                  D_TESTS_DESC_CAN_SAY },
    { "is the top bigger than 5?",
                                  "Yes, the top is greater than 5." },
    { "push minus 2.5",           "I pushed -2.5; -2.5 is on top." },
    { "is the top less than minus 2.49?",
                                  "Yes, the top is less than -2.49." },
    { "is the top at least minus 2.5?",
                                  "Yes, the top is at least -2.5." },
    { NULL, NULL }
};

// how many, how big, what is on top and whether it holds a number, asked
// the ways English asks them (DS88 A, DS89 A, DS90 A): how many alone, an
// element as an item, the stack's size as how many it holds, "in" as "on",
// non-empty as not empty, and hold, have and contain; what is not the stack
// refused; a greeting and a farewell, as thanks, not the stack's, for a
// receiver of the program's to answer
static const struct dj_tests_desc_exchange dj_internal_tests_desc_asked[] =
{
    { "hello",                    "Nothing here is for the stack." },
    { "how many?",                "The stack is empty." },
    { "how big is the stack?",    "The stack is empty." },
    { "is the stack non-empty?",  "No, the stack is empty." },
    { "what number is on top?",   "The stack is empty." },
    { "push 3, 8 and 13",         "I pushed 3, 8, and 13; 13 is on top." },
    { "how many?",                "The stack holds three numbers." },
    { "how many are on the stack?",
                                  "The stack holds three numbers." },
    { "how many elements are in the stack?",
                                  "The stack holds three numbers." },
    { "how many numbers does the stack hold?",
                                  "The stack holds three numbers." },
    { "how many does it have?",   "The stack holds three numbers." },
    { "what size is the stack?",  "The stack holds three numbers." },
    { "what is the size of the stack?",
                                  "The stack holds three numbers." },
    { "what is the depth of the stack?",
                                  "The stack holds three numbers." },
    { "what is its length?",      "The stack holds three numbers." },
    { "how large is the stack?",  "The stack holds three numbers." },
    { "how tall is it?",          "The stack holds three numbers." },
    { "what number is on top of the stack?",
                                  "13 is on top." },
    { "which number is on top?",  "13 is on top." },
    { "what is the top of the stack?",
                                  "13 is on top." },
    { "what is in the stack?",    "The stack holds three numbers: 13, 8, and "
                                  "3; 13 is on top." },
    { "is 8 in the stack?",       "Yes, the stack holds 8." },
    { "is 9 in the stack?",       "No, the stack does not hold 9." },
    { "is the stack non-empty?",  "Yes, the stack is not empty." },
    { "is it not non-empty?",     "Yes, the stack is not empty." },
    { "does the stack hold 8?",   "Yes, the stack holds 8." },
    { "does it contain 9?",       "No, the stack does not hold 9." },
    { "does the stack have 5 plus 3?",
                                  "Yes, the stack holds 5 plus 3." },
    { "how many are on top?",     D_TESTS_DESC_CAN_SAY },
    { "how big is the top?",      D_TESTS_DESC_CAN_SAY },
    { "is 8 in the top?",         D_TESTS_DESC_CAN_SAY },
    { "what size is the file?",   D_TESTS_DESC_CAN_SAY },
    { "does the file hold 8?",    D_TESTS_DESC_CAN_SAY },
    { "how full is the stack?",   "The stack holds three numbers." },
    { "pop two elements",         "I popped 13 and 8; 3 is on top." },
    { "goodbye",                  "Nothing here is for the stack." },
    { NULL, NULL }
};

// the stack's size and top asked by its possessive, by a pronoun after "of"
// or after be, and "nonempty" as one word (DS91 A); another's possessive,
// and its top asked with "of" too, refused
static const struct dj_tests_desc_exchange dj_internal_tests_desc_owned[] =
{
    { "is the stack nonempty?",   "No, the stack is empty." },
    { "push 3, 8 and 13",         "I pushed 3, 8, and 13; 13 is on top." },
    { "what is the stack's size?",
                                  "The stack holds three numbers." },
    { "what size is it?",         "The stack holds three numbers." },
    { "what is the length of it?",
                                  "The stack holds three numbers." },
    { "what is the stack's top?", "13 is on top." },
    { "what is the top of it?",   "13 is on top." },
    { "is it nonempty?",          "Yes, the stack is not empty." },
    { "call the stack todo",      "I called the stack todo." },
    { "what is todo's size?",     "The stack holds three numbers." },
    { "what is todo's top?",      "13 is on top." },
    { "what is the file's size?", D_TESTS_DESC_CAN_SAY },
    { "what is the stack's top of the stack?",
                                  D_TESTS_DESC_CAN_SAY },
    { NULL, NULL }
};

// the stack's other words for what it does, and requests asked politely
// (DS98 A): everyday sentences the stack refused before, each answered;
// "pop two" still asks how many
static const struct dj_tests_desc_exchange dj_internal_tests_desc_other[] =
{
    { "add 5 to the stack",       "I pushed 5; 5 is on top." },
    { "add 6",                    "I pushed 6; 6 is on top." },
    { "put 7 on the stack",       "I pushed 7; 7 is on top." },
    { "put 8 on top",             "I pushed 8; 8 is on top." },
    { "place 9 on top of the stack",
                                  "I pushed 9; 9 is on top." },
    { "insert 10 into the stack", "I pushed 10; 10 is on top." },
    { "how many things are on the stack?",
                                  "The stack holds six numbers." },
    { "how full is the stack?",   "The stack holds six numbers." },
    { "count the elements",       "The stack holds six numbers." },
    { "count them",               "The stack holds six numbers." },
    { "what is at the top of the stack?",
                                  "10 is on top." },
    { "peek at the top",          "10 is on top." },
    { "is anything on the stack?",
                                  "Yes, the stack is not empty." },
    { "is there anything in the stack?",
                                  "Yes, the stack is not empty." },
    { "are there numbers on the stack?",
                                  "Yes, the stack is not empty." },
    { "does the stack have any elements?",
                                  "Yes, the stack is not empty." },
    { "is 5 one of the numbers?", "Yes, the stack holds 5." },
    { "is 4 one of the numbers?", "No, the stack does not hold 4." },
    { "does the stack have 6 in it?",
                                  "Yes, the stack holds 6." },
    { "what does the stack hold?",
                                  "The stack holds six numbers: 10, 9, 8, "
                                  "7, 6, and 5; 10 is on top." },
    { "remove the top",           "I popped 10; 9 is on top." },
    { "remove an element",        "I popped 9; 8 is on top." },
    { "delete the top",           "I popped 8; 7 is on top." },
    { "take 5 off the stack",     "A stack pops from its top; say how many: "
                                  "pop 2 numbers." },
    { "pop two",                  "A stack pops from its top; say how many: "
                                  "pop 2 numbers." },
    { "can you push 11?",         "I pushed 11; 11 is on top." },
    { "could you pop?",           "I popped 11; 7 is on top." },
    { "would you push 12?",       "I pushed 12; 12 is on top." },
    { "will you pop?",            "I popped 12; 7 is on top." },
    { "I want to push 13",        "I pushed 13; 13 is on top." },
    { "I want you to pop",        "I popped 13; 7 is on top." },
    { "I would like to push 14",  "I pushed 14; 14 is on top." },
    { "I need to push 15",        "I pushed 15; 15 is on top." },
    { "I need you to push 16",    "I pushed 16; 16 is on top." },
    { "you have to pop",          "I popped 16; 15 is on top." },
    { "you have to pop",          "I popped 15; 14 is on top." },
    { "can I push 15?",           D_TESTS_DESC_CAN_SAY },
    { "remove everything from the stack",
                                  "I cleared the stack; it is empty." },
    { "push 1",                   "I pushed 1; 1 is on top." },
    { "empty the stack",          "I cleared the stack; it is empty." },
    { NULL, NULL }
};

// the sentences DS97 A's six shapes read (DS97 A): a question's word left in
// place, a receiver said first, a question said under a verb, a noun before
// a noun, a thing named by its value, a particle after its object; each
// answered, and a receiver first or a particle where English has none not
// read
static const struct dj_tests_desc_exchange dj_internal_tests_desc_shapes[] =
{
    { "push the number 5",        "I pushed 5; 5 is on top." },
    { "push a 6",                 "I pushed 6; 6 is on top." },
    { "put the number 7 on top of the stack",
                                  "I pushed 7; 7 is on top." },
    { "the stack is how big?",    "The stack holds three numbers." },
    { "the stack's size is how large?",
                                  "The stack holds three numbers." },
    { "the stack contains how many elements?",
                                  "The stack holds three numbers." },
    { "the stack is what size?",  "The stack holds three numbers." },
    { "the top is what?",         "7 is on top." },
    { "the stack holds what?",    "The stack holds three numbers: 7, 6, and "
                                  "5; 7 is on top." },
    { "tell me the size of the stack",
                                  "The stack holds three numbers." },
    { "give me the stack's size", "The stack holds three numbers." },
    { "tell me the size",         "The stack holds three numbers." },
    { "give me the size",         "The stack holds three numbers." },
    { "tell me how big the stack is",
                                  "The stack holds three numbers." },
    { "tell me what is on top",   "7 is on top." },
    { "show me the top",          "7 is on top." },
    { "get me the top",           "7 is on top." },
    { "find me the size",         "The stack holds three numbers." },
    { "get the size for me",      "The stack holds three numbers." },
    { "can you tell me how big the stack is?",
                                  "The stack holds three numbers." },
    { "what is the top element?", "7 is on top." },
    { "is there a 5 on the stack?",
                                  "Yes, the stack holds 5." },
    { "is there a 9 on the stack?",
                                  "No, the stack does not hold 9." },
    { "take the top off",         "I popped 7; 6 is on top." },
    { "pop the top element",      "I popped 6; 5 is on top." },
    { "push 1 and 2",             "I pushed 1 and 2; 2 is on top." },
    { "delete the top number",    "I popped 2; 1 is on top." },
    { "pop it off",               "I popped 1; 5 is on top." },
    { "push 8",                   "I pushed 8; 8 is on top." },
    { "remove the top number from the stack",
                                  "I popped 8; 5 is on top." },
    { "what is the stack top?",   "5 is on top." },
    { "show me the stack",        "The stack holds one number: 5." },
    { "tell me the stack",        D_TESTS_DESC_CAN_SAY },
    { "push me 5",                "'push' does not take two objects." },
    { "push 5 onto",              "The sentence ended too soon: I expected a "
                                  "determiner, a preposition, a text, a "
                                  "pronoun, a number, a noun, a name, or an "
                                  "adjective." },
    { "pop the stack top",        "I popped 5; the stack is empty." },
    // a near word is suggested for one no lexicon has, but not where the
    // sentence would read only as an answer, which nothing asked for
    { "ad 4",                     "I don't know the word 'ad'.\n"
                                  "Did you mean: add 4?" },
    { "teh 4",                    "I don't know the word 'teh'." },
    { NULL, NULL }
};

// the French line's other shapes, made again on DS97 A's (DS105 C): what is
// said last or after (DS111 A), what is left and the stack's other words
// (DS112 A), things named by their values (DS131 C), a particle before its
// object (DS133 C) and "any" asked alone (DS134 B); each answered
static const struct dj_tests_desc_exchange dj_internal_tests_desc_french[] =
{
    { "push 5",                   "I pushed 5; 5 is on top." },
    { "push 8",                   "I pushed 8; 8 is on top." },
    { "describe the stack to me",
                                  "The stack holds two numbers: 8 and 5; 8 "
                                  "is on top." },
    { "tell me about the stack",
                                  "The stack holds two numbers: 8 and 5; 8 "
                                  "is on top." },
    { "clear the stack, please",  "I cleared the stack; it is empty." },
    { "push 3 and 4",             "I pushed 3 and 4; 4 is on top." },
    { "first push 6, then pop",
                                  "I pushed 6; 6 is on top.\nI popped 6; 4 "
                                  "is on top." },
    { "is the stack empty or not?",
                                  "No, the stack is not empty." },
    { "is 3 on the stack or not?",
                                  "Yes, the stack holds 3." },
    { "is the stack empty now?",  "No, the stack is not empty." },
    { "how many numbers are on the stack now?",
                                  "The stack holds two numbers." },
    { "what is on top now?",      "4 is on top." },
    { "how many numbers are left?",
                                  "The stack holds two numbers." },
    { "what is left on the stack?",
                                  "The stack holds two numbers: 4 and 3; 4 "
                                  "is on top." },
    { "what remains?",
                                  "The stack holds two numbers: 4 and 3; 4 "
                                  "is on top." },
    { "is 3 left?",               "Yes, the stack holds 3." },
    { "any numbers on the stack?",
                                  "Yes, the stack is not empty." },
    { "what is the size?",        "The stack holds two numbers." },
    { "what are the numbers?",
                                  "The stack holds two numbers: 4 and 3; 4 "
                                  "is on top." },
    { "list the numbers",
                                  "The stack holds two numbers: 4 and 3; 4 "
                                  "is on top." },
    { "print the stack",
                                  "The stack holds two numbers: 4 and 3; 4 "
                                  "is on top." },
    { "push the number 7",        "I pushed 7; 7 is on top." },
    { "push the numbers 1 and 2", "I pushed 1 and 2; 2 is on top." },
    { "push 9 into the stack",    "I pushed 9; 9 is on top." },
    { "take the top off",         "I popped 9; 2 is on top." },
    { "take off the top",         "I popped 2; 1 is on top." },
    { "drop the top",             "I popped 1; 7 is on top." },
    { "pop the top number",       "I popped 7; 4 is on top." },
    { "put back the number",      "I do that once, now; say it without "
                                  "'back'." },
    { "reset the stack",          "I cleared the stack; it is empty." },
    { "okay",                     "Nothing here is for the stack." },
    { NULL, NULL }
};

// a pop said with "away" or "out", the way it goes (DS112 A)
static const struct dj_tests_desc_exchange dj_internal_tests_desc_pop_ways[] =
{
    { "push 1 and 2 and 3",       "I pushed 1, 2, and 3; 3 is on top." },
    { "take the top away",        "I popped 3; 2 is on top." },
    { "take the top out",         "I popped 2; 1 is on top." },
    { "take out the top",         "I popped 1; the stack is empty." },
    { NULL, NULL }
};

// the stack's conditional commands, choices and commands not to do a thing
// (DS114 A): a command with "if", "unless" or "when" (as "if", now) done
// where its condition holds, else the condition's answer and "I did
// nothing."; one whose command or condition is not the stack's, not done; a
// question of one of several, "is the top 5 or 6?", yes where one holds;
// a push of one of two, and a command not to do a thing, refused
static const struct dj_tests_desc_exchange dj_internal_tests_desc_if[] =
{
    { "push 7",                   "I pushed 7; 7 is on top." },
    { "if the stack is empty, push 1",
                                  "No, the stack is not empty.\n"
                                  "I did nothing." },
    { "unless the stack is empty, pop",
                                  "I popped 7; the stack is empty." },
    { "if the top is 5, pop",     "The stack is empty.\nI did nothing." },
    { "when the stack is empty, push 1",
                                  "I pushed 1; 1 is on top." },
    { "push 5 if the top is 1",   "I pushed 5; 5 is on top." },
    { "if 5 is on the stack, pop",
                                  "I popped 5; 1 is on top." },
    { "unless the stack is empty, push 2 and push 3",
                                  "I pushed 2; 2 is on top.\n"
                                  "I pushed 3; 3 is on top." },
    { "if the stack is empty, open the file",
                                  "Nothing here is for the stack." },
    { "if the top is 3, push the file",
                                  "A stack of numbers takes numbers only." },
    { "is the top 5 or 3?",       "Yes, 3 is on top." },
    { "is the top either 4 or 6?",
                                  "No, 4 is not on top.\n"
                                  "No, 6 is not on top." },
    { "is the top 3?",            "Yes, 3 is on top." },
    { "is 2 or 9 on the stack?",  "Yes, the stack holds 2." },
    { "push either 5 or 6",       "Say which: I do one thing, not one of "
                                  "two." },
    { "never pop",                "I keep no rule not to do a thing; I do "
                                  "what I am told, when I am told." },
    { "do not push 5",            "I keep no rule not to do a thing; I do "
                                  "what I am told, when I am told." },
    { "what does the stack hold?",
                                  "The stack holds three numbers: 3, 2, and "
                                  "1; 3 is on top." },
    { NULL, NULL }
};

// ranges, repeats and undo (DS118 A): numbers from one to another, either
// way, at most 64; a push or a pop told how many times, "once" and "twice"
// too; and undo, which puts the stack back as the last command that changed
// it found it, undo again doing that again, alone and never in a sequence
static const struct dj_tests_desc_exchange dj_internal_tests_desc_repeats[] =
{
    { "undo",                     "There is nothing to undo." },
    { "push 1 to 5",              "I pushed 1 to 5; 5 is on top." },
    { "pop 3 times",              "I popped 5, 4, and 3; 2 is on top." },
    { "undo",                     "I undid that; 5 is on top." },
    { "undo it",                  "I undid that; 2 is on top." },
    { "undo that",                "I undid that; 5 is on top." },
    { "pop twice",                "I popped 5 and 4; 3 is on top." },
    { "push 9 to 7",              "I pushed 9 to 7; 7 is on top." },
    { "push 5 three times",       "I pushed 5 three times; 5 is on top." },
    { "push 6 once",              "I pushed 6; 6 is on top." },
    { "pop 2 numbers twice",      "I popped 6, 5, 5, and 5; 7 is on top." },
    { "clear the stack",          "I cleared the stack; it is empty." },
    { "undo the last command",    "I undid that; 7 is on top." },
    { "what does the stack hold?",
                                  "The stack holds six numbers: 7, 8, 9, "
                                  "3, 2, and 1; 7 is on top." },
    { "push 1 to 100",            "I push at most 64 at a time." },
    { "push 1.5 to 3",            "I push the numbers from one whole "
                                  "number to another." },
    { "push 4 and undo",          "Undo. I undo only when that is all you "
                                  "say, so I did none of it." },
    { "clear the stack twice",    "I do that once, now; say it without "
                                  "'twice'." },
    { "undo 5",                   "Tell me what to do with the stack, or ask "
                                  "me about it." },
    { NULL, NULL }
};

// a question said under a verb of telling or knowing, handed on by the
// session as the question it asks (DS110 C): the stack answers each as it
// answers the question
static const struct dj_tests_desc_exchange dj_internal_tests_desc_asked_q[] =
{
    { "push 5",                   "I pushed 5; 5 is on top." },
    { "push 8",                   "I pushed 8; 8 is on top." },
    { "tell me what is on top",   "8 is on top." },
    { "tell me how many numbers are on the stack",
                                  "The stack holds two numbers." },
    { "tell me whether the stack is empty",
                                  "No, the stack is not empty." },
    { "show me what the stack holds",
                                  "The stack holds two numbers: 8 and 5; 8 "
                                  "is on top." },
    { "can you tell me what is on top?",
                                  "8 is on top." },
    { "do you know how big the stack is?",
                                  "The stack holds two numbers." },
    { "I want to know whether the stack is empty",
                                  "No, the stack is not empty." },
    { "do you know whether the stack is empty?",
                                  "No, the stack is not empty." },
    { "I wonder what is on top",  "8 is on top." },
    { "I wonder whether the stack holds 9",
                                  "No, the stack does not hold 9." },
    { NULL, NULL }
};

// the stack spoken to in British English (L34 B): its pack English's, which
// a British session loads, as "en-GB" speaks as "en"
static const struct dj_tests_desc_exchange dj_internal_tests_desc_british[] =
{
    { "push 5",                   "I pushed 5; 5 is on top." },
    { "push 8",                   "I pushed 8; 8 is on top." },
    { "show me the stack",        "The stack holds two numbers: 8 and 5; 8 is "
                                  "on top." },
    { "what is on top?",          "8 is on top." },
    { "pop",                      "I popped 8; 5 is on top." },
    { NULL, NULL }
};

// English as it is also said (DS114 A): counts asked with a bound, a tag
// after a statement, "have got", "yet", "still", "already", "also", "as well",
// "let us", lists with "and" before each, "both"; and what the stack does not
// yet do: a choice, "never", a command said with "unless" or "because", how
// often
static const struct dj_tests_desc_exchange dj_internal_tests_desc_also[] =
{
    { "push 1, 2 and 3",          "I pushed 1, 2, and 3; 3 is on top." },
    { "does the stack hold more than 2 numbers?",
                                  "Yes, the stack holds three numbers." },
    { "are there at least 4 numbers on the stack?",
                                  "No, the stack holds three numbers." },
    { "does the stack hold fewer than 5 numbers?",
                                  "Yes, the stack holds three numbers." },
    { "does it have at most 3 numbers?",
                                  "Yes, the stack holds three numbers." },
    { "does the stack hold 3 numbers?",
                                  "Yes, the stack holds three numbers." },
    { "are there 2 numbers on the stack?",
                                  "No, the stack holds three numbers." },
    { "does the stack hold 2 plus 1 numbers?",
                                  "Yes, the stack holds three numbers." },
    { "the stack is empty, isn't it?",
                                  "No, the stack is not empty." },
    { "the stack holds 3, doesn't it?",
                                  "Yes, the stack holds 3." },
    { "the stack has got 2, hasn't it?",
                                  "Yes, the stack holds 2." },
    { "has the stack got 9?",     "No, the stack does not hold 9." },
    { "is the stack empty yet?",  "No, the stack is not empty." },
    { "does the stack still hold 1?",
                                  "Yes, the stack holds 1." },
    { "is the stack already empty?",
                                  "No, the stack is not empty." },
    { "also push 4",              "I pushed 4; 4 is on top." },
    { "push 5 as well",           "I pushed 5; 5 is on top." },
    { "push 6 too",               "I pushed 6; 6 is on top." },
    { "pop too",                  "I popped 6; 5 is on top." },
    { "let us push 7",            "I pushed 7; 7 is on top." },
    { "let's pop",                "I popped 7; 5 is on top." },
    { "push 8 and 9 and 10",      "I pushed 8, 9, and 10; 10 is on top." },
    { "push both 11 and 12",      "I pushed 11 and 12; 12 is on top." },
    { "push either 13 or 14",     "Say which: I do one thing, not one of "
                                  "two." },
    { "never pop",                "I keep no rule not to do a thing; I do "
                                  "what I am told, when I am told." },
    { "unless the stack is empty, pop",
                                  "I popped 12; 11 is on top." },
    { "pop because the stack is full",
                                  "Nothing here is for the stack." },
    { "is the stack ever empty?", "I can say only how the stack is now." },
    { "clear the stack",          "I cleared the stack; it is empty." },
    { "does the stack hold more than 0 numbers?",
                                  "No, the stack is empty." },
    { NULL, NULL }
};

// the stack spoken to in French (DS120): the transcript probe/french.txt
// holds, its replies French's, its meanings English's; a command in vous's
// imperative, and in tu's; a question with "est-ce que", inverted and with its
// mark alone; a frame's prepositions said in French (DS126), a French verb's
// own frames read ("dans", into), and a part refused named in French (DS129 B)
static const struct dj_tests_desc_exchange dj_internal_tests_desc_in_french[] =
{
    { "décrivez la pile",         "La pile est vide." },
    { "empilez 5",                "J'ai empilé 5 ; 5 est au sommet." },
    { "empilez 3, 8 et 13",       "J'ai empilé 3, 8 et 13 ; 13 est au "
                                  "sommet." },
    { "qu'est-ce qui est au sommet ?",
                                  "13 est au sommet." },
    { "combien de nombres sont sur la pile ?",
                                  "La pile contient quatre nombres." },
    { "montrez la pile",          "La pile contient quatre nombres : 13, 8, "
                                  "3 et 5 ; 13 est au sommet." },
    { "est-ce que la pile est vide ?",
                                  "Non, la pile n'est pas vide." },
    { "la pile est-elle vide ?",  "Non, la pile n'est pas vide." },
    { "dépilez",                  "J'ai dépilé 13 ; 8 est au sommet." },
    { "dépilez 2 nombres",        "J'ai dépilé 8 et 3 ; 5 est au sommet." },
    { "empile 1,5",               "J'ai empilé 1,5 ; 1,5 est au sommet." },
    { "empilez -3",               "J'ai empilé -3 ; -3 est au sommet." },
    { "est-ce que 5 est sur la pile ?",
                                  "Oui, la pile contient 5." },
    { "est-ce que le sommet est supérieur à 5 ?",
                                  "Non, le sommet n'est pas supérieur à 5." },
    { "est-ce que le sommet est entre 1 et 5 ?",
                                  "Non, le sommet n'est pas entre 1 et 5." },
    { "est-ce que la pile contient plus de 2 nombres ?",
                                  "Oui, la pile contient trois nombres." },
    { "videz la pile",            "J'ai vidé la pile ; elle est vide." },
    { "dépilez",                  "La pile est vide. Il n'y a rien à "
                                  "dépiler." },
    { "empilez",                  "Empiler quoi ? Dites un nombre : empilez "
                                  "5." },
    { "empilez vingt et un",      "J'ai empilé 21 ; 21 est au sommet." },
    { "appelez la pile todo",     "J'ai appelé la pile todo." },
    { "empilez 4 sur todo",       "J'ai empilé 4 ; 4 est au sommet." },
    { "quelle est la taille de todo ?",
                                  "La pile contient deux nombres." },
    { "pouvez-vous empiler 6 ?",  "J'ai empilé 6 ; 6 est au sommet." },
    { "empilez 7, s'il vous plaît",
                                  "J'ai empilé 7 ; 7 est au sommet." },
    { "montrez-moi la pile",      "La pile contient quatre nombres : 7, 6, "
                                  "4 et 21 ; 7 est au sommet." },
    { "empilez 5 de la pile",     "« empiler » ne prend pas « de » ; il "
                                  "prend « sur », « à » ou « dans »." },
    { "insérez 8 dans la pile",   "J'ai empilé 8 ; 8 est au sommet." },
    { "mettez 9 à travers la pile",
                                  "Je le fais une fois, maintenant ; dites-le "
                                  "sans « à travers »." },
    { "dépilez -1 nombres",       "Je dépile un nombre entier de nombres, "
                                  "au moins un." },
    { "n'empilez pas 5",          "Je ne garde aucune règle de ne pas faire "
                                  "une chose ; je fais ce qu'on me dit, "
                                  "quand on me le dit." },
    { "empilez psh",              "Je ne connais pas le mot « psh »." },
    { NULL, NULL }
};

// each way to say a thing answered as one, words a domain defines by a sentence
// among them, and a value of the stack's own where a number goes; what no
// template says refused (DS99 A), and a rule, as the stack keeps none (DS101 A)
static const struct dj_tests_desc_exchange dj_internal_tests_desc_one[] =
{
    { "is the top bigger than 5?",
      "The stack is empty." },
    { "push the top",
      "The stack is empty." },
    // asked of what the command before puts there
    { "push 5, describe the stack, and clear it",
      "I pushed 5; 5 is on top.\n"
      "The stack holds one number: 5.\n"
      "I cleared the stack; it is empty." },
    { "push 5, then push the top",
      "I pushed 5; 5 is on top.\n"
      "I pushed 5; 5 is on top." },
    { "clear the stack",
      "I cleared the stack; it is empty." },
    { "push 3, 8 and 13",
      "I pushed 3, 8, and 13; 13 is on top." },
    { "is the top bigger than 5?",
      "Yes, the top is greater than 5." },
    { "is the top above 5?",
      "Yes, the top is greater than 5." },
    { "is 5 less than the top?",
      "Yes, the top is greater than 5." },
    { "is the top number smaller than 5?",
      "No, the top is not less than 5." },
    { "is 5 greater than the top?",
      "No, the top is not less than 5." },
    { "is the stack bigger than 2?",
      "Yes, the stack holds three numbers." },
    { "is the stack shorter than 2?",
      "No, the stack holds three numbers." },
    { "is 13 the top?",
      "Yes, 13 is on top." },
    { "is 3 the size of the stack?",
      "Yes, the stack holds three numbers." },
    { "is there an 8?",
      "Yes, the stack holds 8." },
    { "is there no 9 on the stack?",
      "Yes, the stack does not hold 9." },
    { "are 3 and 8 on the stack?",
      "Yes, the stack holds 3 and 8." },
    { "are 3 and 9 on the stack?",
      "No, the stack does not hold 9." },
    { "are there any numbers?",
      "Yes, the stack is not empty." },
    { "is the size at least 1?",
      "Yes, the stack holds three numbers." },
    { "is the size of the stack the top?",
      "No, the size of the stack is not on top." },
    { "push the top",
      "I pushed 13; 13 is on top." },
    { "push the size of the stack",
      "I pushed 4; 4 is on top." },
    { "push 7 and the top",
      "I pushed 7 and 4; 4 is on top." },
    { "pop once",
      "I popped 4; 7 is on top." },
    // an article left out, as notes and commands do
    { "what is on stack?",
      "The stack holds six numbers: 7, 4, 13, 13, 8, and 3; 7 is on top." },
    { "push 6 onto stack",
      "I pushed 6; 6 is on top." },
    { "is top bigger than 5?",
      "Yes, the top is greater than 5." },
    { "pop top",
      "I popped 6; 7 is on top." },
    { "pop number",
      "I popped 7; 4 is on top." },
    { "pop numbers",
      "A stack pops from its top; say how many: pop 2 numbers." },
    // a command among others that asks, answered in its turn
    { "pop and tell me the top",
      "I popped 4; 13 is on top.\n"
      "13 is on top." },
    { "push 6, describe the stack, and pop",
      "I pushed 6; 6 is on top.\n"
      "The stack holds five numbers: 6, 13, 13, 8, and 3; 6 is on top.\n"
      "I popped 6; 13 is on top." },
    { "if the stack is not empty, show me the top",
      "13 is on top." },
    { "clear, then push the top",
      "Push the top. By then the stack would hold too few for that, so I did "
      "none of it." },
    { "push no 5",
      "I keep no rule not to do a thing; I do what I am told, when I am "
      "told." },
    { "push nothing",
      "I keep no rule not to do a thing; I do what I am told, when I am "
      "told." },
    { "push everything",
      "Push what? Say a number: push 5." },
    { "the stack must hold 5",
      "I keep no rules; I do what I am told, when I am told." },
    { "no stack may be empty",
      "I keep no rules; I do what I am told, when I am told." },
    { "the top must be 5",
      "I keep no rules; I do what I am told, when I am told." },
    { "whenever the stack is empty, push 1",
      "I keep no rules; I do what I am told, when I am told." },
    { "every time it is full, pop",
      "I keep no rules; I do what I am told, when I am told." },
    { "if the top is above 6, push the top twice",
      "I pushed 13 twice; 13 is on top." },
    { NULL, NULL }
};

// the same in French, by its own templates
static const struct dj_tests_desc_exchange dj_internal_tests_desc_one_fr[] =
{
    { "empilez 3, 8 et 13",
      "J'ai empilé 3, 8 et 13 ; 13 est au sommet." },
    { "le sommet est-il plus grand que 5 ?",
      "Oui, le sommet est supérieur à 5." },
    { "5 est-il inférieur au sommet ?",
      "Oui, le sommet est supérieur à 5." },
    { "le sommet est-il plus petit que 5 ?",
      "Non, le sommet n'est pas inférieur à 5." },
    { "la pile est-elle plus grande que 2 ?",
      "Oui, la pile contient trois nombres." },
    { "quels sont les nombres sur la pile ?",
      "La pile contient trois nombres : 13, 8 et 3 ; 13 est au sommet." },
    { "y a-t-il des nombres ?",
      "Oui, la pile n'est pas vide." },
    { "comptez les nombres",
      "La pile contient trois nombres." },
    { "empilez le sommet",
      "J'ai empilé 13 ; 13 est au sommet." },
    { "empilez la taille de la pile",
      "J'ai empilé 4 ; 4 est au sommet." },
    { "la pile doit contenir 5",
      "Je ne garde aucune règle ; je fais ce qu'on me dit, quand on me le "
      "dit." },
    { "chaque fois que la pile est vide, empilez 1",
      "Je ne garde aucune règle ; je fais ce qu'on me dit, quand on me le "
      "dit." },
    { NULL, NULL }
};

// where it is, said once more: "on it", "on the stack", "on top", "off the
// top"; the same facts and actions as without (DS99 A)
static const struct dj_tests_desc_exchange dj_internal_tests_desc_where[] =
{
    { "is there anything on top?",
      "No, the stack is empty." },
    { "does the stack have no numbers in it?",
      "Yes, the stack is empty." },
    { "insert 3, 5 and 8 on the stack",
      "I pushed 3, 5, and 8; 8 is on top." },
    { "does the stack have 8 on it?",
      "Yes, the stack holds 8." },
    { "does it have 9 on the stack?",
      "No, the stack does not hold 9." },
    { "does it have more than 2 numbers in it?",
      "Yes, the stack holds three numbers." },
    { "does it have anything on it?",
      "Yes, the stack is not empty." },
    { "does it have no numbers on it?",
      "No, the stack is not empty." },
    { "how many numbers does the stack have on it?",
      "The stack holds three numbers." },
    { "what does it have on it?",
      "The stack holds three numbers: 8, 5, and 3; 8 is on top." },
    { "is there anything on top?",
      "Yes, 8 is on top." },
    { "is there a 5 on top of the stack?",
      "No, 5 is not on top." },
    { "insert 9 on top",
      "I pushed 9; 9 is on top." },
    { "pop it off the top",
      "I popped 9; 8 is on top." },
    { "pop a number off the stack",
      "I popped 8; 5 is on top." },
    { "pop 1 number from the top of the stack",
      "I popped 5; 3 is on top." },
    { "take everything off",
      "I cleared the stack; it is empty." },
    { "push 4",
      "I pushed 4; 4 is on top." },
    { "pop everything off the stack",
      "I cleared the stack; it is empty." },
    { NULL, NULL }
};

// whether it is one of several, and whether it is none of them
static const struct dj_tests_desc_exchange dj_internal_tests_desc_several[] =
{
    { "push 3, 5 and 8",
      "I pushed 3, 5, and 8; 8 is on top." },
    { "does the stack hold 3 or 4 numbers?",
      "Yes, the stack holds three numbers." },
    { "are there 1, 2 or 3 numbers on the stack?",
      "Yes, the stack holds three numbers." },
    { "does it hold 5 or 6 numbers?",
      "No, the stack holds three numbers." },
    { "does the stack hold 5 or 6?",
      "Yes, the stack holds 5." },
    { "does the stack hold 6 or 7?",
      "No, the stack does not hold 6.\n"
      "No, the stack does not hold 7." },
    { "is 5 or 6 not on the stack?",
      "Yes, the stack holds 5." },
    { "is 6 or 7 not on the stack?",
      "No, the stack does not hold 6 or 7." },
    { "is the size not 5 or 6?",
      "No, the size of the stack is neither 5 nor 6." },
    { NULL, NULL }
};

// dj_internal_tests_desc_nots
//   constant: a question with a not and the same one without, which asks the
// same: yes before what it asks without its not, no before what is not so, and
// French's si (DS218 A). What asks with "no" or "nothing" has no not.
static const struct dj_tests_desc_exchange dj_internal_tests_desc_nots[] =
{
    { "push 3, 5 and 8",          "I pushed 3, 5, and 8; 8 is on top." },
    { "is 5 on the stack?",       "Yes, the stack holds 5." },
    { "isn't 5 on the stack?",    "Yes, the stack holds 5." },
    { "does the stack not hold 5?",
                                  "Yes, the stack holds 5." },
    { "is 9 on the stack?",       "No, the stack does not hold 9." },
    { "isn't 9 on the stack?",    "No, the stack does not hold 9." },
    { "is the stack empty?",      "No, the stack is not empty." },
    { "isn't the stack empty?",   "No, the stack is not empty." },
    { "the stack isn't empty, is it?",
                                  "No, the stack is not empty." },
    { "is the stack non-empty?",  "Yes, the stack is not empty." },
    { "is there anything on the stack?",
                                  "Yes, the stack is not empty." },
    { "isn't there anything on the stack?",
                                  "Yes, the stack is not empty." },
    { "is there nothing on the stack?",
                                  "No, the stack is not empty." },
    { "isn't the top 8?",         "Yes, 8 is on top." },
    { "isn't the top 5?",         "No, 5 is not on top." },
    { "isn't the top more than 5?",
                                  "Yes, the top is greater than 5." },
    { "tell me whether 5 is not on the stack",
                                  "Yes, the stack holds 5." },
    { NULL, NULL }
};

// the same in French
static const struct dj_tests_desc_exchange dj_internal_tests_desc_nots_fr[] =
{
    { "empilez 3, 5 et 8",        "J'ai empilé 3, 5 et 8 ; 8 est au sommet." },
    { "est-ce que la pile contient 5 ?",
                                  "Oui, la pile contient 5." },
    { "est-ce que la pile ne contient pas 5 ?",
                                  "Si, la pile contient 5." },
    { "la pile ne contient-elle pas 5 ?",
                                  "Si, la pile contient 5." },
    { "est-ce que la pile ne contient pas 9 ?",
                                  "Non, la pile ne contient pas 9." },
    { "la pile n'est-elle pas vide ?",
                                  "Non, la pile n'est pas vide." },
    { "le sommet n'est-il pas 8 ?",
                                  "Si, 8 est au sommet." },
    { "est-ce que des nombres n'est pas sur la pile ?",
      "(j'ai lu : Est-ce que des nombres ne sont pas sur la pile ?)\n"
      "Si, la pile n'est pas vide." },
    { NULL, NULL }
};

// the same in French
static const struct dj_tests_desc_exchange dj_internal_tests_desc_several_fr[] =
{
    { "empilez 3, 5 et 8",
      "J'ai empilé 3, 5 et 8 ; 8 est au sommet." },
    { "la pile contient-elle 3 ou 4 nombres ?",
      "Oui, la pile contient trois nombres." },
    { "y a-t-il 5 ou 6 nombres sur la pile ?",
      "Non, la pile contient trois nombres." },
    { "la pile contient-elle 5 ou 6 ?",
      "Oui, la pile contient 5." },
    { NULL, NULL }
};

// where what is said stands, in French
static const struct dj_tests_desc_exchange dj_internal_tests_desc_where_fr[] =
{
    { "y a-t-il quelque chose au sommet ?",
      "Non, la pile est vide." },
    { "empilez 3, 5, 8 et 9",
      "J'ai empilé 3, 5, 8 et 9 ; 9 est au sommet." },
    { "y a-t-il un nombre au sommet de la pile ?",
      "Oui, 9 est au sommet." },
    { "8 est-il en haut ?",
      "Non, 8 n'est pas au sommet." },
    { "la pile contient-elle un nombre ?",
      "Oui, la pile n'est pas vide." },
    { "dépilez du sommet",
      "J'ai dépilé 9 ; 8 est au sommet." },
    { "dépilez deux nombres du haut",
      "J'ai dépilé 8 et 5 ; 3 est au sommet." },
    { "dépilez un nombre du sommet de la pile",
      "J'ai dépilé 3 ; la pile est vide." },
    { NULL, NULL }
};

// two stacks in one session, offered each sentence together (DS92 A to DS95
// A); "@1 " or "@2 " offers a sentence to the first or second alone, to set
// the scene. Where the session does not ask: what both would take refused,
// naming them; each name its own stack's alone
static const struct dj_tests_desc_exchange dj_internal_tests_desc_two_off[] =
{
    { "@1 call the stack todo",   "I called the stack todo." },
    { "@2 call the stack chores", "I called the stack chores." },
    { "@1 push 3 and 4",          "I pushed 3 and 4; 4 is on top." },
    { "@2 push 5",                "I pushed 5; 5 is on top." },
    { "how big is todo?",         "Todo holds two numbers." },
    { "how big is chores?",       "Chores holds one number." },
    { "pop 2 nubmers from todo",  "I don't know the word 'nubmers'.\n"
                                  "Did you mean: pop 2 numbers from todo?" },
    { "how big is that?",         "That could be about todo or chores; say "
                                  "which." },
    { "pop it",                   "That could be about todo or chores; say "
                                  "which." },
    { "the second",               "Nothing here is for the stack." },
    { NULL, NULL }
};

// where it asks: which is meant, and the answer acting on the sentence asked
// about, by its place, its name or its kind; "which one?" answered; "it" the
// one just talked about; these, those, they and them every one, a question
// answered for each and a command asked once; a command never done to both
// by "both"; a sentence that is no answer read as new
static const struct dj_tests_desc_exchange dj_internal_tests_desc_two_ask[] =
{
    { "@1 call the stack todo",   "I called the stack todo." },
    { "@2 call the stack chores", "I called the stack chores." },
    { "@1 push 3 and 4",          "I pushed 3 and 4; 4 is on top." },
    { "@2 push 5",                "I pushed 5; 5 is on top." },
    { "how big is that?",         "Do you mean todo or chores?" },
    { "the second",               "Chores holds one number." },
    { "which one?",               "I mean chores." },
    { "how big is it?",           "Chores holds one number." },
    { "is this empty?",           "Do you mean todo or chores?" },
    { "todo",                     "No, todo is not empty." },
    { "pop that",                 "Do you mean todo or chores?" },
    { "both",                     "I do that to one at a time; say which." },
    { "chores",                   "I popped 5; chores is empty." },
    { "how big are they?",        "Todo holds two numbers.\n"
                                  "Chores is empty." },
    { "clear them",               "Do you mean todo and chores?" },
    { "no",                       "I left them." },
    { "push 8 onto them",         "Do you mean todo and chores?" },
    { "yes",                      "Todo: I pushed 8; 8 is on top.\nChores: I "
                                  "pushed 8; 8 is on top." },
    { "what do you mean?",        "I mean todo and chores." },
    { "is the stack empty?",      "Do you mean todo or chores?" },
    { "never mind",               "I left it." },
    { "what is on top of that?",  "Do you mean todo or chores?" },
    { "the third",                "Nothing here is for the stack." },
    { "what is on top of that?",  "Do you mean todo or chores?" },
    { "pop",                      "Do you mean todo or chores?" },
    { "the first",                "I popped 8; 4 is on top." },
    { NULL, NULL }
};

// where it asks, below a list's bound of 3: a question about two answered
// for each; a command still asked about
static const struct dj_tests_desc_exchange dj_internal_tests_desc_two_list[] =
{
    { "@1 call the stack todo",   "I called the stack todo." },
    { "@2 call the stack chores", "I called the stack chores." },
    { "@1 push 3 and 4",          "I pushed 3 and 4; 4 is on top." },
    { "@2 push 5",                "I pushed 5; 5 is on top." },
    { "how big is that?",         "Todo holds two numbers.\n"
                                  "Chores holds one number." },
    { "pop that",                 "Do you mean todo or chores?" },
    { "the first stack",          "I popped 4; 3 is on top." },
    { NULL, NULL }
};

// two stacks with no names: called by their place, and answered by it, with
// "the" or without: "first stack", "2nd stack" (DS92 to DS95); then named,
// each by its place as it is named (DS139 C)
static const struct dj_tests_desc_exchange dj_internal_tests_desc_unnamed[] =
{
    { "@1 push 3 and 4",          "I pushed 3 and 4; 4 is on top." },
    { "@2 push 5",                "I pushed 5; 5 is on top." },
    { "how big is the stack?",    "Do you mean the first stack or the "
                                  "second stack?" },
    { "the second stack",         "The second stack holds one number." },
    { "what is on top of that?",  "Do you mean the first stack or the "
                                  "second stack?" },
    { "the first one",            "4 is on top." },
    { "what is on top of this?",  "Do you mean the first stack or the "
                                  "second stack?" },
    { "2",                        "5 is on top." },
    { "what size is that?",       "Do you mean the first stack or the "
                                  "second stack?" },
    { "first stack",              "The first stack holds two numbers." },
    { "what is on top of that?",  "Do you mean the first stack or the "
                                  "second stack?" },
    { "2nd stack",                "5 is on top." },
    { "call the stack todo",      "Do you mean the first stack or the "
                                  "second stack?" },
    { "the first",                "I called the first stack todo." },
    { "how big is todo?",         "Todo holds two numbers." },
    { "call the stack chores",    "Do you mean todo or the second stack?" },
    { "the second",               "I called the second stack chores." },
    { NULL, NULL }
};

// two stacks with names, a reply naming each by its place, as the style says
// (DS139 C)
static const struct dj_tests_desc_exchange dj_internal_tests_desc_two_place[] =
{
    { "@1 push 3 and 4",          "I pushed 3 and 4; 4 is on top." },
    { "@2 push 5",                "I pushed 5; 5 is on top." },
    { "@1 call the stack todo",   "I called the stack todo." },
    { "@2 call the stack chores", "I called the stack chores." },
    { "how big is todo?",         "The first stack holds two numbers." },
    { "how big are they?",        "The first stack holds two numbers.\n"
                                  "The second stack holds one number." },
    { "@1 how big is it?",        "The stack holds two numbers." },
    { NULL, NULL }
};

// two stacks in French, the session asking which is meant, answered by
// place, by "les deux" and by "aucune" (DS128 A)
static const struct dj_tests_desc_exchange dj_internal_tests_desc_two_fr[] =
{
    { "@1 empilez 3 et 4",        "J'ai empilé 3 et 4 ; 4 est au sommet." },
    { "@2 empilez 5",             "J'ai empilé 5 ; 5 est au sommet." },
    { "quelle est la taille de la pile ?",
                                  "Est-ce que vous voulez dire la première "
                                  "pile ou la seconde pile ?" },
    { "la deuxième",              "La seconde pile contient un nombre." },
    { "est-ce que la pile est vide ?",
                                  "Est-ce que vous voulez dire la première "
                                  "pile ou la seconde pile ?" },
    { "la première",              "Non, la première pile n'est pas vide." },
    { "appelez la pile todo",     "Est-ce que vous voulez dire la première "
                                  "pile ou la seconde pile ?" },
    { "la première",              "J'ai appelé la première pile todo." },
    { "appelez la pile corvées",  "Est-ce que vous voulez dire todo ou la "
                                  "seconde pile ?" },
    { "la seconde",               "J'ai appelé la seconde pile corvées." },
    { "quelle est la taille de todo ?",
                                  "Todo contient deux nombres." },
    { "dépilez",                  "Est-ce que vous voulez dire todo ou "
                                  "corvées ?" },
    { "aucune",                   "Je l'ai laissé." },
    { "est-ce que la pile est vide ?",
                                  "Est-ce que vous voulez dire todo ou "
                                  "corvées ?" },
    { "toutes les deux",          "Non, todo n'est pas vide.\n"
                                  "Non, corvées n'est pas vide." },
    { "videz-les",                "Est-ce que vous voulez dire todo et "
                                  "corvées ?" },
    { "non",                      "Je les ai laissés." },
    { "videz-les",                "Est-ce que vous voulez dire todo et "
                                  "corvées ?" },
    { "les deux",                 "J'ai vidé todo ; elle est vide.\n"
                                  "J'ai vidé corvées ; elle est vide." },
    { NULL, NULL }
};

// two stacks in French, a style familiar: each reply, the stack's messages
// and the session's question to tu (DS123 B, DS140 B)
static const struct dj_tests_desc_exchange dj_internal_tests_desc_fr_tu[] =
{
    { "@1 empilez",               "Empiler quoi ? Dis un nombre : empile 5." },
    { "@1 appelez la pile",       "L'appeler comment ? Dis un nom : appelle "
                                  "la pile todo." },
    { "@1 empilez 3 ou 4",        "Dis lequel : je fais une chose, pas l'une "
                                  "de deux." },
    { "@1 dépilez 3 de la pile ou 4",
                                  "Je connais une seule pile : dis la pile." },
    { "@1 empilez 3 et 4",        "J'ai empilé 3 et 4 ; 4 est au sommet." },
    { "@2 empilez 5",             "J'ai empilé 5 ; 5 est au sommet." },
    { "dépilez",                  "Est-ce que tu veux dire la première pile "
                                  "ou la seconde pile ?" },
    { "la seconde",               "J'ai dépilé 5 ; la seconde pile est vide." },
    { NULL, NULL }
};

// the same in the infinitive: the stack's messages as instructions are
// written, and the session's question to vous, which has no line for it
// (DS140 B)
static const struct dj_tests_desc_exchange dj_internal_tests_desc_fr_inf[] =
{
    { "@1 empilez",               "Empiler quoi ? Dire un nombre : "
                                  "empiler 5." },
    { "@1 appelez la pile",       "L'appeler comment ? Dire un nom : appeler "
                                  "la pile todo." },
    { "@1 empilez 3 ou 4",        "Dire lequel : je fais une chose, pas "
                                  "l'une de deux." },
    { "@1 dépilez 3 de la pile ou 4",
                                  "Je connais une seule pile : dire la pile." },
    { "@1 empilez 3 et 4",        "J'ai empilé 3 et 4 ; 4 est au sommet." },
    { "@2 empilez 5",             "J'ai empilé 5 ; 5 est au sommet." },
    { "dépilez",                  "Est-ce que vous voulez dire la première "
                                  "pile ou la seconde pile ?" },
    { "la seconde",               "J'ai dépilé 5 ; la seconde pile est vide." },
    { NULL, NULL }
};

// a style that leaves out the fold of "there are N numbers on the stack":
// that said as its variant, the rest as their facts (DS137 C, DS138 C)
static const struct dj_tests_desc_exchange dj_internal_tests_desc_unfolded[] =
{
    { "push 3 and 4",               "I pushed 3 and 4; 4 is on top." },
    { "how big is the stack?",      "There are two numbers on the stack." },
    { "is there a 3 on the stack?", "Yes, the stack holds 3." },
    { "pop 2 numbers",              "I popped 4 and 3; the stack is empty." },
    { "how big is the stack?",      "The stack is empty." },
    { NULL, NULL }
};

// D_INTERNAL_TESTS_DESC_*
//   constants: "is there a 5 on the stack?" read: its fact's meaning, and the
// meaning it said.
#define D_INTERNAL_TESTS_DESC_HOLDS_5                                          \
    "(question (clause hold (subj (np stack (det the))) (obj 5)))"
#define D_INTERNAL_TESTS_DESC_THERE_5                                          \
    "(question (clause exist (subj (np number (det a) (apposition 5))) (on "   \
    "(np stack (det the)))))"

struct dj_tests_desc_heard
{
    char   text[1024];
    size_t size;
};

/**
 * @brief A put that keeps each line, a newline between.
 *
 * @param[in,out] _context  what was heard, a struct dj_tests_desc_heard.
 * @param[in]     _text     the line.
 * @param[in]     _size     its size, in bytes.
 * @return 0: go on; 1 when the line does not fit.
 */
static int
d_internal_tests_desc_hear(
    void*       _context,
    const char* _text,
    size_t      _size
)
{
    struct dj_tests_desc_heard* heard = (struct dj_tests_desc_heard*)_context;

    // no room for the line
    if (heard->size + _size + 2u >= sizeof(heard->text))
    {
        return 1;
    }

    // a line break between lines
    if (heard->size != 0u)
    {
        heard->text[heard->size++] = '\n';
    }

    memcpy(heard->text + heard->size,
           _text,
           _size);
    heard->size += _size;
    heard->text[heard->size] = '\0';

    return 0;
}

/**
 * @brief A conversation with the minimum stack, each line checked against what
 *        it should be.
 *
 * @param[in,out] _suite      the suite the checks are counted in.
 * @param[in]     _language   the language.
 * @param[in]     _exchanges  each line said and its reply, until one said is
 *                            NULL.
 * @param[in]     _echo       1 to echo each reading; else 0.
 */
static void
d_tests_desc_converse(
    struct dj_test_suite*                _suite,
    const struct dj_desc_language*       _language,
    const struct dj_tests_desc_exchange* _exchanges,
    int                                  _echo
)
{
    struct dj_desc_style             style = { 0 };
    struct dj_tests_desc_heard       heard = { 0 };

    struct dj_desc* session = d_desc_new(_language);
    struct dj_min_stack_desc* stack = d_min_stack_desc_new(session);
    D_TEST_CHECK(_suite,
                 ( (session != NULL) &&
                   (stack != NULL) ));

    // no stack
    if (stack == NULL)
    {
        d_desc_free(session);

        return;
    }

    d_desc_style_init(&style);
    style.echo = (uint8_t)_echo;

    // each exchange
    for (size_t i = 0; _exchanges[i].said != NULL; ++i)
    {
        heard.size    = 0;
        heard.text[0] = '\0';
        (void)d_desc_converse(session,
                              _exchanges[i].said,
                              strlen(_exchanges[i].said),
                              d_min_stack_desc_receiver(stack),
                              &style,
                              d_internal_tests_desc_hear,
                              &heard);
        D_TEST_CHECK_TEXT(_suite,
                          _exchanges[i].said,
                          d_test_text_cstr(heard.text),
                          d_test_text_cstr(_exchanges[i].replied));
    }

    d_min_stack_desc_free(stack);
    d_desc_free(session);

    return;
}

/**
 * @brief A conversation with two minimum stacks in one session, offered each
 *        sentence together (d_desc_converse_group), each line checked against
 *        what it should be; a line said as "@1 ..." or "@2 ..." is offered to
 *        that stack alone.
 *
 * @param[in,out] _suite      the suite the checks are counted in.
 * @param[in]     _language   the session's language.
 * @param[in]     _exchanges  each line said and its reply, until one said is
 *                            NULL.
 * @param[in]     _clarify    D_DESC_CLARIFY_*.
 * @param[in]     _list       the list's bound.
 * @param[in]     _style      the style replies are written in; `NULL` the
 *                            session's.
 */
static void
d_tests_desc_converse_two(
    struct dj_test_suite*                _suite,
    const struct dj_desc_language*       _language,
    const struct dj_tests_desc_exchange* _exchanges,
    unsigned                             _clarify,
    unsigned                             _list,
    const struct dj_desc_style*          _style
)
{
    struct dj_tests_desc_heard     heard = { 0 };
    const struct dj_desc_receiver* group[2] = { NULL, NULL };

    struct dj_desc*           session = d_desc_new(_language);
    struct dj_min_stack_desc* first   = d_min_stack_desc_new(session);
    struct dj_min_stack_desc* second  = d_min_stack_desc_new(session);
    D_TEST_CHECK(_suite,
                 ( (session != NULL)                            &&
                   (first != NULL)                              &&
                   (second != NULL)                             &&
                   (d_desc_set_clarify(session,
                                       _clarify) == D_DESC_OK)  &&
                   (d_desc_set_clarify_list(session,
                                            _list) == D_DESC_OK) ));

    // no stacks
    if ( (first == NULL) ||
         (second == NULL) )
    {
        d_min_stack_desc_free(second);
        d_min_stack_desc_free(first);
        d_desc_free(session);

        return;
    }

    group[0] = d_min_stack_desc_receiver(first);
    group[1] = d_min_stack_desc_receiver(second);

    // each exchange: to one stack, or to both
    for (size_t i = 0; _exchanges[i].said != NULL; ++i)
    {
        const char* said = _exchanges[i].said;

        heard.size    = 0;
        heard.text[0] = '\0';

        // to one alone
        if ( (said[0] == '@') &&
             (said[1] != '\0') )
        {
            (void)d_desc_converse(session,
                                  said + 3,
                                  strlen(said + 3),
                                  group[(said[1] == '2') ? 1 : 0],
                                  _style,
                                  d_internal_tests_desc_hear,
                                  &heard);
        }
        else
        {
            (void)d_desc_converse_group(session,
                                        said,
                                        strlen(said),
                                        group,
                                        2u,
                                        _style,
                                        d_internal_tests_desc_hear,
                                        &heard);
        }

        D_TEST_CHECK_TEXT(_suite,
                          said,
                          d_test_text_cstr(heard.text),
                          d_test_text_cstr(_exchanges[i].replied));
    }

    d_min_stack_desc_free(second);
    d_min_stack_desc_free(first);
    d_desc_free(session);

    return;
}

/*
d_tests_desc_clarify_set
  A session asks as the knobs say until set; asking is off or on, and the
list's bound 0 to 255; a group of one stack takes a plural as that stack.
  Tests the following:
  - a new session's asking and bound are D_CFG_DESC_CLARIFY's and
    D_CFG_DESC_CLARIFY_LIST's
  - a mode it does not know, or a bound past 255, is refused
  - "how big are they?" offered to one stack is that stack's
*/
static void
d_tests_desc_clarify_set(
    struct dj_test_suite* _suite
)
{
    static const char* const       said = "how big are they?";
    struct dj_desc_report          report = { 0 };
    struct dj_desc_reply           reply = { 0 };
    const struct dj_desc_receiver* group[1] = { NULL };

    (void)d_test_suite_test(_suite,
                            "asking which is meant set, and a plural one "
                            "stack would take (DS92 A, DS95 A)");

    struct dj_desc*           session = d_desc_new(&dj_desc_en);
    struct dj_min_stack_desc* stack   = d_min_stack_desc_new(session);
    D_TEST_CHECK(_suite,
                 ( (stack != NULL)                                  &&
                   (d_desc_clarify(session) ==
                    (unsigned)D_CFG_DESC_CLARIFY)                   &&
                   (d_desc_clarify_list(session) ==
                    (unsigned)D_CFG_DESC_CLARIFY_LIST)              &&
                   (d_desc_set_clarify(session,
                                       2u) == D_DESC_BAD_ARGUMENT)  &&
                   (d_desc_set_clarify_list(session,
                                            256u) ==
                    D_DESC_BAD_ARGUMENT)                            &&
                   (d_desc_set_clarify(NULL,
                                       D_DESC_CLARIFY_ASK) ==
                    D_DESC_BAD_ARGUMENT)                            &&
                   (d_desc_clarify(NULL) == D_DESC_CLARIFY_OFF) ));

    // one stack, a plural: that stack's
    if (stack != NULL)
    {
        group[0] = d_min_stack_desc_receiver(stack);
        D_TEST_CHECK(_suite,
                     ( (d_desc_read(session,
                                    said,
                                    strlen(said),
                                    &report) == D_DESC_OK)        &&
                       (d_desc_offer_group(session,
                                           said,
                                           strlen(said),
                                           group,
                                           1u,
                                           &report,
                                           &reply) == D_DESC_OK)  &&
                       (reply.count == 1u) ));
    }

    d_min_stack_desc_free(stack);
    d_desc_free(session);

    return;
}

/*
d_tests_desc_cut
  A reply written into a buffer too small for it is cut between characters,
never inside one, and its length is still the whole reply's.
  Tests the following:
  - a reply cut short is cut between characters
*/
static void
d_tests_desc_cut(
    struct dj_test_suite* _suite
)
{
    static const char* const    said  = "call the stack \xC3\x89lan";
    static const char* const    whole = "I called the stack \xC3\x89lan.";
    struct dj_desc_report       report = { 0 };
    struct dj_desc_reply        reply = { 0 };
    char                        text[64] = "";
    size_t                      size     = 0;

    (void)d_test_suite_test(_suite,
                            "a reply cut short is cut between "
                            "characters");

    struct dj_desc*           session = d_desc_new(&dj_desc_en);
    struct dj_min_stack_desc* stack   = d_min_stack_desc_new(session);

    // a stack, and a reply to cut
    if ( (stack != NULL)                      &&
         (d_desc_read(session,
                      said,
                      strlen(said),
                      &report) ==
          D_DESC_OK)                          &&
         (d_desc_offer(session,
                       said,
                       strlen(said),
                       d_min_stack_desc_receiver(stack),
                       &report,
                       &reply) == D_DESC_OK)  &&
         (reply.count != 0u) )
    {
        // room for "I called the stack " and one byte of the two of its
        // capital E
        memset(text,
               'x',
               sizeof(text) - 1u);
        size = d_desc_say(session,
                          reply.say[0],
                          NULL,
                          text,
                          21u);
    }

    D_TEST_CHECK(_suite,
                 size == strlen(whole));
    D_TEST_CHECK_TEXT(_suite,
                      said,
                      d_test_text_cstr(text),
                      d_test_text_cstr("I called the stack "));

    d_min_stack_desc_free(stack);
    d_desc_free(session);

    return;
}


//==============================================================================
// 2.  EVERY REPLY READ BACK
//==============================================================================

static const char* const dj_internal_tests_desc_said[] =
{
    "describe the stack", "push 5", "push 3, 8 and 13", "what is on top?",
    "how many numbers are on the stack?", "is the stack empty?",
    "is 8 on the stack?", "is 9 on the stack?", "describe the stack",
    "pop", "pop two numbers", "push 12345", "clear the stack",
    "is the stack empty?", "how many numbers are on the stack?",
    "call the stack todo", "push 2 onto todo", "what is on todo?",
    "push 2 plus 3 times 4", "push the quantity 7 modulo 3, times 2",
    "is 2 plus 2 on top?", "pop 2 plus 1 numbers", NULL
};

/*
d_tests_desc_read_back
  Each sentence is read and offered; each term the stack says back is
written, its fact kept (d_desc_fact, DS137 C), and its writing read again: one
of the readings must be that fact.
  Tests the following:
  - every reply reads back to its term's fact, in each language
*/
static void
d_tests_desc_read_back(
    struct dj_test_suite*          _suite,
    const struct dj_desc_language* _language,
    const char* const*             _said
)
{
    struct dj_desc_report        report = { 0 };
    struct dj_desc_reply         reply = { 0 };
    const struct dj_desc_term*   kept[D_DESC_REPLY_TERMS] = { 0 };
    char                         text[D_DESC_REPLY_TERMS][512] = { 0 };
    size_t                       count = 0u;
    size_t                       i = 0u;
    size_t                       k = 0u;
    size_t                       r = 0u;
    size_t                       terms = 0;
    size_t                       back  = 0;
    int                          found = 0;

    (void)d_test_suite_test(_suite,
                            "every reply reads back to its term's fact, in "
                            "each language");

    struct dj_desc* session = d_desc_new(_language);
    struct dj_min_stack_desc* stack = d_min_stack_desc_new(session);

    // no stack
    if (stack == NULL)
    {
        D_TEST_CHECK(_suite,
                     stack != NULL);
        d_desc_free(session);

        return;
    }

    // each sentence, read and offered
    for (i = 0; _said[i] != NULL; ++i)
    {
        // one that does not read, or is refused
        if ( (d_desc_read(session,
                          _said[i],
                          strlen(_said[i]),
                          &report) !=
              D_DESC_OK) ||
             (d_desc_offer(session,
                           _said[i],
                           strlen(_said[i]),
                           d_min_stack_desc_receiver(stack),
                           &report,
                           &reply) != D_DESC_OK) )
        {
            continue;
        }

        // kept before reading again, which ends the reading's terms
        for (count = 0; count < reply.count; ++count)
        {
            kept[count] = d_desc_term_keep(session,
                                           d_desc_fact(session,
                                                       reply.say[count]));
            (void)d_desc_say(session,
                             reply.say[count],
                             NULL,
                             text[count],
                             sizeof(text[count]));
        }

        // each term it said
        for (k = 0; k < count; ++k)
        {
            ++terms;
            found = 0;

            // read back: the meaning among its readings
            if (d_desc_read(session,
                            text[k],
                            strlen(text[k]),
                            &report) ==
                D_DESC_OK)
            {
                // each reading, for the meaning
                for (r = 0;
                     ( (r < report.count) &&
                       (!found) );
                     ++r)
                {
                    found = d_desc_term_equal(report.readings[r].meaning,
                                              kept[k]);
                }
            }

            // found
            if (found)
            {
                ++back;
            }
            else
            {
                (void)d_test_suite_note(_suite,
                                        "not read back: %s",
                                        text[k]);
            }
        }
    }

    D_TEST_CHECK(_suite,
                 terms >= 15u);
    D_TEST_CHECK(_suite,
                 back == terms);

    d_min_stack_desc_free(stack);
    d_desc_free(session);

    return;
}


//==============================================================================
// 3.  NAMES AND PREFERENCES
//==============================================================================

/*
d_tests_desc_name_kept
  The stack's name is the last one given, as written, and a reply prefers
the construction the style names: "named" for "called".
  Tests the following:
  - the name kept, a construction preferred, the grammar added once
*/
static void
d_tests_desc_name_kept(
    struct dj_test_suite* _suite
)
{
    struct dj_desc*              session = d_desc_new(&dj_desc_en);
    struct dj_min_stack_desc*    stack   = d_min_stack_desc_new(session);
    struct dj_desc_style         style = { 0 };
    struct dj_tests_desc_heard   heard = { 0 };
    struct dj_desc_report        report = { 0 };
    static const char* const     named[] = { "container.stack:cl.named",
                                             NULL };

    (void)d_test_suite_test(_suite,
                            "the name kept, a construction "
                            "preferred, the grammar added once");

    // no stack
    if (stack == NULL)
    {
        D_TEST_CHECK(_suite,
                     stack != NULL);
        d_desc_free(session);

        return;
    }

    D_TEST_CHECK(_suite,
                 strcmp(d_min_stack_desc_name(stack),
                        "") == 0);
    d_desc_style_init(&style);
    style.prefer  = named;
    heard.size    = 0;
    heard.text[0] = '\0';
    (void)d_desc_converse(session,
                          "call the stack Todo",
                          19,
                          d_min_stack_desc_receiver(stack),
                          &style,
                          d_internal_tests_desc_hear,
                          &heard);
    D_TEST_CHECK_TEXT(_suite,
                      "preferred",
                      d_test_text_cstr(heard.text),
                      d_test_text_cstr("I named the stack Todo."));
    D_TEST_CHECK(_suite,
                 strcmp(d_min_stack_desc_name(stack),
                        "Todo") == 0);

    // a second stack in the session adds no second copy of the grammar, so
    // naming one reads one way, not two
    struct dj_min_stack_desc* again = d_min_stack_desc_new(session);
    D_TEST_CHECK(_suite,
                 again != NULL);
    D_TEST_CHECK(_suite,
                 d_desc_read(session,
                             "call the stack todo",
                             19,
                             &report) == D_DESC_OK);
    D_TEST_CHECK(_suite,
                 report.count == 1u);

    d_min_stack_desc_free(again);
    d_min_stack_desc_free(stack);
    d_desc_free(session);

    return;
}


//==============================================================================
// 4.  THE SECTION
//==============================================================================

/*
d_tests_desc_fold
  A session folds a variant into its fact until set not to; writing folds
always, but for the folds a style leaves out; a bad fold line is refused
(DS137 C, DS138 C).
  Tests the following:
  - a new session folds as D_CFG_DESC_FOLD says; 0 and 1 set it, 2 is
    refused
  - "is there a 5 on the stack?" folded: its meaning the fact's, and what it
    said kept; not folded: its meaning what it said
  - d_desc_fact folds a term; a term no fold fits is itself
  - a style that leaves out "container.stack:holds.there" says "There are
    two numbers on the stack.", and still "The stack is empty."
  - a fold line with no name, no " : ", no " => " or no variant, or whose
    fact has a slot its variant has not, is refused
*/
static void
d_tests_desc_fold(
    struct dj_test_suite* _suite
)
{
    static const char* const   unfold[] = { "container.stack:holds.there",
                                            NULL };
    static const char* const   bad[] =
    {
        "fold : (a $1) => (b $1)\n",
        "fold x (a $1) => (b $1)\n",
        "fold x : (a $1) (b $1)\n",
        "fold x : => (b a)\n",
        "fold x :  => (b a)\n",
        "fold x : (a $1) => (b $2)\n"
    };
    struct dj_desc_report      report = { 0 };
    struct dj_desc_style       style = { 0 };
    struct dj_tests_desc_heard heard = { 0 };
    const char*                said = "is there a 5 on the stack?";
    char                       why[256] = { 0 };
    char                       meaning[256] = { 0 };
    char                       as_said[256] = { 0 };

    struct dj_desc* session = d_desc_new(&dj_desc_en);
    struct dj_min_stack_desc* stack = d_min_stack_desc_new(session);
    D_TEST_CHECK(_suite,
                 ( (stack != NULL)                               &&
                   (d_desc_fold(session) == D_CFG_DESC_FOLD)     &&
                   (d_desc_set_fold(session,
                                    2u) == D_DESC_BAD_ARGUMENT)  &&
                   (d_desc_set_fold(NULL,
                                    1u) == D_DESC_BAD_ARGUMENT)  &&
                   (d_desc_fold(NULL) == 0u)                     &&
                   (d_desc_set_fold(session,
                                    1u) == D_DESC_OK)            &&
                   (d_desc_fold(session) == 1u) ));

    // no stack
    if (stack == NULL)
    {
        d_desc_free(session);

        return;
    }

    // folded: the fact's meaning, what was said kept
    D_TEST_CHECK(_suite,
                 (d_desc_read(session,
                              said,
                              strlen(said),
                              &report) == D_DESC_OK));
    (void)d_desc_term_write(session,
                            report.readings[0].meaning,
                            meaning,
                            sizeof(meaning));
    (void)d_desc_term_write(session,
                            report.readings[0].said,
                            as_said,
                            sizeof(as_said));
    D_TEST_CHECK_TEXT(_suite,
                      "folded",
                      d_test_text_cstr(meaning),
                      d_test_text_cstr(D_INTERNAL_TESTS_DESC_HOLDS_5));
    D_TEST_CHECK_TEXT(_suite,
                      "said",
                      d_test_text_cstr(as_said),
                      d_test_text_cstr(D_INTERNAL_TESTS_DESC_THERE_5));
    D_TEST_CHECK(_suite,
                 ( (d_desc_term_equal(d_desc_fact(session,
                                                  report.readings[0].said),
                                      report.readings[0].meaning)) &&
                   (d_desc_fact(session,
                                report.readings[0].meaning)
                    == report.readings[0].meaning) ));

    // not folded: its meaning what it said
    D_TEST_CHECK(_suite,
                 ( (d_desc_set_fold(session,
                                    0u) == D_DESC_OK) &&
                   (d_desc_read(session,
                                said,
                                strlen(said),
                                &report) == D_DESC_OK) ));
    (void)d_desc_term_write(session,
                            report.readings[0].meaning,
                            meaning,
                            sizeof(meaning));
    D_TEST_CHECK_TEXT(_suite,
                      "not folded",
                      d_test_text_cstr(meaning),
                      d_test_text_cstr(D_INTERNAL_TESTS_DESC_THERE_5));
    D_TEST_CHECK(_suite,
                 (d_desc_set_fold(session,
                                  1u) == D_DESC_OK));

    d_desc_style_init(&style);
    style.unfold = unfold;

    // a fold left out: said as its variant; the rest as their facts
    for (size_t i = 0; dj_internal_tests_desc_unfolded[i].said != NULL; ++i)
    {
        heard.size    = 0;
        heard.text[0] = '\0';
        (void)d_desc_converse(session,
                              dj_internal_tests_desc_unfolded[i].said,
                              strlen(dj_internal_tests_desc_unfolded[i].said),
                              d_min_stack_desc_receiver(stack),
                              &style,
                              d_internal_tests_desc_hear,
                              &heard);
        D_TEST_CHECK_TEXT(_suite,
                          dj_internal_tests_desc_unfolded[i].said,
                          d_test_text_cstr(heard.text),
                          d_test_text_cstr(
                              dj_internal_tests_desc_unfolded[i].replied));
    }

    // a slip said back as the fact's one sentence (L22 A)
    D_TEST_CHECK(_suite,
                 (d_desc_read(session,
                              "the stack have no numbers",
                              25u,
                              &report) == D_DESC_OK));
    D_TEST_CHECK_TEXT(_suite,
                      "the stack have no numbers",
                      d_test_text_cstr(report.read_as),
                      d_test_text_cstr("(I read that as: The stack is "
                                       "empty.)"));

    // each bad fold line, refused
    for (size_t i = 0; i < sizeof(bad) / sizeof(bad[0]); ++i)
    {
        D_TEST_CHECK(_suite,
                     (d_desc_grammar(session,
                                     bad[i],
                                     strlen(bad[i]),
                                     why,
                                     sizeof(why)) == 1));
    }

    d_min_stack_desc_free(stack);
    d_desc_free(session);

    return;
}

/*
d_tests_desc_fold_parts
  A fact's other parts folded with it: its tense, a modal and not (DS212 A).
  Tests the following:
  - "there is not a number on the stack" and "isn't there a number on the
    stack?" written as the stack's fact with not, "The stack does not hold a
    number." and "Does the stack not hold a number?"
  - "there was a number on the stack" written "The stack held a number.", and
    "there were no numbers on the stack" "The stack was empty."
*/
static void
d_tests_desc_fold_parts(
    struct dj_test_suite* _suite
)
{
    // each sentence, and how English writes its first reading
    static const char* const said[] =
    {
        "there is not a number on the stack",
        "The stack does not hold a number.",
        "isn't there a number on the stack?",
        "Does the stack not hold a number?",
        "there was a number on the stack",
        "The stack held a number.",
        "there were no numbers on the stack",
        "The stack was empty.",
        NULL
    };
    struct dj_desc_report     report   = { 0 };
    char                      out[256] = { 0 };
    struct dj_desc*           session  = d_desc_new(&dj_desc_en);
    struct dj_min_stack_desc* stack    = d_min_stack_desc_new(session);

    D_TEST_CHECK(_suite,
                 (stack != NULL));

    // each sentence: read, and its first reading written
    for (size_t i = 0;
         ( (stack != NULL) &&
           (said[i] != NULL) );
         i += 2u)
    {
        out[0] = '\0';

        // read: its first reading written
        if (d_desc_read(session,
                        said[i],
                        strlen(said[i]),
                        &report) == D_DESC_OK)
        {
            (void)d_desc_say(session,
                             report.readings[0].meaning,
                             NULL,
                             out,
                             sizeof(out));
        }

        D_TEST_CHECK_TEXT(_suite,
                          said[i],
                          d_test_text_cstr(out),
                          d_test_text_cstr(said[i + 1u]));
    }

    d_min_stack_desc_free(stack);
    d_desc_free(session);

    return;
}

/**
 * @brief The stack's logic forms (desc_logic.h; DS99 A): each way to say a
 *        thing answered as one, in English and in French, and said back as its
 *        one sentence where the session says what was meant; and in a session
 *        whose own words do not read each of the stack's templates.
 *
 * @param[in,out] _suite  the suite the checks are counted in.
 */
static void
d_tests_desc_one(
    struct dj_test_suite* _suite
)
{
    static const char          own[]   = "verb describe frame=obj\n"
                                         "verb undo past=undid frame=obj\n";
    struct dj_tests_desc_heard heard   = { 0 };
    struct dj_desc_lexicon*    words   = d_desc_lexicon_new(&dj_desc_en,
                                                            "own");
    struct dj_desc*            session = d_desc_new(&dj_desc_en);
    struct dj_min_stack_desc*  stack   = d_min_stack_desc_new(session);

    (void)d_test_suite_test(_suite,
                            "each way to say a thing answered as one, and "
                            "words defined by a sentence (DS99 A)");
    d_tests_desc_converse(_suite,
                          &dj_desc_en,
                          dj_internal_tests_desc_one,
                          0);
    d_tests_desc_converse(_suite,
                          &dj_desc_fr,
                          dj_internal_tests_desc_one_fr,
                          0);
    d_tests_desc_converse(_suite,
                          &dj_desc_en,
                          dj_internal_tests_desc_where,
                          0);
    d_tests_desc_converse(_suite,
                          &dj_desc_fr,
                          dj_internal_tests_desc_where_fr,
                          0);
    d_tests_desc_converse(_suite,
                          &dj_desc_en,
                          dj_internal_tests_desc_several,
                          0);
    d_tests_desc_converse(_suite,
                          &dj_desc_fr,
                          dj_internal_tests_desc_several_fr,
                          0);

    (void)d_test_suite_test(_suite,
                            "yes and no of a question with a not and the "
                            "same without (DS218 A)");
    d_tests_desc_converse(_suite,
                          &dj_desc_en,
                          dj_internal_tests_desc_nots,
                          0);
    d_tests_desc_converse(_suite,
                          &dj_desc_fr,
                          dj_internal_tests_desc_nots_fr,
                          0);

    (void)d_test_suite_test(_suite,
                            "each said back as what was meant");

    // what was meant said back, where it was said otherwise
    D_TEST_CHECK(_suite,
                 ( (stack != NULL) &&
                   (d_desc_set_meant(session,
                                     1u) == D_DESC_OK) ));
    (void)d_desc_converse(session,
                          "add 5 to the stack. push 6. how big is it?",
                          42u,
                          d_min_stack_desc_receiver(stack),
                          NULL,
                          d_internal_tests_desc_hear,
                          &heard);
    D_TEST_CHECK_TEXT(_suite,
                      "what was meant, before each reply",
                      d_test_text_cstr(heard.text),
                      d_test_text_cstr(
                          "(I read that as: Push 5.)\n"
                          "I pushed 5; 5 is on top.\n"
                          "I pushed 6; 6 is on top.\n"
                          "(I read that as: How many numbers does the stack "
                          "hold?)\n"
                          "The stack holds two numbers."));

    // a command and a question in one sentence, each in turn, and the
    // question left where the command is not done (DS217 A)
    (void)d_desc_set_meant(session,
                           0u);
    memset(&heard,
           0,
           sizeof(heard));
    (void)d_desc_converse(session,
                          "push 7 and what is on top? push a box and what is "
                          "on top?",
                          57u,
                          d_min_stack_desc_receiver(stack),
                          NULL,
                          d_internal_tests_desc_hear,
                          &heard);
    D_TEST_CHECK_TEXT(_suite,
                      "a command, then a question, each in turn",
                      d_test_text_cstr(heard.text),
                      d_test_text_cstr("I pushed 7; 7 is on top.\n"
                                       "7 is on top.\n"
                                       "A stack of numbers takes numbers "
                                       "only."));
    d_min_stack_desc_free(stack);
    d_desc_free(session);

    // "undo" and "describe" need an object in this session's own words, so
    // the templates that leave it out do not read there
    (void)d_test_suite_test(_suite,
                            "a session whose own words read one of its "
                            "templates not at all, answered by the rest");
    memset(&heard,
           0,
           sizeof(heard));
    session = d_desc_new(&dj_desc_en);
    D_TEST_CHECK(_suite,
                 ( (d_desc_lexicon_load(words,
                                        own,
                                        strlen(own),
                                        NULL,
                                        0u) == 0) &&
                   (d_desc_use(session,
                               words) == D_DESC_OK) ));
    stack = d_min_stack_desc_new(session);
    D_TEST_CHECK(_suite,
                 stack != NULL);
    (void)d_desc_converse(session,
                          "push 5. is 5 on the stack? undo. undo that.",
                          43u,
                          d_min_stack_desc_receiver(stack),
                          NULL,
                          d_internal_tests_desc_hear,
                          &heard);
    D_TEST_CHECK_TEXT(_suite,
                      "each but the one it does not read",
                      d_test_text_cstr(heard.text),
                      d_test_text_cstr(
                          "I pushed 5; 5 is on top.\n"
                          "Yes, the stack holds 5.\n"
                          "'undo' needs an object.\n"
                          "I undid that; the stack is empty."));

    d_min_stack_desc_free(stack);
    d_desc_free(session);
    d_desc_lexicon_free(words);

    return;
}

/*
d_tests_desc_min_stack
  The minimum stack spoken to.
  Tests the following:
  - a conversation, in the default style
  - a conversation, echoed
  - sums pushed as their values, refused where they have none it holds, asked
    about and counted
  - the top compared with a number or a sum, yes or no (DS64 A)
  - how many, how big, what is on top and whether it holds a number, asked
    the ways English asks them (DS88 A, DS89 A, DS90 A)
  - the stack's size and top by its possessive, "of it", "what size is it?"
    and "nonempty" (DS91 A)
  - two stacks offered each sentence together: refused and named where the
    session does not ask, asked about where it does, answered by place, name
    or kind; "which one?"; it, this, that, they and them; a list's bound
    (DS92 A to DS95 A); each reply naming its stack by its name, or its place
    where the style says (DS139 C)
  - one meaning for each fact (DS137 C, DS138 C)
  - d_tests_desc_one (DS99 A)
  - the stack named, its name a live word
  - what it does not handle, refused and never done (T7)
*/
void
d_tests_desc_min_stack(
    struct dj_test_suite* _suite
)
{
    struct dj_desc_style placed = { 0 };

    (void)d_test_suite_block(_suite,
                             "min_stack_desc");

    (void)d_test_suite_test(_suite,
                            "a conversation, in the default style");
    d_tests_desc_converse(_suite,
                          &dj_desc_en,
                          dj_internal_tests_desc_talk,
                          0);

    (void)d_test_suite_test(_suite,
                            "a conversation, echoed");
    d_tests_desc_converse(_suite,
                          &dj_desc_en,
                          dj_internal_tests_desc_echoed,
                          1);

    (void)d_test_suite_test(_suite,
                            "sums pushed as their values, refused "
                            "where they have none it holds, asked about "
                            "and counted");
    d_tests_desc_converse(_suite,
                          &dj_desc_en,
                          dj_internal_tests_desc_sums,
                          0);

    (void)d_test_suite_test(_suite,
                            "the top compared with a number or a sum, "
                            "yes or no (DS64 A)");
    d_tests_desc_converse(_suite,
                          &dj_desc_en,
                          dj_internal_tests_desc_compared,
                          0);

    (void)d_test_suite_test(_suite,
                            "how many, how big, what is on top and "
                            "whether it holds a number, asked the ways "
                            "English asks them (DS88 A, DS89 A, DS90 A)");
    d_tests_desc_converse(_suite,
                          &dj_desc_en,
                          dj_internal_tests_desc_asked,
                          0);

    (void)d_test_suite_test(_suite,
                            "the stack's size and top by its possessive, "
                            "\"of it\", \"what size is it?\" and "
                            "\"nonempty\" (DS91 A)");
    d_tests_desc_converse(_suite,
                          &dj_desc_en,
                          dj_internal_tests_desc_owned,
                          0);

    (void)d_test_suite_test(_suite,
                            "the stack's other words for what it does, and "
                            "requests asked politely (DS98 A)");
    d_tests_desc_converse(_suite,
                          &dj_desc_en,
                          dj_internal_tests_desc_other,
                          0);

    (void)d_test_suite_test(_suite,
                            "the stack spoken to in British English (L34 B)");
    d_tests_desc_converse(_suite,
                          &dj_desc_en_gb,
                          dj_internal_tests_desc_british,
                          0);

    (void)d_test_suite_test(_suite,
                            "the sentences DS97 A's six shapes read, each "
                            "answered; a receiver first or a particle where "
                            "English has none not read (DS97 A)");
    d_tests_desc_converse(_suite,
                          &dj_desc_en,
                          dj_internal_tests_desc_shapes,
                          0);

    (void)d_test_suite_test(_suite,
                            "the French line's other shapes on DS97 A's: "
                            "said last or after, left, things named by "
                            "their values, a particle before its object, "
                            "\"any\" asked alone; each answered (DS105 C)");
    d_tests_desc_converse(_suite,
                          &dj_desc_en,
                          dj_internal_tests_desc_french,
                          0);

    (void)d_test_suite_test(_suite,
                            "a pop said with \"away\" or \"out\" (DS112 A)");
    d_tests_desc_converse(_suite,
                          &dj_desc_en,
                          dj_internal_tests_desc_pop_ways,
                          0);

    (void)d_test_suite_test(_suite,
                            "commands with a condition, choices, and "
                            "commands not to do a thing (DS114 A)");
    d_tests_desc_converse(_suite,
                          &dj_desc_en,
                          dj_internal_tests_desc_if,
                          0);

    (void)d_test_suite_test(_suite,
                            "ranges, repeats and undo, each done or refused "
                            "(DS118 A)");
    d_tests_desc_converse(_suite,
                          &dj_desc_en,
                          dj_internal_tests_desc_repeats,
                          0);

    (void)d_test_suite_test(_suite,
                            "a question said under a verb of telling or "
                            "knowing, handed on as the question it asks; "
                            "each answered (DS110 C)");
    d_tests_desc_converse(_suite,
                          &dj_desc_en,
                          dj_internal_tests_desc_asked_q,
                          0);

    (void)d_test_suite_test(_suite,
                            "the stack spoken to in French (DS120)");
    d_tests_desc_converse(_suite,
                          &dj_desc_fr,
                          dj_internal_tests_desc_in_french,
                          0);

    (void)d_test_suite_test(_suite,
                            "English as it is also said: counts with a "
                            "bound, tags, adverbs before the verb, and lists "
                            "(DS114 A)");
    d_tests_desc_converse(_suite,
                          &dj_desc_en,
                          dj_internal_tests_desc_also,
                          0);

    (void)d_test_suite_test(_suite,
                            "two stacks offered each sentence together, the "
                            "session not asking: refused, named (DS92 A)");
    d_tests_desc_converse_two(_suite,
                              &dj_desc_en,
                              dj_internal_tests_desc_two_off,
                              D_DESC_CLARIFY_OFF,
                              0u,
                              NULL);

    (void)d_test_suite_test(_suite,
                            "two stacks, the session asking which is meant "
                            "(DS92 A, DS94 A, DS95 A)");
    d_tests_desc_converse_two(_suite,
                              &dj_desc_en,
                              dj_internal_tests_desc_two_ask,
                              D_DESC_CLARIFY_ASK,
                              0u,
                              NULL);

    (void)d_test_suite_test(_suite,
                            "two stacks, a question about fewer than the "
                            "list's bound answered for each (DS93 A)");
    d_tests_desc_converse_two(_suite,
                              &dj_desc_en,
                              dj_internal_tests_desc_two_list,
                              D_DESC_CLARIFY_ASK,
                              3u,
                              NULL);

    (void)d_test_suite_test(_suite,
                            "two stacks with no names, called and answered "
                            "by their place (DS92 A)");
    d_tests_desc_converse_two(_suite,
                              &dj_desc_en,
                              dj_internal_tests_desc_unnamed,
                              D_DESC_CLARIFY_ASK,
                              0u,
                              NULL);

    (void)d_test_suite_test(_suite,
                            "two stacks with names, a reply naming each by "
                            "its place where the style says (DS139 C)");
    d_desc_style_init(&placed);
    placed.named = D_DESC_NAMED_PLACE;
    d_tests_desc_converse_two(_suite,
                              &dj_desc_en,
                              dj_internal_tests_desc_two_place,
                              D_DESC_CLARIFY_ASK,
                              3u,
                              &placed);

    (void)d_test_suite_test(_suite,
                            "two stacks in French, asked which is meant and "
                            "answered by place, by \"les deux\" and by "
                            "\"aucune\" (DS128 A)");
    d_tests_desc_converse_two(_suite,
                              &dj_desc_fr,
                              dj_internal_tests_desc_two_fr,
                              D_DESC_CLARIFY_ASK,
                              0u,
                              NULL);

    (void)d_test_suite_test(_suite,
                            "two stacks in French, familiar and in the "
                            "infinitive: the stack's messages in the reply's "
                            "address (DS140 B)");
    d_desc_style_init(&placed);
    placed.address = (uint8_t)D_DESC_ADDRESS_FAMILIAR;
    d_tests_desc_converse_two(_suite,
                              &dj_desc_fr,
                              dj_internal_tests_desc_fr_tu,
                              D_DESC_CLARIFY_ASK,
                              0u,
                              &placed);
    placed.address = (uint8_t)D_DESC_ADDRESS_INFINITIVE;
    d_tests_desc_converse_two(_suite,
                              &dj_desc_fr,
                              dj_internal_tests_desc_fr_inf,
                              D_DESC_CLARIFY_ASK,
                              0u,
                              &placed);
    d_tests_desc_clarify_set(_suite);

    (void)d_test_suite_test(_suite,
                            "one meaning for each fact: a variant read as its "
                            "fact's, said as its one sentence, but for the "
                            "folds a style leaves out (DS137 C, DS138 C)");
    d_tests_desc_fold(_suite);

    (void)d_test_suite_test(_suite,
                            "a fact's other parts folded with it: its tense, "
                            "a modal and not (DS212 A)");
    d_tests_desc_fold_parts(_suite);
    d_tests_desc_one(_suite);

    (void)d_test_suite_test(_suite,
                            "the stack named, its name a live word");
    d_tests_desc_converse(_suite,
                          &dj_desc_en,
                          dj_internal_tests_desc_named,
                          0);
    d_tests_desc_name_kept(_suite);
    d_tests_desc_cut(_suite);

    (void)d_test_suite_test(_suite,
                            "what it does not handle, refused and "
                            "never done (T7)");
    d_tests_desc_converse(_suite,
                          &dj_desc_en,
                          dj_internal_tests_desc_probes,
                          0);

    d_tests_desc_read_back(_suite,
                           &dj_desc_en,
                           dj_internal_tests_desc_said);

    return;
}
