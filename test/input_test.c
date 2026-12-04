#include <string.h>
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

#include "../src/input.h"
#include "../src/string_util.h"

static void test_str_cmp_matches_case_insensitively(void) {
    ok(str_cmp("HeLLo", "hEllO") && str_cmp("", "") &&
           str_cmp("A\xC3\x89", "a\xC3\x89"),
       "str_cmp matches equal strings regardless of ASCII case");
}

static void test_str_cmp_detects_differences(void) {
    ok(!str_cmp("hello", "help") && !str_cmp("hello", "hell") &&
           !str_cmp("", "x") && !str_cmp("x", "") &&
           !str_cmp("\xC3\x89", "\xC3\xA9"),
       "str_cmp detects different strings");
}

static int str_cmp_null_case(int null_case) {
    fflush(NULL);
    pid_t pid = fork();
    if (pid < 0) {
        return -1;
    }
    if (pid == 0) {
        if (!freopen("/dev/null", "w", stderr)) {
            _exit(2);
        }
        char long_string[1024];
        memset(long_string, '%', sizeof(long_string) - 1);
        long_string[sizeof(long_string) - 1] = '\0';
        bool result = null_case == 0   ? !str_cmp(NULL, long_string)
                      : null_case == 1 ? !str_cmp(long_string, NULL)
                                       : !str_cmp(NULL, NULL);
        _exit(result ? 0 : 1);
    }
    int status;
    if (waitpid(pid, &status, 0) != pid || !WIFEXITED(status)) {
        return -1;
    }
    return WEXITSTATUS(status);
}

static void test_str_cmp_handles_null_first_argument(void) {
    ok(str_cmp_null_case(0) == 0,
       "str_cmp handles a null first argument and a long second argument");
}

static void test_str_cmp_handles_null_second_argument(void) {
    ok(str_cmp_null_case(1) == 0,
       "str_cmp handles a null second argument and a long first argument");
}

static void test_str_cmp_handles_two_null_arguments(void) {
    ok(str_cmp_null_case(2) == 0, "str_cmp does not match two null arguments");
}

static void test_str_prefix_matches(void) {
    ok(str_prefix("HeL", "hello") && str_prefix("", "hello") &&
           str_prefix("hello", "HELLO") && str_prefix("", ""),
       "str_prefix returns true for matching prefixes");
}

static void test_str_prefix_rejects_nonmatches(void) {
    ok(!str_prefix("hellos", "hello") && !str_prefix("help", "hello") &&
           !str_prefix("llo", "hello"),
       "str_prefix returns false for nonmatching prefixes");
}

static void test_str_prefix_rejects_null_arguments(void) {
    fflush(NULL);
    pid_t pid = fork();
    if (pid == 0) {
        if (!freopen("/dev/null", "w", stderr)) {
            _exit(2);
        }
        _exit(!str_prefix(NULL, "hello") && !str_prefix("hello", NULL) &&
                      !str_prefix(NULL, NULL)
                  ? 0
                  : 1);
    }
    int status;
    ok(pid > 0 && waitpid(pid, &status, 0) == pid && WIFEXITED(status) &&
           WEXITSTATUS(status) == 0,
       "str_prefix returns false for null arguments");
}

static void test_str_infix_matches(void) {
    ok(str_infix("EL", "hello") && str_infix("", "hello") &&
           str_infix("hello", "HELLO"),
       "str_infix returns true for matching substrings");
}

static void test_str_infix_rejects_nonmatches(void) {
    ok(!str_infix("hello!", "hello") && !str_infix("help", "hello"),
       "str_infix returns false for nonmatching substrings");
}

static void test_str_suffix_matches(void) {
    ok(str_suffix("LO", "hello") && str_suffix("", "hello") &&
           str_suffix("hello", "HELLO") && str_suffix("", ""),
       "str_suffix returns true for matching suffixes");
}

static void test_str_suffix_rejects_nonmatches(void) {
    ok(!str_suffix("hello!", "hello") && !str_suffix("help", "hello") &&
           !str_suffix("hel", "hello"),
       "str_suffix returns false for nonmatching suffixes");
}

static void test_capitalize_normalizes_case(void) {
    ok(strcmp(capitalize("hELLO THERE"), "Hello there") == 0,
       "capitalize uppercases the first character and lowercases the rest");
}

