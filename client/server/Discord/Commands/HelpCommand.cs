using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text;
using System.Threading.Tasks;
using Discord;
using Discord.WebSocket;

namespace server
{
    public class HelpCommand : ICommand
    {
        public string Name => "help";
        public string Description => "Show all available commands";
        public string Parameters => "";

        public async Task Execute(SocketMessage message, string[] args)
        {
            var commands = CommandRegistry.GetAllCommands().OrderBy(c => c.Name).ToList();

            var embed = new EmbedBuilder()
                .WithTitle("📄 Management Commands")
                .WithColor(Color.Purple)
                .WithCurrentTimestamp();

            foreach (var command in commands)
            {
                var parameters = string.IsNullOrWhiteSpace(command.Parameters) ? "" : " " + command.Parameters;
                embed.AddField(command.Description, $"`{Commands.Prefix}{command.Name}{parameters}`", false);
            }

            await message.Channel.SendMessageAsync(embed: embed.Build(), messageReference: new MessageReference(message.Id, message.Channel.Id));
        }
    }
}