// #include <catch2/catch_test_macros.hpp>
// #include <iostream>
//
// #define private public // HOLY MOLY THIS WAS SO HELPFUL THANK GODDDDDDD
// // change if you choose to use a different header name
// #include "CampusCompass.h"
//
// using namespace std;
//
// // the syntax for defining a test is below. It is important for the name to be
// // unique, but you can group multiple tests with [tags]. A test can have
// // [multiple][tags] using that syntax.
// // TEST_CASE("Example Test Name - Change me!", "[tag]") {
// //   // instantiate any class members that you need to test here
// //   int one = 1;
// //
// //   // anything that evaluates to false in a REQUIRE block will result in a
// //   // failing test
// //   REQUIRE(one == 0); // fix me!
// //
// //   // all REQUIRE blocks must evaluate to true for the whole test to pass
// //   REQUIRE(false); // also fix me!
// // }
// //
// // TEST_CASE("Test 2", "[tag]") {
// //   // you can also use "sections" to share setup code between tests, for example:
// //   int one = 1;
// //
// //   SECTION("num is 2") {
// //     int num = one + 1;
// //     REQUIRE(num == 2);
// //   };
// //
// //   SECTION("num is 3") {
// //     int num = one + 2;
// //     REQUIRE(num == 3);
// //   };
// //
// //   // each section runs the setup code independently to ensure that they don't
// //   // affect each other
// // }
// //
// // // Refer to Canvas for a list of required tests.
// // // We encourage you to write more than required to ensure proper functionality, but only the ones on Canvas will be graded.
// //
// // // See the following for an example of how to easily test your output.
// // // Note that while this works, I recommend also creating plenty of unit tests for particular functions within your code.
// // // This pattern should only be used for final, end-to-end testing.
// //
// // // This uses C++ "raw strings" and assumes your CampusCompass outputs a string with
// // //   the same thing you print.
// // TEST_CASE("Example CampusCompass Output Test", "[flag]") {
// //   // the following is a "raw string" - you can write the exact input (without
// //   //   any indentation!) and it should work as expected
// //   // this is based on the input and output of the first public test case
// //   string input = R"(6
// // insert "Student A" 10000001 1 1 COP3502
// // insert "Student B" 10000002 1 1 COP3502
// // insert "Student C" 10000003 1 2 COP3502 MAC2311
// // dropClass 10000001 COP3502
// // remove 10000001
// // removeClass COP3502
// // )";
// //
// //   string expectedOutput = R"(successful
// // successful
// // successful
// // successful
// // unsuccessful
// // 2
// // )";
// //
// //   string actualOutput;
// //
// //   // somehow pass your input into your CampusCompass and parse it to call the
// //   // correct functions, for example:
// //   /*
// //   CampusCompass c;
// //   c.parseInput(input)
// //   // this would be some function that sends the output from your class into a string for use in testing
// //   actualOutput = c.getStringRepresentation()
// //   */
// //
// //   REQUIRE(actualOutput == expectedOutput);
// // }
//
// TEST_CASE("CSV Parsing", "[flag]") { // can someone please comment on my submission how to actually use the flags lol
//   CampusCompass p;
//   REQUIRE(p.ParseCSV("../data/edges.csv", "../data/classes.csv"));
//   SECTION("Name") {
//     REQUIRE(p.validateName("Will P"));
//     REQUIRE(p.validateName("AaBbCcDdEeFfGgHhIiJjKkLlMmNnOoPpQqRrSsTtUuVvWwXxYyZz "));
//     REQUIRE(!p.validateName("xXx_d00mS14yr_xXx")); // 2016 called
//   }
//   SECTION("Registered") {
//     p.insert("Will P", 12345678, 50,{"COP3503", "CEN3031", "MAC2312"});
//     REQUIRE(p.validateEnrolled(12345678));
//     REQUIRE(!p.validateEnrolled(91919191));
//   }
//   SECTION("UFID") { // non-int checking is done outside this function
//     REQUIRE(p.validateUFID(12345678));
//     REQUIRE(p.validateUFID(90909090));
//     REQUIRE(!p.validateUFID(999999));
//     REQUIRE(!p.validateUFID(1111111111));
//   }
//   SECTION("Class") {
//     REQUIRE(p.validateClass("COP3503"));
//     REQUIRE(p.validateClass("MAC2312"));
//     REQUIRE(!p.validateClass("TheFitnessGramPacerTest"));
//     REQUIRE(!p.validateClass("COP 3503"));
//     REQUIRE(!p.validateClass("CO3503P"));
//     REQUIRE(!p.validateClass("COP3505"));
//   }
//   SECTION("Location") {
//     REQUIRE(p.validateLocation(1));
//     REQUIRE(!p.validateLocation(57));
//   }
//   SECTION("Adjacent") {
//     REQUIRE(p.validateAdjacent(5,6));
//     p.toggleEdges({{5,6}});
//     REQUIRE(!p.validateAdjacent(5,6));
//   }
//
// }
//
// TEST_CASE("Simple Commands", "[flag]") {
//   CampusCompass c;
//   c.ParseCSV("../data/edges.csv", "../data/classes.csv");
//   REQUIRE(c.insert("Will P", 12345678, 50,{"COP3503", "CEN3031", "MAC2312"}));
//   SECTION("remove") {
//     REQUIRE(c.remove(12345678)); // now, we can insert someone with that ufid no problem
//     REQUIRE(c.insert("Will P", 12345678, 50,{"COP3503", "CEN3031", "MAC2312"}));
//   }
//   SECTION("dropClass") {
//     REQUIRE(c.dropClass(12345678, "CEN3031"));
//     REQUIRE(!c.dropClass(12345678, "CEN3031")); // can't drop it again
//   }
//   SECTION("replaceClass") {
//     REQUIRE(c.replaceClass(12345678, "MAC2312", "PHY2048"));
//     REQUIRE(c.replaceClass(12345678, "PHY2048", "MAC2312")); // should be able to switch back
//   }
//   SECTION("removeClass") {
//     REQUIRE(c.removeClass("COP3503") == 1);
//     REQUIRE(c.removeClass("COP3503") == -1);  // can't do it again
//   }
//   SECTION("toggleEdgesClosure") {
//     REQUIRE(c.toggleEdges({make_pair(3,4), make_pair(6,3), make_pair(6,43)}));
//     REQUIRE(c.checkEdgeBad(4,3));
//     REQUIRE(c.checkEdgeBad(3,6)); // edges should be "bad"
//     REQUIRE(c.checkEdgeBad(43,6));
//   }
//   SECTION("checkEdgeStatus") {
//     REQUIRE(!c.checkEdgeBad(20,8));
//   }
// }
//
// TEST_CASE("Command Error Checking", "[flag]") {
//   CampusCompass c;
//   c.ParseCSV("../data/edges.csv", "../data/classes.csv");
//   c.insert("Will P", 12345678, 50,{"COP3503", "CEN3031", "MAC2312"});
//   SECTION("Insert: Unique UFID") {
//     REQUIRE(!c.insert("Will P", 12345678, 50,{"COP3503", "CEN3031", "MAC2312"}));
//   }
//   SECTION("Insert: Valid Data") { // it being a number is also checked by the parsing
//     REQUIRE(!c.insert("Will P", 1234578, 50,{"COP3503", "CEN3031", "MAC2312"}));
//     REQUIRE(!c.insert("Will P", 123457899, 50,{"COP3503", "CEN3031", "MAC2312"}));
//     REQUIRE(!c.insert("Will P", 12345678, 800,{"COP3503", "CEN3031", "MAC2312"}));
//     REQUIRE(!c.insert("Supernova298", 12345678, 50,{"COP3503", "CEN3031", "MAC2312"}));
//   }
//   SECTION("Insert: Valid Classes") {
//     REQUIRE(!c.insert("Will P", 12345678, 50,{"BAD2020", "CEN3031", "MAC2312"}));
//     REQUIRE(!c.insert("Will P", 12345678, 50,{"DEFINITELY@AVALIDCLASS", "CEN3031", "MAC2312"}));
//     REQUIRE(!c.insert("Will P", 12345678, 50,{"COP3503", "CEN3031", "MAC2312", "COP3502", "COP3504", "COP3530", "MAC2313"}));
//   }
//   SECTION("Remove: DNE") {
//     REQUIRE(!c.remove(54545454));
//   }
//   // need to add the rest
// }
//
// TEST_CASE("Shortest Edges and Student Zone","[flag]") {
//   CampusCompass c;
//   c.ParseCSV("../data/edges.csv", "../data/classes.csv");
//   c.insert("Will P", 12345678, 50,{"COP3503", "CEN3031", "MAC2312"});
//   vector<string> expectedClean = {"Time For Shortest Edges: Will P", "CEN3031: 29", "COP3503: 29", "MAC2312: 22"};
//   vector<string> actualClean = c.printShortestEdges(12345678);
//   REQUIRE(expectedClean == actualClean);
//   REQUIRE(c.printStudentZone(12345678) == 31);
//   REQUIRE(c.toggleEdges({{18,15},{18,17}, {18,25}, {18,34}}));
//   vector<string> expected = {"Time For Shortest Edges: Will P", "CEN3031: 29", "COP3503: 29", "MAC2312: -1"};
//   vector<string> actual = c.printShortestEdges(12345678);
//   REQUIRE(expected == actual);
//   REQUIRE(c.printStudentZone(12345678) == 29);
// }
//
// TEST_CASE("Command Parsing") {
//   CampusCompass c;
//   c.ParseCSV("../data/edges.csv", "../data/classes.csv");
//   string insert = R"(insert "Will P" 12345678 50 3 COP3503 CEN3031 MAC2312)";
//   string insertActual = c.ParseCommand(insert);
//   string insertExpected = R"(successful)";
//   REQUIRE(insertActual == insertExpected);
//
// }
