-- Copyright (c) 2026 Terry Reinert
-- SPDX-License-Identifier: BSL-1.0

SoapySDR = require("SoapySDR")
Utility = require("SoapySDR.Utility")

ffi = require("ffi")
luaunit = require("luaunit")

-- The SoapySDRArgInfo clear functions free() every string, so the test
-- inputs must be allocated on the C heap, as the C API would.
pcall(ffi.cdef, [[
    void *malloc(size_t size);
    char *strdup(const char *s);
]])

local function cStringArray(strings)
    local arr = ffi.cast("char **", ffi.C.malloc(ffi.sizeof("char *") * #strings))
    for i = 1, #strings do
        arr[i-1] = ffi.C.strdup(strings[i])
    end
    return arr
end

local function fillArgInfo(info, key, argType, value, options, optionNames)
    info.key = ffi.C.strdup(key)
    info.value = ffi.C.strdup(value)
    info.name = ffi.C.strdup(key .. " name")
    info.description = ffi.C.strdup(key .. " description")
    info.units = ffi.C.strdup("Hz")
    info.type = argType
    info.range.minimum = 0
    info.range.maximum = 10
    info.range.step = 1
    info.numOptions = #options
    info.options = cStringArray(options)
    info.optionNames = cStringArray(optionNames)
end

function testProcessRawArgInfo()
    local info = ffi.new("SoapySDRArgInfo")
    fillArgInfo(info, "mode", SoapySDR.ArgInfoType.STRING, "b", {"a", "b"}, {"Mode A", "Mode B"})

    local ret = Utility.processRawArgInfo(info)

    luaunit.assertEquals(ret.key, "mode")
    luaunit.assertEquals(ret.value, "b")
    luaunit.assertEquals(ret.name, "mode name")
    luaunit.assertEquals(ret.argType, SoapySDR.ArgInfoType.STRING)
    luaunit.assertEquals(ret.options, {"a", "b"})
    luaunit.assertEquals(ret.optionNames, {"Mode A", "Mode B"})
end

function testProcessRawArgInfoNoOptions()
    local info = ffi.new("SoapySDRArgInfo")
    fillArgInfo(info, "gain", SoapySDR.ArgInfoType.INT, "3", {}, {})

    local ret = Utility.processRawArgInfo(info)

    luaunit.assertEquals(ret.value, 3)
    luaunit.assertEquals(ret.options, {})
    luaunit.assertEquals(ret.optionNames, {})
end

function testProcessRawArgInfoList()
    local len = 3
    local list = ffi.cast("SoapySDRArgInfo *", ffi.C.malloc(ffi.sizeof("SoapySDRArgInfo") * len))
    fillArgInfo(list[0], "first", SoapySDR.ArgInfoType.BOOL, "true", {}, {})
    fillArgInfo(list[1], "second", SoapySDR.ArgInfoType.INT, "7", {"7"}, {"Seven"})
    fillArgInfo(list[2], "third", SoapySDR.ArgInfoType.FLOAT, "0.5", {"0.5", "1.5"}, {"Half", "One and a half"})
    local lengthPtr = ffi.new("size_t[1]", len)

    local ret = Utility.processRawArgInfoList(list, lengthPtr)

    luaunit.assertEquals(#ret, len)
    luaunit.assertEquals(ret[1].key, "first")
    luaunit.assertEquals(ret[1].value, true)
    luaunit.assertEquals(ret[2].key, "second")
    luaunit.assertEquals(ret[2].value, 7)
    luaunit.assertEquals(ret[2].options, {"7"})
    luaunit.assertEquals(ret[3].key, "third")
    luaunit.assertEquals(ret[3].value, 0.5)
    luaunit.assertEquals(ret[3].optionNames, {"Half", "One and a half"})
end

function testReadSettingUsesKeyForType()
    local device = SoapySDR.Device.new("driver=null,type=null")

    -- The null device has no settings: describe one whose name differs from its key.
    device.getSettingInfo = function()
        return {{key = "enable_flag", name = "Enable flag", argType = SoapySDR.ArgInfoType.BOOL}}
    end

    -- The null device reads every setting as "", which is false for a BOOL setting.
    luaunit.assertEquals(device:readSetting("enable_flag"), false)
end

local runner = luaunit.LuaUnit.new()
os.exit(runner:runSuite())
