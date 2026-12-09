#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>
#include "mylib.h"

static volatile sig_atomic_t keep_running = 1;

static void handle_signal(int sig) {
    (void)sig;
    keep_running = 0;
}


static int l_c_add(lua_State *L) {
    int64_t a = (int64_t)luaL_checkinteger(L, 1);
    int64_t b = (int64_t)luaL_checkinteger(L, 2);
    lua_pushinteger(L, my_add(a, b));
    return 1;
}

static int l_c_fib(lua_State *L) {
    uint32_t n = (uint32_t)luaL_checkinteger(L, 1);
    lua_pushinteger(L, my_fib(n));
    return 1;
}

static int l_c_reverse(lua_State *L) {
    const char *str = luaL_checkstring(L, 1);
    char *rev = my_reverse(str);
    if (!rev) return luaL_error(L, "Memory allocation failed in my_reverse");
    lua_pushstring(L, rev);
    free(rev);
    return 1;
}


static void record_service_event(lua_State *L, const char *service_name,
                                 const char *event_type, const char *status,
                                 const char *raw_details) {
    lua_getglobal(L, "prepare_neo4j_event");
    lua_pushstring(L, event_type);
    lua_pushstring(L, status);
    lua_pushstring(L, raw_details);

    if (lua_pcall(L, 3, 3, 0) != LUA_OK) {
        fprintf(stderr, "[Lua Event Hook Error] %s\n", lua_tostring(L, -1));
        fflush(stderr);
        lua_pop(L, 1);
        return;
    }

    int should_log = lua_toboolean(L, -3);
    const char *severity = lua_tostring(L, -2);
    const char *enriched_msg = lua_tostring(L, -1);

    printf("[%s] %s -> %s\n", event_type, status, enriched_msg);
    fflush(stdout);

    if (should_log) {
        char cmd[1024];
        snprintf(cmd, sizeof(cmd),
                 "python3 neo4j_service_logger.py \"%s\" \"%s\" \"%s\" \"%s\" \"%s\"",
                 service_name, event_type, status, severity, enriched_msg);
        int rc = system(cmd);
        if (rc != 0) {
            fprintf(stderr, "[Warning] Neo4j service logger exited with code %d\n", rc);
            fflush(stderr);
        }
    }

    lua_pop(L, 3);
}

int main(void) {
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = handle_signal;
    sigaction(SIGTERM, &sa, NULL);
    sigaction(SIGINT, &sa, NULL);

    lua_State *L = luaL_newstate();
    if (!L) {
        fprintf(stderr, "Failed to allocate Lua state.\n");
        return 1;
    }
    luaL_openlibs(L);

    lua_pushcfunction(L, l_c_add);
    lua_setglobal(L, "c_add");
    lua_pushcfunction(L, l_c_fib);
    lua_setglobal(L, "c_fib");
    lua_pushcfunction(L, l_c_reverse);
    lua_setglobal(L, "c_reverse");

    if (luaL_dofile(L, "service_config.lua") != LUA_OK) {
        fprintf(stderr, "Failed to load service_config.lua: %s\n", lua_tostring(L, -1));
        lua_close(L);
        return 1;
    }

    char service_name[64] = "myshell.service";
    int interval_sec = 10;

    lua_getglobal(L, "service_config");
    if (lua_istable(L, -1)) {
        lua_getfield(L, -1, "service_name");
        if (lua_isstring(L, -1)) {
            strncpy(service_name, lua_tostring(L, -1), sizeof(service_name) - 1);
        }
        lua_pop(L, 1);

        lua_getfield(L, -1, "interval_seconds");
        if (lua_isinteger(L, -1)) {
            interval_sec = (int)lua_tointeger(L, -1);
            if (interval_sec < 1) interval_sec = 1;
        }
        lua_pop(L, 1);
    }
    lua_pop(L, 1);

    record_service_event(L, service_name, "STARTUP", "SUCCESS",
                         "Daemon initialized and Lua configuration loaded");

    while (keep_running) {
        lua_getglobal(L, "run_scheduled_tasks");
        if (lua_pcall(L, 0, 2, 0) == LUA_OK) {
            const char *task_status = lua_tostring(L, -2);
            const char *task_output = lua_tostring(L, -1);

            if (strcmp(task_status, "ERROR") == 0) {
                record_service_event(L, service_name, "ERROR", "FAILED", task_output);
            } else {
                record_service_event(L, service_name, "TASK_EXECUTION", "SUCCESS", task_output);
            }
            lua_pop(L, 2);
        } else {
            const char *err = lua_tostring(L, -1);
            record_service_event(L, service_name, "ERROR", "FAILED", err);
            lua_pop(L, 1);
        }

        for (int i = 0; i < interval_sec && keep_running; i++) {
            sleep(1);
        }
    }

    record_service_event(L, service_name, "SHUTDOWN", "SUCCESS",
                         "Received termination signal; shutting down cleanly");
    lua_close(L);
    return 0;
}
