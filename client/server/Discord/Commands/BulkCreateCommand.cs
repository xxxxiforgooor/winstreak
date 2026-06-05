using System;
using System.Collections.Generic;
using System.Linq;
using System.Text;
using System.Threading.Tasks;
using Discord;
using Discord.WebSocket;

namespace server
{
    public class BulkCreateCommand : ICommand
    {
        public string Name => "bulkcreate";
        public string Description => "Bulk create license codes";
        public string Parameters => "<days> <amount>";

        public async Task Execute(SocketMessage message, string[] args)
        {
            if (args.Length < 2)
            {
                await message.Channel.SendMessageAsync($"Usage: `{Commands.Prefix}bulkcreate <days> <amount>`", messageReference: new MessageReference(message.Id, message.Channel.Id));
                return;
            }

            if (!decimal.TryParse(args[0], out decimal days) || days <= 0)
            {
                await message.Channel.SendMessageAsync("❌ `<days>` must be a positive number.", messageReference: new MessageReference(message.Id, message.Channel.Id));
                return;
            }

            if (!int.TryParse(args[1], out int amount) || amount <= 0 || amount > 100)
            {
                await message.Channel.SendMessageAsync("❌ `<amount>` must be a positive number (max 100).", messageReference: new MessageReference(message.Id, message.Channel.Id));
                return;
            }

            var createdKeys = new List<string>();
            for (int i = 0; i < amount; i++)
            {
                var license = LicenseManager.CreateLicense(days);
                if (license != null)
                    createdKeys.Add(license.key);
            }

            if (createdKeys.Count == 0)
            {
                await message.Channel.SendMessageAsync("❌ Failed to create any licenses.", messageReference: new MessageReference(message.Id, message.Channel.Id));
                return;
            }

            var sb = new StringBuilder();
            foreach (var key in createdKeys)
                sb.AppendLine(key);

            var embed = new EmbedBuilder()
                .WithTitle($"✅ Bulk Created {createdKeys.Count} License(s)")
                .WithColor(Color.Green)
                .AddField("Duration", $"{days} day(s)", true)
                .AddField("Count", $"{createdKeys.Count}", true)
                .WithDescription($"```\n{sb.ToString().TrimEnd()}\n```")
                .WithCurrentTimestamp()
                .Build();

            await message.Channel.SendMessageAsync(embed: embed, messageReference: new MessageReference(message.Id, message.Channel.Id));
        }
    }
}
