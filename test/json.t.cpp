////////////////////////////////////////////////////////////////////////////////
//
// Copyright 2016 - 2017, 2019 - 2021, 2023, Gothenburg Bit Factory.
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included
// in all copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
// OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL
// THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.
//
// https://opensource.org/license/mit
//
////////////////////////////////////////////////////////////////////////////////

#include <JSON.h>
#include <memory>
#include <cstdlib>
#include <iostream>
#include <test.h>

const char *positive_tests[] =
{
  "{}",

  "    {    }    ",

  "[]",

  "{\"one\":1}",

  "{\n\"one\"\n:\n1\n}\n",

  "  {  \"one\"  :  1  }  ",

  "{\"name\":123, \"array\":[1,2,3.4], \"object\":{\"m1\":\"v1\", \"m2\":\"v2\"}}",

  "{\"name\":\"value\",\"array\":[\"one\",\"two\"],\"object\":{\"name2\":123,\"literal\":false}}",

  "{\n"
    "\"ticket\": { \"type\":\"add\", \"client\":\"taskwarrior 2.x\"},\n"
    "\"auth\":   { \"user\":\"paul\", \"org\":\"gbf\", \"key\":\".........\",\n"
    "            \"locale\":\"en-US\" },\n"
    "\n"
    "\"add\":    { \"description\":\"Wash the dog\",\n"
    "            \"project\":\"home\",\n"
    "            \"due\":\"20101101T000000Z\" }\n"
  "}",

  "{"
    "\"ticket\":{"
      "\"type\":\"synch\","
      "\"client\":\"taskd-test-suite 1.0\""
    "},"
    "\"synch\":{"
      "\"user\":{"
        "\"data\":["
          "{"
            "\"uuid\":\"11111111-1111-1111-1111-111111111111\","
            "\"status\":\"pending\","
            "\"description\":\"This is a test\","
            "\"entry\":\"20110111T124000Z\""
          "}"
        "],"
        "\"synch\":\"key\""
      "}"
    "},"
    "\"auth\":{"
      "\"org\":\"gbf\","
      "\"user\":\"Paul Beckingham\","
      "\"key\":\"K\","
      "\"locale\":\"en-US\""
    "}"
  "}"
};

#define NUM_POSITIVE_TESTS (sizeof (positive_tests) / sizeof (positive_tests[0]))

constexpr const char* positive_test_names[] =
{
  "Parse an empty object",
  "Parse an empty object with surrounding and internal whitespace",
  "Parse an empty array",
  "Parse an object with one integer member",
  "Parse an object with line breaks between tokens",
  "Parse an object with extra spaces around its member and colon",
  "Parse an object with an integer, a numeric array, and a nested object",
  "Parse an object with a string, a string array, and a nested object containing false",
  "Parse a multiline Taskwarrior add request",
  "Parse a Taskwarrior sync request with nested task data"
};

static_assert (sizeof (positive_test_names) / sizeof (positive_test_names[0])
               == NUM_POSITIVE_TESTS);

const char *negative_tests[] =
{
  "",
  "{",
  "}",
  "[",
  "]",
  "foo",
  "[?]"
};

#define NUM_NEGATIVE_TESTS (sizeof (negative_tests) / sizeof (negative_tests[0]))