static void test_capitalize_truncates_long_input(void) {
    char input[MAX_STRING_LENGTH + 32];
    char expected[MAX_STRING_LENGTH];
    memset(input, 'A', sizeof(input) - 1);
    input[sizeof(input) - 1] = '\0';
    memset(expected, 'a', sizeof(expected) - 1);
    expected[0] = 'A';
    expected[sizeof(expected) - 1] = '\0';

    ok(strcmp(capitalize(input), expected) == 0,
       "capitalize safely truncates input to fit its buffer");
}

void test_str_to_lower_preserves_non_ascii_bytes() {
    char text[] = "A\xC3\x89 Z";

    str_to_lower(text);

    ok(strcmp(text, "a\xC3\x89 z") == 0);
}

void test_is_number_positive() {
    ok(is_number("0"));
    ok(is_number("1"));
    ok(is_number("1234"));
    ok(is_number("01"));
    ok(is_number("+1"));
}

void test_is_number_negative() { ok(is_number("-1")); }

void test_is_number_false() {
    ok(!is_number("a1"));
    ok(!is_number("1a"));
}

void test_number_argument_1() {
    char argument[MAX_INPUT_LENGTH] = "1.foo";
    char arg[MAX_INPUT_LENGTH];
    int result = number_argument(argument, arg);

    ok(1 == result);
    ok(strcmp(arg, "foo") == 0);
}

void test_number_argument_0() {
    char argument[MAX_INPUT_LENGTH] = "0.foo";
    char arg[MAX_INPUT_LENGTH];
    int result = number_argument(argument, arg);

    ok(0 == result);
    ok(strcmp(arg, "foo") == 0);
}

void test_number_argument_negative() {
    char argument[MAX_INPUT_LENGTH] = "-1.foo";
    char arg[MAX_INPUT_LENGTH];
    int result = number_argument(argument, arg);

    ok(-1 == result);
    ok(strcmp(arg, "foo") == 0);
}

void test_mult_argument_basic() {
    char argument[MAX_INPUT_LENGTH] = "1*foo";
    char arg[MAX_INPUT_LENGTH];
    int result = mult_argument(argument, arg);

    ok(1 == result);
    ok(strcmp(arg, "foo") == 0);
}

void test_mult_argument_0() {
    char argument[MAX_INPUT_LENGTH] = "0*foo";
    char arg[MAX_INPUT_LENGTH];
    int result = mult_argument(argument, arg);

    ok(0 == result);
    ok(strcmp(arg, "foo") == 0);
}

void test_mult_argument_negative() {
    char argument[MAX_INPUT_LENGTH] = "-1*foo";
    char arg[MAX_INPUT_LENGTH];
    int result = mult_argument(argument, arg);

    ok(-1 == result);
    ok(strcmp(arg, "foo") == 0);
}

void test_one_argument() {
    char argument[MAX_INPUT_LENGTH] = "get foo bar";
    char arg[MAX_INPUT_LENGTH];
    char *result = one_argument(argument, arg);

    ok(strcmp(arg, "get") == 0);
    ok(strcmp(result, "foo bar") == 0);
}

void test_one_argument_capitalization() {
    char argument[MAX_INPUT_LENGTH] = "Get Foo Bar";
    char arg[MAX_INPUT_LENGTH];
    char *result = one_argument(argument, arg);

    ok(strcmp(arg, "get") == 0);
    ok(strcmp(result, "Foo Bar") == 0);
}

void test_one_argument_successive() {
    char argument[MAX_INPUT_LENGTH] = "get foo bar";
    char arg1[MAX_INPUT_LENGTH];
    char arg2[MAX_INPUT_LENGTH];
    char arg3[MAX_INPUT_LENGTH];

    char *result1 = one_argument(argument, arg1);
    char *result2 = one_argument(result1, arg2);
    one_argument(result2, arg3);

    ok(strcmp(arg1, "get") == 0);
    ok(strcmp(arg2, "foo") == 0);
    ok(strcmp(arg3, "bar") == 0);
}

void test_one_argument_double_quotes() {
    char argument[MAX_INPUT_LENGTH] = "\"get foo\" bar";
    char arg[MAX_INPUT_LENGTH];
    char *result = one_argument(argument, arg);

    ok(strcmp(arg, "get foo") == 0);
    ok(strcmp(result, "bar") == 0);
}

