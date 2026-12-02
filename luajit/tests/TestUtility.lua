-- Copyright (c) 2026 Terry Reinert
-- SPDX-License-Identifier: BSL-1.0

-- Deliberately uses no globals besides luaunit: the bindings must not
-- depend on the caller assigning a global SoapySDR table.

local SoapySDR = require("SoapySDR")
local Utility = require("SoapySDR.Utility")
local ffi = require("ffi")
luaunit = require("luaunit")

function testSettingConversionWithoutGlobal()
    luaunit.assertNil(rawget(_G, "SoapySDR"))
    luaunit.assertEquals(Utility.stringToSoapySetting("true", SoapySDR.ArgInfoType.BOOL), true)
    luaunit.assertEquals(Utility.stringToSoapySetting("2.6", SoapySDR.ArgInfoType.INT), 3)
    luaunit.assertEquals(Utility.stringToSoapySetting("0.5", SoapySDR.ArgInfoType.FLOAT), 0.5)
    luaunit.assertEquals(Utility.stringToSoapySetting("text", SoapySDR.ArgInfoType.STRING), "text")
end

function testCharTypesAreNumeric()
    luaunit.assertTrue(Utility.isFFINumeric(ffi.new("signed char", -1)))
    luaunit.assertTrue(Utility.isFFINumeric(ffi.new("unsigned char", 1)))
    luaunit.assertTrue(Utility.isFFINumeric(ffi.new("double", 1)))
    luaunit.assertFalse(Utility.isFFINumeric(ffi.new("char *")))
    luaunit.assertFalse(Utility.isFFINumeric(1))
end

function testNoGlobalsDefined()
    for _, name in ipairs({"Device", "Device_mt", "loadSoapySDR"}) do
        luaunit.assertNil(rawget(_G, name), name .. " leaked into the global table")
    end
end

local runner = luaunit.LuaUnit.new()
os.exit(runner:runSuite())
