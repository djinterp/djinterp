/*******************************************************************************
* djinterp [db]                                            neo4j_face_misuse.cpp
*
* What the Neo4j layer's C++ face must refuse when it is compiled.
*   With D_TESTS_NEO4J_FACE_MISUSE defined as one of the numbers below, this
* file misuses the face in one way, and must not compile; without it, the uses
* beside them compile. scripts/ci/check_db_neo4j.sh compiles it so, from the
* level each is refused at, and looks for the face's words where the compiler
* gives them. It is compiled, never linked, and stands outside the leaf.
*     1   a face copied: it owns its handle
*     2   a pointer as a parameter's value, which would else be true
*     3   a character as one, which is neither a number nor a text here
*     4   an unsigned integer that may pass Neo4j's signed 64 bits
*     5   a vector of numbers Neo4j has none of
*     6   a std::string through C's `...` (C++11)
*     7   a std::string as a format, which goes through runtime_format (C++11)
*     8   a guard made and dropped at once (C++17, its warning an error)
*     9   a literal format its argument does not match (C++20)
*     10  %T, which Cypher's dialect has not (C++20)
*     11  a savepoint guard, which Neo4j cannot have (C++20)
*
*
* requires:  C++98 <--> C++26
* path:      /tests/djinterp/modules/db/cpp/neo4j/neo4j_face_misuse.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.28
*******************************************************************************/
// std
#include <string>  // std::string
// djinterp
#include "../../../../../../inc/djinterp/modules/db/cpp/neo4j/neo4j_face.hpp"  // under test


// D_TESTS_NEO4J_FACE_MISUSE
//   knob: which misuse to make; 0, none.
#ifndef D_TESTS_NEO4J_FACE_MISUSE
    #define D_TESTS_NEO4J_FACE_MISUSE 0
#endif  // D_TESTS_NEO4J_FACE_MISUSE

namespace face = djinterp::db::face;

/**
 * @brief The misuse chosen, beside the uses it is a slip from.
 *
 * @param[in,out] _db    a face.
 * @param[in]     _name  a name.
 * @return a result of the layer's.
 */
int
d_tests_neo4j_face_misused(
    face::DNeo4j&      _db,
    const std::string& _name
);

/*
d_tests_neo4j_face_misused
  Each branch is a line that must not compile, or what should stand there.
*/
int
d_tests_neo4j_face_misused(
    face::DNeo4j&      _db,
    const std::string& _name
)
{
    const int                   number  = 1;
    const float                 reals[] = { 0.5f };
    const face::DNeo4jParameter used[]  =
    {
        face::DNeo4jParameter("name",
                              _name),
        face::DNeo4jParameter("number",
                              number),
        face::DNeo4jParameter("reals",
                              face::DNeo4jValueArg::vector_of(reals))
    };

    // read by some of the branches alone
    (void)used;

#if (D_TESTS_NEO4J_FACE_MISUSE == 1)
    face::DNeo4j copied(_db);

    return copied.exec_params("RETURN $name",
                              used);
#elif (D_TESTS_NEO4J_FACE_MISUSE == 2)
    const face::DNeo4jParameter wrong[] =
    {
        face::DNeo4jParameter("number",
                              &number)
    };

    return _db.exec_params("RETURN $number",
                           wrong);
#elif (D_TESTS_NEO4J_FACE_MISUSE == 3)
    return static_cast<int>(face::DNeo4jValueArg('a').type);
#elif (D_TESTS_NEO4J_FACE_MISUSE == 4)
    return static_cast<int>(face::DNeo4jValueArg(_name.size()).type);
#elif (D_TESTS_NEO4J_FACE_MISUSE == 5)
    const bool flags[] = { true, false };

    return static_cast<int>(face::DNeo4jValueArg::vector_of(flags).type);
#elif (D_TESTS_NEO4J_FACE_MISUSE == 6)
    return _db.execf("CREATE (:%I)",
                     _name);
#elif (D_TESTS_NEO4J_FACE_MISUSE == 7)
    return _db.execf(_name,
                     1);
#elif (D_TESTS_NEO4J_FACE_MISUSE == 8)
    face::DTransaction<face::DNeo4j>{_db};

    return 0;
#elif (D_TESTS_NEO4J_FACE_MISUSE == 9)
    return _db.execf("CREATE ({n: %d})",
                     "one");
#elif (D_TESTS_NEO4J_FACE_MISUSE == 10)
    return _db.execf("CREATE (:%T)",
                     "a",
                     "b");
#elif (D_TESTS_NEO4J_FACE_MISUSE == 11)
    face::DSavepoint<face::DNeo4j> step(_db,
                                        "step");

    return step.result();
#else
    return _db.exec_params("RETURN $name, $number, $reals",
                           used);
#endif
}