////////////////////////////////////////////////////////////////////////////////
int main (int, char**)
{
  UnitTest t (NUM_POSITIVE_TESTS + NUM_NEGATIVE_TESTS + 31);

  // Ensure environment has no influence.
  unsetenv ("TASKDATA");
  unsetenv ("TASKRC");

  // Positive tests.
  for (unsigned int i = 0; i < NUM_POSITIVE_TESTS; ++i)
  {
    // JSON
    try
    {
      json::value* root = json::parse (positive_tests[i]);
      t.ok (root, positive_test_names[i]);
      if (root)
      {
        t.diag (root->dump ());
        delete root;
      }
    }

    catch (const std::string& e) { t.fail (e); }
    catch (...)                  { t.diag ("Unknown error"); }
  }

  // Negative tests.
  for (unsigned int i = 0; i < NUM_NEGATIVE_TESTS; ++i)
  {
    // JSON
    try
    {
      const std::unique_ptr<json::value> root {json::parse (negative_tests[i])};
      t.ok (root == nullptr, std::string ("negative: ") + negative_tests[i]);
    }

    catch (const std::string& e) { t.pass (e); }
    catch (...)                  { t.fail ("Unknown error"); }
  }

  // Other tests.
  try
  {
    // JSON: Regular unit tests.
    t.is (json::encode ("1\"2"), "1\\\"2",   "json::encode <quote> -> <backslash><quote>");
    t.is (json::decode ("1\\\"2"), "1\"2",   "json::decode <backslash><quote> -> <quote>");

    t.is (json::encode ("1/2"), "1\\/2",     "json::encode <slash> -> <backslash><slash>");
    t.is (json::decode ("1\\/2"), "1/2",     "json::decode <backslash><slash> -> <slash>");

    t.is (json::encode ("1\b2"), "1\\b2",    "json::encode <bell> -> <backslash><backslash><b>");
    t.is (json::decode ("1\\b2"), "1\b2",    "json::decode <backslash><backslash><b> -> <bell>");

    t.is (json::encode ("1\f2"), "1\\f2",    "json::encode <formfeed> -> <backslash><backslash><f>");
    t.is (json::decode ("1\\f2"), "1\f2",    "json::decode <backslash><backslash><f> -> <formfeed>");

    t.is (json::encode ("1\n2"), "1\\n2",    "json::encode <newline> -> <backslash><newline>");
    t.is (json::decode ("1\\n2"), "1\n2",    "json::decode <backslash><newline> -> <newline>");

    t.is (json::encode ("1\r2"), "1\\r2",    "json::encode <cr> -> <backslash><r>");
    t.is (json::decode ("1\\r2"), "1\r2",    "json::decode <backslash><r> -> <cr>");

    t.is (json::encode ("1\t2"), "1\\t2",    "json::encode <tab> -> <backslash><t>");
    t.is (json::decode ("1\\t2"), "1\t2",    "json::decode <backslash><t> -> <tab>");

    t.is (json::encode ("1\\2"), "1\\\\2",   "json::encode <backslash> -> <backslash><backslash>");
    t.is (json::decode ("1\\\\2"), "1\\2",   "json::decode <backslash><backslash> -> <backslash>");

    t.is (json::encode ("1\x2"), "1\x2",     "json::encode <backslash><x> -> <backslash><x>(NOP)");
    t.is (json::decode ("1\x2"), "1\x2",     "json::decode <backslash><x> -> <backslash><x>(NOP)");

    t.is (json::encode ("1€2"), "1€2",       "json::encode € -> €");
    t.is (json::decode ("1\\u20ac2"), "1€2", "json::decode <backslash>u20ac -> €");

    std::string encoded = json::encode ("one\\");
    t.is (encoded, "one\\\\",                "json::encode one<backslash> -> one<backslash><backslash>");
    t.is ((int)encoded.length (), 5,         "json::encode one<backslash> -> length 5");
    t.is (encoded[0], 'o',                   "json::encode one<backslash>[0] -> o");
    t.is (encoded[1], 'n',                   "json::encode one<backslash>[1] -> n");
    t.is (encoded[2], 'e',                   "json::encode one<backslash>[2] -> e");
    t.is (encoded[3], '\\',                  "json::encode one<backslash>[3] -> <backslash>");
    t.is (encoded[4], '\\',                  "json::encode one<backslash>[4] -> <backslash>");

    t.is (json::decode (encoded), "one\\",   "json::decode one<backslash><backslash> -> one<backslash>");

    // Invalid input, trailing `\`.
    t.is (json::decode ("1\\"), "1\\", "json::decode <backslash> -> <backslash>");

    // Embedded NUL.
    t.is (json::decode ("\0012"), "\0012", "json::decode <nul>12 -> <nul>12");

    // Escaped embedded NUL.
    t.is (json::decode ("\\\0012"), "\\\0012", "json::decode <backslash><nul>12 -> <backslash><nul>12");
  }

  catch (const std::string& e) {t.diag (e);}

  t.print_results();
  return !t.success();
}

////////////////////////////////////////////////////////////////////////////////
