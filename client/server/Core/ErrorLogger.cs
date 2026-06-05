using System;
using System.IO;

namespace server
{
    public static class ErrorLogger
    {
        private static readonly object _lock = new object();
        private static readonly string _logPath = Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "error.log");

        public static void Log(Exception ex, string context = null)
        {
            lock (_lock)
            {
                using (var writer = new StreamWriter(_logPath, append: true))
                {
                    writer.WriteLine("==================================================");
                    writer.WriteLine($"  Timestamp : {DateTime.UtcNow:yyyy-MM-dd HH:mm:ss} UTC");
                    writer.WriteLine($"  Level     : EXCEPTION");

                    if (!string.IsNullOrWhiteSpace(context))
                        writer.WriteLine($"  Context   : {context}");

                    writer.WriteLine($"  Type      : {ex.GetType().FullName}");
                    writer.WriteLine($"  Message   : {ex.Message}");
                    writer.WriteLine($"  Source    : {ex.Source}");
                    writer.WriteLine($"  Target    : {ex.TargetSite}");
                    writer.WriteLine($"  Stack     :");

                    if (!string.IsNullOrWhiteSpace(ex.StackTrace))
                    {
                        foreach (var line in ex.StackTrace.Split(new[] { Environment.NewLine }, StringSplitOptions.None))
                            writer.WriteLine($"              {line.Trim()}");
                    }

                    if (ex.InnerException != null)
                    {
                        writer.WriteLine($"  Inner     : [{ex.InnerException.GetType().FullName}] {ex.InnerException.Message}");
                    }

                    writer.WriteLine("==================================================");
                    writer.WriteLine();
                }
            }
        }

        public static void Log(string message, string context = null)
        {
            lock (_lock)
            {
                using (var writer = new StreamWriter(_logPath, append: true))
                {
                    writer.WriteLine("==================================================");
                    writer.WriteLine($"  Timestamp : {DateTime.UtcNow:yyyy-MM-dd HH:mm:ss} UTC");
                    writer.WriteLine($"  Level     : ERROR");

                    if (!string.IsNullOrWhiteSpace(context))
                        writer.WriteLine($"  Context   : {context}");

                    writer.WriteLine($"  Message   : {message}");
                    writer.WriteLine("==================================================");
                    writer.WriteLine();
                }
            }
        }
    }
}