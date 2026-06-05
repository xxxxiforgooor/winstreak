using System;
using System.Threading.Tasks;
using Discord;
using Discord.WebSocket;

namespace server
{
    public class UnresetCommand : ICommand
    {
        public string Name => "unreset";
        public string Description => "Undo HWID reset for a license code";
        public string Parameters => "<license>";

        public async Task Execute(SocketMessage message, string[] args)
        {
            if (args.Length < 1)
            {
                await message.Channel.SendMessageAsync($"Usage: `{Commands.Prefix}unreset <license>`", messageReference: new MessageReference(message.Id, message.Channel.Id));
                return;
            }

            var key = args[0];
            var license = LicenseManager.GetLicense(key);

            if (license == null)
            {
                await message.Channel.SendMessageAsync($"❌ License `{key}` not found.", messageReference: new MessageReference(message.Id, message.Channel.Id));
                return;
            }

            license.is_resetted = false;
            Database.UpdateLicense(license);

            var embed = new EmbedBuilder()
                .WithTitle("🔒 License HWID Unreset")
                .WithColor(Color.Blue)
                .AddField("Key", $"`{key}`", false)
                .AddField("Status", "is_resetted = `false`", true)
                .WithCurrentTimestamp()
                .Build();

            await message.Channel.SendMessageAsync(embed: embed, messageReference: new MessageReference(message.Id, message.Channel.Id));
        }
    }
}
