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
    public class CreateCommand : ICommand
    {
        public string Name => "create";
        public string Description => "Create a license code";
        public string Parameters => "[license] <days>";

        public async Task Execute(SocketMessage message, string[] args)
        {
            if (args.Length == 0)
            {
                await message.Channel.SendMessageAsync($"Usage: `{Commands.Prefix}create [license] <days>`", messageReference: new MessageReference(message.Id, message.Channel.Id));
                return;
            }

            string customKey = null;
            decimal days;

            if (args.Length >= 2)
            {
                customKey = args[0];
                if (!decimal.TryParse(args[1], out days) || days <= 0)
                {
                    await message.Channel.SendMessageAsync("❌ `<days>` must be a positive number.", messageReference: new MessageReference(message.Id, message.Channel.Id));
                    return;
                }
            }
            else
            {
                if (!decimal.TryParse(args[0], out days) || days <= 0)
                {
                    await message.Channel.SendMessageAsync("❌ `<days>` must be a positive number.", messageReference: new MessageReference(message.Id, message.Channel.Id));
                    return;
                }
            }

            var license = customKey != null
                ? LicenseManager.CreateLicense(days, customKey)
                : LicenseManager.CreateLicense(days);

            if (license == null)
            {
                await message.Channel.SendMessageAsync("❌ A license with that key already exists.", messageReference: new MessageReference(message.Id, message.Channel.Id));
                return;
            }

            var embed = new EmbedBuilder()
                .WithTitle("✅ License Created")
                .WithColor(Color.Green)
                .AddField("Key", $"`{license.key}`", false)
                .AddField("Duration", $"{days} day(s)", true)
                .WithCurrentTimestamp()
                .Build();

            await message.Channel.SendMessageAsync(embed: embed, messageReference: new MessageReference(message.Id, message.Channel.Id));
        }
    }
}