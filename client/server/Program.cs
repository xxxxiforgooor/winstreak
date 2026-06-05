using Discord;
using System;
using System.Collections.Generic;
using System.Linq;
using System.Text;
using System.Threading.Tasks;

namespace server
{
    class Program
    {
        static async Task Main(string[] args)
        {
            Console.Title = "Orion Colorbot";
            Console.OutputEncoding = Encoding.UTF8;
            Console.WriteLine();

            TCP.server = new SimpleTcpServer(Config.Server.IpPort);
            TCP.server.Events.DataReceived += TCP.DataReceived;
            TCP.server.Events.ClientDisconnected += TCP.ClientDisconnected;
            TCP.server.Start();
            ConsoleLogger.Log("SERVER", ConsoleColor.Yellow, $"TCP listener started on port {Config.Server.IpPort.Split(':')[1]}");

            await Commands.Socket.LoginAsync(TokenType.Bot, Config.Discord.BotToken, true);
            await Commands.Socket.StartAsync();
            Commands.Socket.Ready += Commands.Ready;
            Commands.Socket.MessageReceived += Commands.MessageReceived;
            CommandRegistry.Initialize();

            await Task.Delay(-1);
        }
    }
}