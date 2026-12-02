// Copyright (c) 2020-2021 Nicholas Corgan
// SPDX-License-Identifier: BSL-1.0

using System;
using System.Runtime.ExceptionServices;

namespace Pothosware.SoapySDR
{
    /// <summary>
    /// SoapySDR's logging interface.
    ///
    /// Through this, messages can be logged to console or file by registering C# delegates.
    /// The logging API is designed to match System.String.Format().
    /// </summary>
    public class Logger
    {
        /// <summary>
        /// The signature of a function to use for logging.
        /// </summary>
        /// <param name="logLevel">The message's level of importance.</param>
        /// <param name="message">The message text.</param>
        public delegate void LoggerDelegate(LogLevel logLevel, string message);

        // Read from driver threads.
        private static volatile LoggerDelegate Delegate = null;

        private class CSharpLogHandler : LogHandlerBase
        {
            public CSharpLogHandler() : base()
            {
            }

            // Called from native code, possibly on a driver thread, so an exception must not
            // unwind through it. One raised during Logger.Log is rethrown to its caller once
            // native code has returned; any other is reported on stderr.
            public override void Handle(LogLevel logLevel, string message)
            {
                try
                {
                    Delegate?.Invoke(logLevel, message);
                }
                catch (Exception ex)
                {
                    if (InLog && PendingException == null) PendingException = ExceptionDispatchInfo.Capture(ex);
                    else Console.Error.WriteLine("SoapySDR log handler threw an exception: {0}", ex);
                }
            }
        }

        /// <summary>
        /// The log level threshold. Messages with lower priorities are dropped.
        /// </summary>
        public static LogLevel LogLevel
        {
            get => LogHandlerBase.GetLogLevel();
            set => LogHandlerBase.SetLogLevel(value);
        }

        [ThreadStatic] private static bool InLog;

        [ThreadStatic] private static ExceptionDispatchInfo PendingException;

        // Created on first registration and kept for the life of the process.
        private static CSharpLogHandler LogHandler = null;

        private static readonly object RegistrationLock = new object();

        /// <summary>
        /// Register a custom logging function to be used for all SoapySDR logging calls.
        /// </summary>
        /// <param name="del">A logging function, or null for the default logger (prints to stderr).</param>
        public static void RegisterLogHandler(LoggerDelegate del)
        {
            lock(RegistrationLock)
            {
                if(del != null)
                {
                    if (LogHandler == null) LogHandler = new CSharpLogHandler();
                    Delegate = del;
                    LogHandlerBase.Route(true);
                }
                else
                {
                    LogHandlerBase.Route(false);
                    Delegate = null;
                }
            }
        }

        /// <summary>
        /// Log a message with a given level and string.
        /// </summary>
        /// <param name="logLevel">The message's priority</param>
        /// <param name="message">The message string</param>
        public static void Log(LogLevel logLevel, string message)
        {
            // A handler may itself call Log, so restore the outer state.
            var outerInLog = InLog;
            InLog = true;
            try
            {
                LogHandlerBase.Log(logLevel, message);
            }
            finally
            {
                InLog = outerInLog;
            }

            var pending = PendingException;
            PendingException = null;
            pending?.Throw();
        }

        /// <summary>
        /// Log a message with a given level and string, formatted with System.String.Format().
        /// </summary>
        /// <param name="logLevel">The message's priority</param>
        /// <param name="format">The message format</param>
        public static void LogF(LogLevel logLevel, string format, object arg) =>
            Log(logLevel, string.Format(format, arg));

        /// <summary>
        /// Log a message with a given level and string, formatted with System.String.Format().
        /// </summary>
        /// <param name="logLevel">The message's priority</param>
        /// <param name="format">The message format</param>
        public static void LogF(LogLevel logLevel, string format, object[] args) =>
            Log(logLevel, string.Format(format, args));

        /// <summary>
        /// Log a message with a given level and string, formatted with System.String.Format().
        /// </summary>
        /// <param name="logLevel">The message's priority</param>
        /// <param name="format">The message format</param>
        public static void LogF(LogLevel logLevel, IFormatProvider formatProvider, string format, object arg) =>
            Log(logLevel, string.Format(formatProvider, format, arg));

        /// <summary>
        /// Log a message with a given level and string, formatted with System.String.Format().
        /// </summary>
        /// <param name="logLevel">The message's priority</param>
        /// <param name="format">The message format</param>
        public static void LogF(LogLevel logLevel, IFormatProvider formatProvider, string format, object[] args) =>
            Log(logLevel, string.Format(formatProvider, format, args));

        /// <summary>
        /// Log a message with a given level and string, formatted with System.String.Format().
        /// </summary>
        /// <param name="logLevel">The message's priority</param>
        /// <param name="format">The message format</param>
        public static void LogF(LogLevel logLevel, string format, object arg0, object arg1) =>
            Log(logLevel, string.Format(format, arg0, arg1));

        /// <summary>
        /// Log a message with a given level and string, formatted with System.String.Format().
        /// </summary>
        /// <param name="logLevel">The message's priority</param>
        /// <param name="format">The message format</param>
        public static void LogF(LogLevel logLevel, IFormatProvider formatProvider, string format, object arg0, object arg1) =>
            Log(logLevel, string.Format(formatProvider, format, arg0, arg1));

        /// <summary>
        /// Log a message with a given level and string, formatted with System.String.Format().
        /// </summary>
        /// <param name="logLevel">The message's priority</param>
        /// <param name="format">The message format</param>
        public static void LogF(LogLevel logLevel, string format, object arg0, object arg1, object arg2) =>
            Log(logLevel, string.Format(format, arg0, arg1, arg2));

        /// <summary>
        /// Log a message with a given level and string, formatted with System.String.Format().
        /// </summary>
        /// <param name="logLevel">The message's priority</param>
        /// <param name="format">The message format</param>
        public static void LogF(LogLevel logLevel, IFormatProvider formatProvider, string format, object arg0, object arg1, object arg2) =>
            Log(logLevel, string.Format(formatProvider, format, arg0, arg1, arg2));
    }
}
