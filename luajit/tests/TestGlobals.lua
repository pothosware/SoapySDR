-- Copyright (c) 2026 Terry Reinert
-- SPDX-License-Identifier: BSL-1.0

-- Check that the binding sources only read standard globals and never
-- assign globals. A misspelled or undeclared variable in Lua silently reads
-- a nil global, so this catches it from the LuaJIT bytecode listing.
--
-- Usage: luajit TestGlobals.lua <source.lua>...

luaunit = require("luaunit")

local interpreter = arg[-1]
local sources = {}
for i = 1, #arg do sources[i] = arg[i] end

local allowedGlobals = {}
for name in string.gmatch([[
    _G _VERSION assert collectgarbage dofile error gcinfo getfenv getmetatable ipairs
    load loadfile loadstring module newproxy next pairs pcall print rawequal rawget
    rawset require select setfenv setmetatable tonumber tostring type unpack xpcall
    bit coroutine debug ffi io jit math os package string table
]], "%S+") do
    allowedGlobals[name] = true
end

local function globalAccesses(source)
    local listing = io.popen(interpreter .. " -bl " .. source .. " 2>&1")
    local accesses = {}
    local listed = false
    local output = {}
    for line in listing:lines() do
        local op, name = line:match("^%d+%s+(G[GS]ET).-; \"([^\"]+)\"")
        if op then table.insert(accesses, {op = op, name = name}) end
        if line:match("^%-%- BYTECODE %-%-") then listed = true end
        table.insert(output, line)
    end
    listing:close()
    if not listed then error("could not list " .. source .. ": " .. table.concat(output, "\n")) end
    return accesses
end

function testNoUndeclaredGlobals()
    luaunit.assertTrue(#sources > 0, "no source files given")
    local problems = {}
    for _, source in ipairs(sources) do
        for _, access in ipairs(globalAccesses(source)) do
            if access.op == "GSET" or not allowedGlobals[access.name] then
                table.insert(problems, string.format("%s: %s %s", source, access.op, access.name))
            end
        end
    end
    luaunit.assertEquals(problems, {})
end

local runner = luaunit.LuaUnit.new()
os.exit(runner:runSuite("--pattern", "testNoUndeclaredGlobals"))
