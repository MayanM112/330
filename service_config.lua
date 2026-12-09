
service_config = {
    service_name = "myshell.service",
    interval_seconds = 10,
    log_level = "INFO",          
    enabled_task = "all",        
    fib_n = 25,
    max_allowed_fib = 40,
    add_a = 15,
    add_b = 27,
    palindrome_word = "racecar"
}


function run_scheduled_tasks()
    local results = {}

    if service_config.enabled_task == "fib" or service_config.enabled_task == "all" then
        if service_config.fib_n > service_config.max_allowed_fib then
            table.insert(results, string.format("fib(%d)=BLOCKED_BY_POLICY", service_config.fib_n))
            return "ERROR", table.concat(results, "; ")
        end
        local f = c_fib(service_config.fib_n)
        table.insert(results, string.format("fib(%d)=%d", service_config.fib_n, f))
    end

    if service_config.enabled_task == "add" or service_config.enabled_task == "all" then
        local s = c_add(service_config.add_a, service_config.add_b)
        table.insert(results, string.format("add(%d,%d)=%d", service_config.add_a, service_config.add_b, s))
    end

    if service_config.enabled_task == "palindrome" or service_config.enabled_task == "all" then
        local rev = c_reverse(service_config.palindrome_word)
        local is_pal = (string.lower(service_config.palindrome_word) == string.lower(rev))
        table.insert(results, string.format("rev('%s')='%s'(pal=%s)", service_config.palindrome_word, rev, tostring(is_pal)))
    end

    return "SUCCESS", table.concat(results, " | ")
end

function prepare_neo4j_event(event_type, status, raw_details)
    local severity = "INFO"
    if status == "FAILED" or event_type == "ERROR" then
        severity = "CRITICAL"
    elseif event_type == "SHUTDOWN" then
        severity = "NOTICE"
    end

   
    local should_log = true
    if service_config.log_level == "ERROR" and severity == "INFO" and event_type == "TASK_EXECUTION" then
        should_log = false
    end

    local enriched_msg = string.format("[%s][%s][interval=%ds] %s",
        severity, service_config.service_name, service_config.interval_seconds, raw_details)

    return should_log, severity, enriched_msg
end