void test_one_argument_single_quotes() {
    char argument[MAX_INPUT_LENGTH] = "'get foo' bar";
    char arg[MAX_INPUT_LENGTH];
    char *result = one_argument(argument, arg);

    ok(strcmp(arg, "get foo") == 0);
    ok(strcmp(result, "bar") == 0);
}

void test_one_argument_one_word() {
    char argument[MAX_INPUT_LENGTH] = "get";
    char arg[MAX_INPUT_LENGTH];
    char *result = one_argument(argument, arg);

    ok(result[0] == '\0');
    ok(strcmp(arg, "get") == 0);
}

void test_one_argument_empty_string() {
    char argument[MAX_INPUT_LENGTH] = "";
    char arg[MAX_INPUT_LENGTH];
    one_argument(argument, arg);

    ok(arg[0] == '\0');
}

void test_one_argument_cs() {
    char argument[MAX_INPUT_LENGTH] = "get foo bar";
    char arg[MAX_INPUT_LENGTH];
    char *result = one_argument_cs(argument, arg);

    ok(strcmp(arg, "get") == 0);
    ok(strcmp(result, "foo bar") == 0);
}

void test_one_argument_cs_capitalization() {
    char argument[MAX_INPUT_LENGTH] = "Get Foo Bar";
    char arg[MAX_INPUT_LENGTH];
    char *result = one_argument_cs(argument, arg);

    ok(strcmp(arg, "Get") == 0);
    ok(strcmp(result, "Foo Bar") == 0);
}

void test_one_argument_cs_successive() {
    char argument[MAX_INPUT_LENGTH] = "get foo bar";
    char arg1[MAX_INPUT_LENGTH];
    char arg2[MAX_INPUT_LENGTH];
    char arg3[MAX_INPUT_LENGTH];

    char *result1 = one_argument_cs(argument, arg1);
    char *result2 = one_argument_cs(result1, arg2);
    one_argument_cs(result2, arg3);

    ok(strcmp(arg1, "get") == 0);
    ok(strcmp(arg2, "foo") == 0);
    ok(strcmp(arg3, "bar") == 0);
}

void test_one_argument_cs_double_quotes() {
    char argument[MAX_INPUT_LENGTH] = "\"get foo\" bar";
    char arg[MAX_INPUT_LENGTH];
    char *result = one_argument_cs(argument, arg);

    ok(strcmp(arg, "get foo") == 0);
    ok(strcmp(result, "bar") == 0);
}

void test_one_argument_cs_single_quotes() {
    char argument[MAX_INPUT_LENGTH] = "'get foo' bar";
    char arg[MAX_INPUT_LENGTH];
    char *result = one_argument_cs(argument, arg);

    ok(strcmp(arg, "get foo") == 0);
    ok(strcmp(result, "bar") == 0);
}

void run_input_tests() {
    diag("Running input test");

    test_str_cmp_matches_case_insensitively();
    test_str_cmp_detects_differences();
    test_str_cmp_handles_null_first_argument();
    test_str_cmp_handles_null_second_argument();
    test_str_cmp_handles_two_null_arguments();
    test_str_prefix_matches();
    test_str_prefix_rejects_nonmatches();
    test_str_prefix_rejects_null_arguments();
    test_str_infix_matches();
    test_str_infix_rejects_nonmatches();
    test_str_suffix_matches();
    test_str_suffix_rejects_nonmatches();
    test_capitalize_normalizes_case();
    test_capitalize_truncates_long_input();
    test_str_to_lower_preserves_non_ascii_bytes();

    test_is_number_positive();
    test_is_number_negative();
    test_is_number_false();

    test_number_argument_1();
    test_number_argument_0();
    test_number_argument_negative();

    test_mult_argument_basic();
    test_mult_argument_0();
    test_mult_argument_negative();

    test_one_argument();
    test_one_argument_capitalization();
    test_one_argument_successive();
    test_one_argument_double_quotes();
    test_one_argument_single_quotes();
    test_one_argument_one_word();
    test_one_argument_empty_string();

    test_one_argument_cs();
    test_one_argument_cs_capitalization();
    test_one_argument_cs_successive();
    test_one_argument_cs_double_quotes();
    test_one_argument_cs_single_quotes();

    diag("Finished input test");
}
