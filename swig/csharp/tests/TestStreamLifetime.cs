// Copyright (c) 2026 Terry Reinert
// SPDX-License-Identifier: BSL-1.0

using System;
using System.Collections.Generic;

using NUnit.Framework;

[TestFixture]
public class TestStreamLifetime
{
    private static readonly uint[] OneChannel = new uint[] { 0 };

    private static Pothosware.SoapySDR.Device GetTestDevice() =>
        new Pothosware.SoapySDR.Device("driver=null,type=null");

    [Test]
    public void Test_StreamOfDisposedDeviceThrows()
    {
        var device = GetTestDevice();
        var rxStream = device.SetupRxStream(Pothosware.SoapySDR.StreamFormat.ComplexFloat32, OneChannel, "");
        var txStream = device.SetupTxStream(Pothosware.SoapySDR.StreamFormat.ComplexFloat32, OneChannel, "");
        rxStream.Activate();

        device.Dispose();

        var buffer = new float[1024];
        Assert.Throws<InvalidOperationException>(() => rxStream.Read(new Span<float>(buffer), 1000, out var _));
        Assert.Throws<InvalidOperationException>(() => txStream.Write(new ReadOnlySpan<float>(buffer), Pothosware.SoapySDR.StreamFlags.None, 0, 1000, out var _));
        Assert.Throws<InvalidOperationException>(() => rxStream.Read(new Memory<float>(buffer), 1000, out var _));
        Assert.Throws<InvalidOperationException>(() => { var _ = rxStream.MTU; });
        Assert.Throws<InvalidOperationException>(() => rxStream.Activate());
        Assert.Throws<InvalidOperationException>(() => rxStream.Close());

        // Disposing a stream that its device already closed does nothing.
        rxStream.Dispose();
        txStream.Dispose();
    }

    [Test]
    public void Test_StreamDispose()
    {
        using (var device = GetTestDevice())
        {
            var stream = device.SetupRxStream(Pothosware.SoapySDR.StreamFormat.ComplexFloat32, OneChannel, "");
            stream.Activate();

            stream.Dispose();
            stream.Dispose();

            Assert.Throws<InvalidOperationException>(() => stream.Activate());
        }
    }

    [Test]
    public void Test_DeviceAndStreamHashCodes()
    {
        using (var device = GetTestDevice())
        using (var stream = device.SetupRxStream(Pothosware.SoapySDR.StreamFormat.ComplexFloat32, OneChannel, ""))
        {
            Assert.AreEqual(device.GetHashCode(), device.GetHashCode());
            Assert.AreEqual(stream.GetHashCode(), stream.GetHashCode());

            var set = new HashSet<object> { device, stream };
            Assert.AreEqual(2, set.Count);
        }
    }

    [Test]
    public void Test_ReadRejectsZeroPointer()
    {
        using (var device = GetTestDevice())
        using (var stream = device.SetupRxStream(Pothosware.SoapySDR.StreamFormat.ComplexFloat32, OneChannel, ""))
        {
            Assert.Throws<ArgumentNullException>(() => stream.Read(new IntPtr[] { IntPtr.Zero }, 128, 1000, out var _));
        }
    }

    public static int Main(string[] args) => TestRunner.RunNUnitTest("TestStreamLifetime");
}
