#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>
#include "mylib.h"

/* --- C Functions Exposed to Lua via the Lua C API --- */
static int l_c_add(lua_State *L) {
    double a = luaL_checknumber(L, 1);
    double b = luaL_checknumber(L, 2);
    lua_pushnumber(L, add_numbers(a, b));
    return 1;
}

static int l_c_fib(lua_State *L) {
    int n = (int)luaL_checkinteger(L, 1);
    lua_pushinteger(L, (lua_Integer)fibonacci(n));
    return 1;
}

static int l_c_reverse(lua_State *L) {
    const char *str = luaL_checkstring(L, 1);
    char buf[256];
    reverse_string(str, buf, sizeof(buf));
    lua_pushstring(L, buf);
    return 1;
}

/* --- Helper to Record Operation in Neo4j --- */
static void record_in_neo4j(const char *user, const char *op, const char *inputs, const char *result, double ms) {
    char cmd[1024];
    snprintf(cmd, sizeof(cmd),
             "python3 neo4j_logger.py \"%s\" \"%s\" \"%s\" \"%s\" \"%.4f\"",
             user, op, inputs, result, ms);
    int rc = system(cmd);
    if (rc != 0) {
        fprintf(stderr, "[Warning] Neo4j logging command returned status %d\n", rc);
    }
}

static double elapsed_ms(struct timespec start, struct timespec end) {
    return (end.tv_sec - start.tv_sec) * 1000.0 +
           (end.tv_nsec - start.tv_nsec) / 1e6;
}

