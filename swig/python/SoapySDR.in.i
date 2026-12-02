// Copyright (c) 2014-2019 Josh Blum
// Copyright (c) 2016-2016 Bastille Networks
// Copyright (c) 2021-2023 Nicholas Corgan
// SPDX-License-Identifier: BSL-1.0

%define DOCSTRING
"SoapySDR API.

SoapySDR is an open-source generalized API and runtime library for interfacing
with Software Defined Radio devices. With SoapySDR, you can instantiate,
configure, and stream with an SDR device in a variety of environments.
Refer to https://github.com/pothosware/SoapySDR/wiki

This Python interface closely maps to the C/C++ one.
See https://pothosware.github.io/SoapySDR/doxygen/latest/index.html for details.
"
%enddef

%module(docstring=DOCSTRING) SoapySDR

// SWIG 4.0 added the ability to automatically generate Python docstrings
// from Doxygen input.
#if SWIG_VERSION >= 0x040000
%include "doctypes.i"
#endif

%include "soapy_common.i"

////////////////////////////////////////////////////////////////////////
// python3.8 and up need to have the dll search path set
// https://docs.python.org/3/whatsnew/3.8.html#bpo-36085-whatsnew
////////////////////////////////////////////////////////////////////////
%pythonbegin %{
import os

if os.name == 'nt' and hasattr(os, 'add_dll_directory'):
    root_dir = __file__
    for i in range(5): #limit search depth
        root_dir = os.path.dirname(root_dir)
        bin_dir = os.path.join(root_dir, 'bin')
        if os.path.exists(bin_dir):
            try: os.add_dll_directory(bin_dir)
            except Exception as ex:
                print('add_dll_directory(%s): %s'%(bin_dir, ex))
            break
%}

////////////////////////////////////////////////////////////////////////
// Check ABI before attempting to use Python module
////////////////////////////////////////////////////////////////////////
%insert("python")
%{

COMPILE_ABI_VERSION = "@SOAPY_SDR_ABI_VERSION@"
PYTHONLIB_ABI_VERSION = _SoapySDR.SOAPY_SDR_ABI_VERSION
CORELIB_ABI_VERSION = _SoapySDR.getABIVersion()

if not (COMPILE_ABI_VERSION == PYTHONLIB_ABI_VERSION == CORELIB_ABI_VERSION):
    raise Exception("""Failed ABI check.
Import script:    {0}
Python module:    {1}
SoapySDR library: {2}""".format(COMPILE_ABI_VERSION, PYTHONLIB_ABI_VERSION, CORELIB_ABI_VERSION))
%}

////////////////////////////////////////////////////////////////////////
// Include all major headers to compile against
////////////////////////////////////////////////////////////////////////
%{
#include <SoapySDR/Version.hpp>
#include <SoapySDR/Modules.hpp>
#include <SoapySDR/Device.hpp>
#include <SoapySDR/Errors.hpp>
#include <SoapySDR/Formats.hpp>
#include <SoapySDR/Time.hpp>
#include <SoapySDR/Logger.hpp>
#include <cstring>
%}

////////////////////////////////////////////////////////////////////////
// http://www.swig.org/Doc2.0/Library.html#Library_stl_exceptions
////////////////////////////////////////////////////////////////////////
%include <exception.i>

%exception
{
    try{$action}
    SWIG_CATCH_STDEXCEPT
    catch (...)
    {SWIG_exception(SWIG_RuntimeError, "unknown");}
}

////////////////////////////////////////////////////////////////////////
// Config header defines API export
////////////////////////////////////////////////////////////////////////
%include <SoapySDR/Config.h>

////////////////////////////////////////////////////////////////////////
// Commonly used data types
////////////////////////////////////////////////////////////////////////
%include <std_complex.i>
%include <std_string.i>
%include <std_vector.i>
%include <std_map.i>
%include <SoapySDR/Types.hpp>

//handle arm 32-bit case where size_t and unsigned are the same
#ifdef SIZE_T_IS_UNSIGNED_INT
%typedef unsigned int size_t;
#else
%template(SoapySDRUnsignedList) std::vector<unsigned>;
#endif

