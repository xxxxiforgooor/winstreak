using System;
using System.Linq;

namespace server
{
    public static class ConsoleLogger
    {
        private static readonly object _lock = new object();

        public static void Log(string title, ConsoleColor color, string text)
        {
            lock (_lock)
            {
                Console.ForegroundColor = ConsoleColor.DarkGray;
                Console.Write(" [");
                Console.ForegroundColor = ConsoleColor.Gray;
                Console.Write(DateTime.UtcNow.ToString("HH:mm:ss"));
                Console.ForegroundColor = ConsoleColor.DarkGray;
                Console.Write("] [");
                Console.ForegroundColor = color;
                Console.Write(title);
                Console.ForegroundColor = ConsoleColor.DarkGray;
                Console.Write("] :: ");
                Console.ForegroundColor = ConsoleColor.White;
                Console.WriteLine(text);

                Console.WriteLine();
            }
        }

        public static void Log(string title, ConsoleColor color, params (string Key, string Value)[] fields)
        {
            lock (_lock)
            {
                Console.ForegroundColor = ConsoleColor.DarkGray;
                Console.Write(" [");
                Console.ForegroundColor = ConsoleColor.Gray;
                Console.Write(DateTime.UtcNow.ToString("HH:mm:ss"));
                Console.ForegroundColor = ConsoleColor.DarkGray;
                Console.Write("] [");
                Console.ForegroundColor = color;
                Console.Write(title);
                Console.ForegroundColor = ConsoleColor.DarkGray;
                Console.WriteLine("] :: ");

                if (fields == null || fields.Length == 0)
                    return;

                int maxKeyLength = fields.Max(f => f.Key.Length);
                int valuePadding = 4;

                foreach (var (key, value) in fields)
                {
                    string upperKey = key.ToUpper();

                    Console.Write(" ");

                    Console.ForegroundColor = ConsoleColor.White;
                    Console.Write(upperKey);

                    Console.ForegroundColor = ConsoleColor.DarkGray;
                    Console.Write(":");

                    int spaces = (maxKeyLength - upperKey.Length) + valuePadding;
                    Console.Write(new string(' ', spaces));

                    Console.ForegroundColor = ConsoleColor.White;
                    Console.WriteLine(value);
                }

                Console.WriteLine();
            }
        }
    }
}
