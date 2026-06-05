using System;
using System.Threading.Tasks;
using Discord;
using Discord.WebSocket;

namespace server
{
    public class ResetCommand : ICommand
    {
        public string Name => "reset";
        public string Description => "Reset HWID for a license code";
        public string Parameters => "<license>";

        public async Task Execute(SocketMessage message, string[] args)
        {
            if (args.Length < 1)
            {
                await message.Channel.SendMessageAsync($"Usage: `{Commands.Prefix}reset <license>`", messageReference: new MessageReference(message.Id, message.Channel.Id));
                return;
            }

            var key = args[0];
            var success = LicenseManager.ResetHwid(key);

            if (!success)
            {
                await message.Channel.SendMessageAsync($"❌ License `{key}` not found.", messageReference: new MessageReference(message.Id, message.Channel.Id));
                return;
            }

            var embed = new EmbedBuilder()
                .WithTitle("🔄 License HWID Reset")
                .WithColor(Color.Orange)
                .AddField("Key", $"`{key}`", false)
                .AddField("Status", "is_resetted = `true`", true)
                .WithCurrentTimestamp()
                .Build();

            await message.Channel.SendMessageAsync(embed: embed, messageReference: new MessageReference(message.Id, message.Channel.Id));
        }
    }
}