%template(SoapySDRKwargs) std::map<std::string, std::string>;
%template(SoapySDRKwargsList) std::vector<SoapySDR::Kwargs>;
%template(SoapySDRArgInfoList) std::vector<SoapySDR::ArgInfo>;
%template(SoapySDRStringList) std::vector<std::string>;
%template(SoapySDRRangeList) std::vector<SoapySDR::Range>;
%template(SoapySDRSizeList) std::vector<size_t>;
%template(SoapySDRDoubleList) std::vector<double>;
%template(SoapySDRDeviceList) std::vector<SoapySDR::Device *>;

%extend std::map<std::string, std::string>
{
    %insert("python")
    %{
        def __str__(self):
            out = list()
            for k, v in self.iteritems():
                out.append("%s=%s"%(k, v))
            return '{'+(', '.join(out))+'}'

        def __repr__(self):
            return self.__str__()
    %}
};

%extend SoapySDR::Range
{
    %insert("python")
    %{
        def __str__(self):
            fields = [self.minimum(), self.maximum()]
            if self.step() != 0.0: fields.append(self.step())
            return ', '.join(['%g'%f for f in fields])

        def __repr__(self):
            return self.__str__()
    %}
};

////////////////////////////////////////////////////////////////////////
// Stream result class
// Helps us deal with stream calls that return by reference
////////////////////////////////////////////////////////////////////////
%inline %{
    struct StreamResult
    {
        StreamResult(void):
            ret(0), flags(0), timeNs(0), chanMask(0){}
        int ret;
        int flags;
        long long timeNs;
        size_t chanMask;
    };
%}

%extend StreamResult
{
    %insert("python")
    %{
        def __str__(self):
            return "ret=%s, flags=%s, timeNs=%s"%(self.ret, self.flags, self.timeNs)

        def __repr__(self):
            return self.__str__()
    %}
};

////////////////////////////////////////////////////////////////////////
// Native stream format class
// Allows proper wrapper for SoapySDR::Device::getNativeStreamFormat()
////////////////////////////////////////////////////////////////////////
%inline %{
    struct NativeStreamFormat
    {
        std::string format;
        double fullScale;
    };
%}

%extend NativeStreamFormat
{
    %insert("python")
    %{
        def __str__(self):
            return "format=%s, fullScale=%f"%(self.format, self.fullScale)

        def __repr__(self):
            return self.__str__()
    %}
};

////////////////////////////////////////////////////////////////////////
// Constants SOAPY_SDR_*
////////////////////////////////////////////////////////////////////////
%include <SoapySDR/Constants.h>
//import types.h for the defines
%include <SoapySDR/Types.h>
%include <SoapySDR/Errors.h>
%include <SoapySDR/Version.h>
%include <SoapySDR/Formats.h>

////////////////////////////////////////////////////////////////////////
// Logging tie-ins for python
////////////////////////////////////////////////////////////////////////
%include <SoapySDR/Logger.h>
%include <SoapySDR/Logger.hpp>

%{
#include <mutex>

// The Python callable receiving log messages, or nullptr for the default C handler.
// Holds a strong reference. Guarded by the mutex; refcounts are only touched with the GIL held.
static std::mutex _SoapySDR_logHandlerMutex;
static PyObject *_SoapySDR_logHandler = nullptr;

// Registered with SoapySDR while a Python handler is set. Called from any thread,
// including driver threads that Python has never seen.
static void _SoapySDR_pythonLogTrampoline(const SoapySDR::LogLevel logLevel, const char *message)
{
    if (!Py_IsInitialized()) return;
    PyGILState_STATE gil = PyGILState_Ensure();

    PyObject *handler = nullptr;
    {
        std::lock_guard<std::mutex> lock(_SoapySDR_logHandlerMutex);
        handler = _SoapySDR_logHandler;
        Py_XINCREF(handler);
    }

    if (handler != nullptr)
    {
        PyObject *ret = PyObject_CallFunction(handler, "iN", int(logLevel),
            PyUnicode_DecodeUTF8(message, Py_ssize_t(std::strlen(message)), "replace"));
        // There is no Python caller to raise into, so report like other callbacks do.
        if (ret == nullptr) PyErr_WriteUnraisable(handler);
        Py_XDECREF(ret);
        Py_DECREF(handler);
    }

    PyGILState_Release(gil);
}
%}

