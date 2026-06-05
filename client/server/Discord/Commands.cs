using Discord;
using Discord.WebSocket;

using System;
using System.Linq;
using System.Threading.Tasks;
using System.Collections.Generic;

namespace server
{
    public interface ICommand
    {
        string Name { get; }
        string Description { get; }
        string Parameters { get; }
        Task Execute(SocketMessage message, string[] args);
    }

    public static class CommandRegistry
    {
        private static readonly Dictionary<string, ICommand> _commands = new Dictionary<string, ICommand>();

        public static void Register(ICommand command)
        {
            _commands[command.Name] = command;
        }

        public static bool TryGetCommand(string name, out ICommand command)
        {
            return _commands.TryGetValue(name, out command);
        }

        public static IEnumerable<ICommand> GetAllCommands() => _commands.Values;

        public static void Initialize()
        {
            Register(new CreateCommand());
            Register(new BulkCreateCommand());
            Register(new DeleteCommand());
            Register(new ResetCommand());
            Register(new UnresetCommand());
            Register(new AddCommand());
            Register(new BulkAddCommand());
            Register(new InfoCommand());
            Register(new KeyListCommand());
            Register(new HelpCommand());
        }
    }

    public class Commands
    {
        public static string Prefix = ".";
        public static DiscordSocketClient Socket = new DiscordSocketClient(new DiscordSocketConfig()
        {
            LogLevel = LogSeverity.Debug,
            DefaultRetryMode = RetryMode.AlwaysRetry,
            GatewayIntents = GatewayIntents.Guilds | GatewayIntents.GuildMessages | GatewayIntents.MessageContent | GatewayIntents.DirectMessages
        });

        public static async Task Ready()
        {
            await Task.Delay(1);
            ConsoleLogger.Log("DISCORD", ConsoleColor.Blue, $"Bot is ready '{Socket.CurrentUser.Username}#{Socket.CurrentUser.Discriminator}'");
        }

        public static async Task MessageReceived(SocketMessage message)
        {
            //add a check if message is in Channels.Command or not, only allow command channel commands

            if (message.Author.IsBot) return;
            if (!message.Content.StartsWith(Prefix, StringComparison.OrdinalIgnoreCase)) return;
            if (message.Content.StartsWith(Prefix + Prefix)) return;

            var userMessage = message as SocketUserMessage;
            if (userMessage == null) return;

            var contentWithoutPrefix = message.Content.Substring(Prefix.Length);
            if (contentWithoutPrefix.StartsWith(" ")) return;

            var parts = contentWithoutPrefix.Split(new[] { ' ' }, StringSplitOptions.RemoveEmptyEntries);
            if (parts.Length == 0) return;

            var commandName = parts[0].ToLower();
            var args = parts.Skip(1).ToArray();

            try
            {
                if (CommandRegistry.TryGetCommand(commandName, out var command))
                {
                    await command.Execute(message, args);
                }
                else
                {
                    await message.Channel.SendMessageAsync($"Unknown command: `{commandName}`");
                }
            }
            catch (Exception ex)
            {
                ErrorLogger.Log(ex, $"Commands.MessageReceived: {message.Content}");
                await message.Channel.SendMessageAsync("An unknown error occurred.", false, messageReference: new MessageReference(message.Id, message.Channel.Id));
            }
        }
    }
}