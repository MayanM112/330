


function palindrome_report(text)
    local rev = c_reverse(text)
    local is_pal = (string.lower(text) == string.lower(rev))
    local status = is_pal and "YES (Palindrome)" or "NO (Not a palindrome)"
    return rev, string.format("Input='%s' | C-Reversed='%s' | Palindrome=%s", text, rev, status)
end