%nothread _SoapySDR_setPythonLogHandler;
%inline %{
    // Called with the GIL held (see %nothread above).
    void _SoapySDR_setPythonLogHandler(PyObject *handler)
    {
        if (handler == Py_None) handler = nullptr;
        if (handler == nullptr) SoapySDR::registerLogHandler(nullptr);

        Py_XINCREF(handler);
        PyObject *previous = nullptr;
        {
            std::lock_guard<std::mutex> lock(_SoapySDR_logHandlerMutex);
            previous = _SoapySDR_logHandler;
            _SoapySDR_logHandler = handler;
        }

        if (handler != nullptr) SoapySDR::registerLogHandler(&_SoapySDR_pythonLogTrampoline);

        // Released outside the lock: the old handler's destructor may log.
        Py_XDECREF(previous);
    }
%}

%insert("python")
%{
import atexit

def registerLogHandler(handler):
    """Register a new system log handler.

    Platforms should call this to replace the default stdio handler.

    :param handler: is a callback function that's called each time an event is
    to be logged by the SoapySDR module.  It is passed the log level and the
    the log message, and may be called from driver threads.  The callback
    shouldn't return anything.  Exceptions it raises cannot propagate to a
    caller; they are reported through sys.unraisablehook.
    Alternately, setting handler to None restores the default.

    :type handler: Callable[[int, str], None] or None

    :returns: None
    """
    if handler is not None and not callable(handler):
        raise TypeError("log handler must be callable or None")
    _SoapySDR_setPythonLogHandler(handler)

# Driver threads may still log while the interpreter shuts down.
atexit.register(_SoapySDR_setPythonLogHandler, None)
%}

////////////////////////////////////////////////////////////////////////
// Utility functions
////////////////////////////////////////////////////////////////////////
%include <SoapySDR/Errors.hpp>
%include <SoapySDR/Version.hpp>
%include <SoapySDR/Modules.hpp>
%include <SoapySDR/Formats.hpp>
%include <SoapySDR/Time.hpp>

%include <SoapySDR/Logger.hpp>

////////////////////////////////////////////////////////////////////////
// Device object
////////////////////////////////////////////////////////////////////////

// Rename one shadowed overloaded method
%rename(make_listStrArgs) SoapySDR::Device::make(const std::vector<std::string> &);

// Replaced by a Python unmake that also detaches the handle from its proxy.
%ignore SoapySDR::Device::unmake;

// A closed device's proxy holds a null pointer; refuse to call through it.
%typemap(check) SoapySDR::Device *self, const SoapySDR::Device *self
{
    if ($1 == nullptr) SWIG_exception_fail(SWIG_ValueError, "SoapySDR.Device is closed");
}

%{
#include <mutex>

static std::mutex _SoapySDR_deviceHandleMutex;
%}

// Called with the GIL held (see %nothread) so that refcounts and proxies can be touched.
%nothread _SoapySDR_unmakeDevices;
%inline %{
    // Detach each proxy's device pointer and unmake the devices.
    // Proxies already detached are skipped, so a device is unmade at most once per proxy.
    // Returns false, unmaking nothing, if any item is not a SoapySDR.Device.
    bool _SoapySDR_unmakeDevices(PyObject *proxies)
    {
        PyObject *seq = PySequence_Fast(proxies, "expected a sequence of SoapySDR.Device");
        if (seq == nullptr)
        {
            PyErr_Clear();
            return false;
        }

        std::vector<SoapySDR::Device *> devices;
        std::vector<SwigPyObject *> handles;
        const Py_ssize_t size = PySequence_Fast_GET_SIZE(seq);
        for (Py_ssize_t i = 0; i < size; i++)
        {
            PyObject *proxy = PySequence_Fast_GET_ITEM(seq, i);
            void *ptr = nullptr;
            SwigPyObject *handle = SWIG_Python_GetSwigThis(proxy);
            if (handle == nullptr || !SWIG_IsOK(SWIG_ConvertPtr(proxy, &ptr, SWIGTYPE_p_SoapySDR__Device, 0)))
            {
                Py_DECREF(seq);
                return false;
            }
            handles.push_back(handle);
        }
        Py_DECREF(seq);

        {
            std::lock_guard<std::mutex> lock(_SoapySDR_deviceHandleMutex);
            for (auto *handle : handles)
            {
                if (handle->ptr != nullptr) devices.push_back(static_cast<SoapySDR::Device *>(handle->ptr));
                handle->ptr = nullptr;
            }
        }

        std::exception_ptr error;
        Py_BEGIN_ALLOW_THREADS
        try {SoapySDR::Device::unmake(devices);}
        catch (...) {error = std::current_exception();}
        Py_END_ALLOW_THREADS
        if (error) std::rethrow_exception(error);
        return true;
    }
%}