int main(void) {
    lua_State *L = luaL_newstate();
    if (!L) {
        fprintf(stderr, "Failed to initialize Lua state.\n");
        return 1;
    }
    luaL_openlibs(L);

    /* Register C functions in Lua global table */
    lua_pushcfunction(L, l_c_add);
    lua_setglobal(L, "c_add");

    lua_pushcfunction(L, l_c_fib);
    lua_setglobal(L, "c_fib");

    lua_pushcfunction(L, l_c_reverse);
    lua_setglobal(L, "c_reverse");

    /* Load both Lua scripts */
    if (luaL_dofile(L, "main.lua") != LUA_OK) {
        fprintf(stderr, "Lua error (main.lua): %s\n", lua_tostring(L, -1));
        lua_close(L);
        return 1;
    }
    if (luaL_dofile(L, "lua_extensions.lua") != LUA_OK) {
        fprintf(stderr, "Lua error (lua_extensions.lua): %s\n", lua_tostring(L, -1));
        lua_close(L);
        return 1;
    }

    /* Read config.username and config.banner from Lua */
    char username[64] = "student";
    lua_getglobal(L, "config");
    if (lua_istable(L, -1)) {
        lua_getfield(L, -1, "username");
        if (lua_isstring(L, -1)) {
            strncpy(username, lua_tostring(L, -1), sizeof(username) - 1);
        }
        lua_pop(L, 1);

        lua_getfield(L, -1, "banner");
        if (lua_isstring(L, -1)) {
            printf("\n%s\n", lua_tostring(L, -1));
        }
        lua_pop(L, 1);
    }
    lua_pop(L, 1);

    int choice = 0;
    while (1) {
        printf("\nUser: %s\n", username);
        printf("1. C Shared Library: Divide Two Numbers\n");
        printf("2. Lua + C: Smart Addition (Lua calls c_add with scale_factor)\n");
        printf("3. Lua + C: Guarded Fibonacci (Lua enforces max_fib_n, calls c_fib)\n");
        printf("4. Lua + C: Palindrome Check (lua_extensions.lua calls c_reverse)\n");
        printf("5. Reload Lua Scripts (Hot-reload behavior without recompiling C)\n");
        printf("0. Exit\n");
        printf("Select option: ");

        if (scanf("%d", &choice) != 1) {
            while (getchar() != '\n');
            continue;
        }
        while (getchar() != '\n');

        if (choice == 0) break;

        struct timespec t0, t1;
        char in_str[256], res_str[256];

        if (choice == 1) {
            double a, b, res = 0.0;
            printf("Enter dividend and divisor (e.g. 25 4): ");
            if (scanf("%lf %lf", &a, &b) != 2) continue;
            clock_gettime(CLOCK_MONOTONIC, &t0);
            int status = divide_numbers(a, b, &res);
            clock_gettime(CLOCK_MONOTONIC, &t1);

            snprintf(in_str, sizeof(in_str), "a=%.2f, b=%.2f", a, b);
            if (status == 0) {
                snprintf(res_str, sizeof(res_str), "%.4f", res);
                printf("Result: %s (%.4f ms)\n", res_str, elapsed_ms(t0, t1));
            } else {
                snprintf(res_str, sizeof(res_str), "ERROR_DIV_BY_ZERO");
                printf("Error: Division by zero.\n");
            }
            record_in_neo4j(username, "divide_numbers", in_str, res_str, elapsed_ms(t0, t1));

        } else if (choice == 2) {
            double a, b;
            printf("Enter two numbers to add (e.g. 10 15): ");
            if (scanf("%lf %lf", &a, &b) != 2) continue;

            clock_gettime(CLOCK_MONOTONIC, &t0);
            lua_getglobal(L, "smart_add");
            lua_pushnumber(L, a);
            lua_pushnumber(L, b);
            if (lua_pcall(L, 2, 2, 0) != LUA_OK) {
                fprintf(stderr, "Lua error: %s\n", lua_tostring(L, -1));
                lua_pop(L, 1);
                continue;
            }
            double scaled = lua_tonumber(L, -2);
            const char *msg = lua_tostring(L, -1);
            clock_gettime(CLOCK_MONOTONIC, &t1);

            printf("%s\n", msg);
            snprintf(in_str, sizeof(in_str), "a=%.2f, b=%.2f", a, b);
            snprintf(res_str, sizeof(res_str), "%.2f", scaled);
            lua_pop(L, 2);
            record_in_neo4j(username, "smart_add", in_str, res_str, elapsed_ms(t0, t1));

        } else if (choice == 3) {
            int n;
            printf("Enter Fibonacci index n: ");
            if (scanf("%d", &n) != 1) continue;

            clock_gettime(CLOCK_MONOTONIC, &t0);
            lua_getglobal(L, "guarded_fib");
            lua_pushinteger(L, n);
            if (lua_pcall(L, 1, 2, 0) != LUA_OK) {
                fprintf(stderr, "Lua error: %s\n", lua_tostring(L, -1));
                lua_pop(L, 1);
                continue;
            }
            long long val = (long long)lua_tointeger(L, -2);
            const char *msg = lua_tostring(L, -1);
            clock_gettime(CLOCK_MONOTONIC, &t1);

            printf("%s\n", msg);
            snprintf(in_str, sizeof(in_str), "n=%d", n);
            snprintf(res_str, sizeof(res_str), "%lld", val);
            lua_pop(L, 2);
            record_in_neo4j(username, "guarded_fib", in_str, res_str, elapsed_ms(t0, t1));

        } else if (choice == 4) {
            char word[128];
            printf("Enter a word or phrase: ");
            if (!fgets(word, sizeof(word), stdin)) continue;
            word[strcspn(word, "\n")] = '\0';

            clock_gettime(CLOCK_MONOTONIC, &t0);
            lua_getglobal(L, "palindrome_report");
            lua_pushstring(L, word);
            if (lua_pcall(L, 1, 2, 0) != LUA_OK) {
                fprintf(stderr, "Lua error: %s\n", lua_tostring(L, -1));
                lua_pop(L, 1);
                continue;
            }
            const char *rev = lua_tostring(L, -2);
            const char *report = lua_tostring(L, -1);
            clock_gettime(CLOCK_MONOTONIC, &t1);

            printf("%s\n", report);
            snprintf(in_str, sizeof(in_str), "text=%s", word);
            snprintf(res_str, sizeof(res_str), "%s", rev);
            lua_pop(L, 2);
            record_in_neo4j(username, "palindrome_report", in_str, res_str, elapsed_ms(t0, t1));

        } else if (choice == 5) {
            if (luaL_dofile(L, "main.lua") == LUA_OK && luaL_dofile(L, "lua_extensions.lua") == LUA_OK) {
                printf("Reloaded main.lua and lua_extensions.lua successfully!\n");
            } else {
                fprintf(stderr, "Reload failed: %s\n", lua_tostring(L, -1));
                lua_pop(L, 1);
            }
        }
    }

    lua_close(L);
    return 0;
}
