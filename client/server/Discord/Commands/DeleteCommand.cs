using System;
using System.Threading.Tasks;
using Discord;
using Discord.WebSocket;

namespace server
{
    public class DeleteCommand : ICommand
    {
        public string Name => "delete";
        public string Description => "Delete a license code";
        public string Parameters => "<license>";

        public async Task Execute(SocketMessage message, string[] args)
        {
            if (args.Length < 1)
            {
                await message.Channel.SendMessageAsync($"Usage: `{Commands.Prefix}delete <license>`", messageReference: new MessageReference(message.Id, message.Channel.Id));
                return;
            }

            var key = args[0];
            var success = LicenseManager.DeleteLicense(key);

            if (!success)
            {
                await message.Channel.SendMessageAsync($"❌ License `{key}` not found.", messageReference: new MessageReference(message.Id, message.Channel.Id));
                return;
            }

            var embed = new EmbedBuilder()
                .WithTitle("🗑️ License Deleted")
                .WithColor(Color.Red)
                .AddField("Key", $"`{key}`", false)
                .WithCurrentTimestamp()
                .Build();

            await message.Channel.SendMessageAsync(embed: embed, messageReference: new MessageReference(message.Id, message.Channel.Id));
        }
    }
}