// These are being replaced later.
%ignore SoapySDR::Device::getNativeStreamFormat;
%ignore SoapySDR::Device::readStream;
%ignore SoapySDR::Device::writeStream;
%ignore SoapySDR::Device::readStreamStatus;

// These have no meaning on this layer.
%ignore SoapySDR::Device::getNumDirectAccessBuffers;
%ignore SoapySDR::Device::getDirectAccessBufferAddrs;
%ignore SoapySDR::Device::acquireReadBuffer;
%ignore SoapySDR::Device::releaseReadBuffer;
%ignore SoapySDR::Device::acquireWriteBuffer;
%ignore SoapySDR::Device::releaseWriteBuffer;
%ignore SoapySDR::Device::getNativeDeviceHandle;

%nodefaultctor SoapySDR::Device;
%include <SoapySDR/Device.hpp>

//narrow import * to SOAPY_SDR_ constants
%pythoncode %{

__all__ = list()
for key in sorted(globals().keys()):
    if key.startswith('SOAPY_SDR_'):
        __all__.append(key)
%}

//make device a constructable class
%insert("python")
%{
class Device(Device):
    # Possible call styles:
    # Device()                                                   # simple make() with Kwargs.
    # Device(driver="rtlsdr")                                    # simple make() with Kwargs.
    # Device({ "driver": "rtlsdr" })                             # simple make() with Kwargs
    # Device("driver=rtlsdr")                                    # simple make() with string
    # Device(("driver=rtlsdr", "driver=plutosdr"))               # parallel make() with string
    # Device(({ "driver": "rtlsdr" }, { "driver": "plutosdr" })) # parallel make() with Kwargs
    # Device({ "driver": "rtlsdr" }, { "driver": "plutosdr" })   # parallel make() with Kwargs
    # Device("driver=rtlsdr", "driver=plutosdr")                 # parallel make() with string
    def __new__(cls, *args, **kwargs):
        if kwargs:
            return cls.make(*args, kwargs)
        if len(args) == 1 and isinstance(args[0], tuple) and args[0] and isinstance(args[0][0], str):
            return cls.make_listStrArgs(*args)
        if len(args) > 1 and isinstance(args[0], str):
            return cls.make_listStrArgs(args)
        if len(args) > 1 and isinstance(args[0], dict):
            return cls.make(args)
        return cls.make(*args, **kwargs)

def extractBuffPointer(buff):
    if hasattr(buff, '__array_interface__'): return buff.__array_interface__['data'][0]
    if hasattr(buff, 'buffer_info'): return buff.buffer_info()[0]
    if hasattr(buff, '__long__'): return long(buff)
    if hasattr(buff, '__int__'): return int(buff)
    raise Exception("Unrecognized data format: " + str(type(buff)))
%}

