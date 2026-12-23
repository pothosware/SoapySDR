-- Copyright (c) 2026 Terry Reinert
-- SPDX-License-Identifier: BSL-1.0

SoapySDR = require("SoapySDR")

ffi = require("ffi")
luaunit = require("luaunit")

local lib = require("SoapySDR.Lib")
local Utility = require("SoapySDR.Utility")

-- The null device returns empty lists, so use a library call that always
-- returns at least one string to exercise the copy-and-clear path.
ffi.cdef("char **SoapySDR_listSearchPaths(size_t *length);")

function testNonEmptyStringList()
    local lengthPtr = ffi.new("size_t[1]")
    local paths = Utility.processOutput(lib.SoapySDR_listSearchPaths(lengthPtr), lengthPtr)

    luaunit.assertEquals(type(paths), "table")
    luaunit.assertTrue(#paths >= 1)
    luaunit.assertEquals(#paths, tonumber(lengthPtr[0]))
    for _, path in ipairs(paths) do
        luaunit.assertEquals(type(path), "string")
        luaunit.assertTrue(#path > 0)
    end
end

local runner = luaunit.LuaUnit.new()
os.exit(runner:runSuite())
