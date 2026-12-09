
config = {
    username = "mayan_myles",
    max_fib_n = 40,
    scale_factor = 1.0,
    banner = "=== COSC 330 Interactive C + Lua + Neo4j Shell ==="
}


function smart_add(a, b)
    local raw_sum = c_add(a, b)
    local scaled = raw_sum * config.scale_factor
    return scaled, string.format("Lua scaled c_add(%.2f, %.2f) by %.2fx -> %.2f", a, b, config.scale_factor, scaled)
end


    if n < 0 or n > config.max_fib_n then
        return -1, string.format("Blocked by Lua policy: n=%d exceeds max_fib_n=%d", n, config.max_fib_n)
    end
    local val = c_fib(n)
    return val, string.format("c_fib(%d) = %d (approved by Lua policy)", n, val)
end