%extend SoapySDR::Device
{
    //additional overloads for writeSetting for basic types
    %template(writeSetting) SoapySDR::Device::writeSetting<bool>;
    %template(writeSetting) SoapySDR::Device::writeSetting<double>;
    %template(writeSetting) SoapySDR::Device::writeSetting<long long>;
    %template(readSensorBool) SoapySDR::Device::readSensor<bool>;
    %template(readSensorInt) SoapySDR::Device::readSensor<long long>;
    %template(readSensorFloat) SoapySDR::Device::readSensor<double>;
    %template(readSettingBool) SoapySDR::Device::readSetting<bool>;
    %template(readSettingInt) SoapySDR::Device::readSetting<long long>;
    %template(readSettingFloat) SoapySDR::Device::readSetting<double>;

    NativeStreamFormat __getNativeStreamFormat(const int direction, const size_t channel)
    {
        NativeStreamFormat format;
        format.format = self->getNativeStreamFormat(direction, channel, format.fullScale);

        return format;
    }

    StreamResult __readStream(SoapySDR::Stream *stream, const std::vector<size_t> &buffs, const size_t numElems, const int flags, const long timeoutUs)
    {
        StreamResult sr;
        sr.flags = flags;
        std::vector<void *> ptrs(buffs.size());
        for (size_t i = 0; i < buffs.size(); i++) ptrs[i] = (void *)buffs[i];
        sr.ret = self->readStream(stream, (&ptrs[0]), numElems, sr.flags, sr.timeNs, timeoutUs);
        return sr;
    }

    StreamResult __writeStream(SoapySDR::Stream *stream, const std::vector<size_t> &buffs, const size_t numElems, const int flags, const long long timeNs, const long timeoutUs)
    {
        StreamResult sr;
        sr.flags = flags;
        std::vector<const void *> ptrs(buffs.size());
        for (size_t i = 0; i < buffs.size(); i++) ptrs[i] = (const void *)buffs[i];
        sr.ret = self->writeStream(stream, (&ptrs[0]), numElems, sr.flags, timeNs, timeoutUs);
        return sr;
    }

    StreamResult __readStreamStatus(SoapySDR::Stream *stream, const long timeoutUs)
    {
        StreamResult sr;
        sr.ret = self->readStreamStatus(stream, sr.chanMask, sr.flags, sr.timeNs, timeoutUs);
        return sr;
    }

    %insert("python")
    %{
        @staticmethod
        def unmake(device):
            r"""
            Unmake or release a device object handle, or a list/tuple of them.
            The device object is closed afterwards; calling unmake or close again does nothing.
            :type device: SoapySDR.Device or list/tuple of SoapySDR.Device
            """
            devices = device if isinstance(device, (list, tuple)) else (device,)
            if not _SoapySDR_unmakeDevices(devices):
                raise TypeError("expected SoapySDR.Device or a list/tuple of them")

        def close(self):
            r"""Release this device handle. Safe to call more than once."""
            Device.unmake(self)

        def __del__(self): self.close()

        def __str__(self):
            try: return "%s:%s"%(self.getDriverKey(), self.getHardwareKey())
            except ValueError: return "closed SoapySDR.Device"

        def __repr__(self): return self.__str__()

        def getNativeStreamFormat(self, direction, chan):
            r"""
            Get the hardware's native stream format for this channel.
            This is the format used by the underlying transport layer.
            :type direction: int
            :param direction: the channel direction RX or TX
            :type chan: an available channel on the device
            :rtype SoapySDR.NativeStreamFormat
            :returns the native stream format and max possible value
            """
            return self.__getNativeStreamFormat(direction, chan)

        def readStream(self, stream, buffs, numElems, flags = 0, timeoutUs = 100000):
            r"""
            Read elements from a stream for reception.
            :type stream: SoapySDR.Stream
            :param stream: SoapySDR stream handle
            :type buffs: numpy.ndarray
            :param buffs: a 2D NumPy array of the underlying stream type
            :type numElems: int
            :param numElems: the number of elements in each buffer
            :type timeoutUs: int
            :param timeoutUs: the timeout in microseconds
            :rtype: SoapySDR.StreamResult
            :returns the number of elements read per buffer, plus metadata
            """
            ptrs = [extractBuffPointer(b) for b in buffs]
            return self.__readStream(stream, ptrs, numElems, flags, timeoutUs)

        def writeStream(self, stream, buffs, numElems, flags = 0, timeNs = 0, timeoutUs = 100000):
            r"""
            Write elements to a stream for transmission.
            :type stream: SoapySDR.Stream
            :param stream: SoapySDR stream handle
            :type numElems: int
            :param numElems: the number of elements in each buffer
            :type flags: int
            :param flags: optional input flags
            :type timeNs: int
            :param timeNs: the buffer's timestamp in nanoseconds
            :type timeoutUs: int
            :param timeoutUs: the timeout in microseconds
            :rtype: SoapySDR.StreamResult
            :returns the number of elements written per buffer, plus metadata
            """
            ptrs = [extractBuffPointer(b) for b in buffs]
            return self.__writeStream(stream, ptrs, numElems, flags, timeNs, timeoutUs)

        def readStreamStatus(self, stream, timeoutUs = 100000):
            r"""
            Readback status information about a stream. This call
            is typically used on a transmit stream to report time
            errors, underflows, and burst completion.
            :type stream: SoapySDR.Stream
            :param stream: SoapySDR stream handle
            :type timeoutUs: int
            :param timeoutUs: the timeout in microseconds
            :rtype: SoapySDR.StreamResult
            :returns any stream errors, plus other metadata
            """
            return self.__readStreamStatus(stream, timeoutUs)
    %}
};
