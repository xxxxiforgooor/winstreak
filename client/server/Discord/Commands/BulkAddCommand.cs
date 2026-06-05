using System;
using System.Threading.Tasks;
using Discord;
using Discord.WebSocket;

namespace server
{
    public class BulkAddCommand : ICommand
    {
        public string Name => "bulkadd";
        public string Description => "Add time to all license codes";
        public string Parameters => "<day|hour> <amount>";

        public async Task Execute(SocketMessage message, string[] args)
        {
            if (args.Length < 2)
            {
                await message.Channel.SendMessageAsync($"Usage: `{Commands.Prefix}bulkadd <day|hour> <amount>`", messageReference: new MessageReference(message.Id, message.Channel.Id));
                return;
            }

            var unit = args[0].ToLower();
            if (unit != "day" && unit != "hour")
            {
                await message.Channel.SendMessageAsync("❌ Time unit must be `day` or `hour`.", messageReference: new MessageReference(message.Id, message.Channel.Id));
                return;
            }

            if (!decimal.TryParse(args[1], out decimal amount) || amount <= 0)
            {
                await message.Channel.SendMessageAsync("❌ `<amount>` must be a positive number.", messageReference: new MessageReference(message.Id, message.Channel.Id));
                return;
            }

            decimal daysToAdd = unit == "hour" ? amount / 24m : amount;

            var allLicenses = LicenseManager.GetAllLicenses();
            int updated = 0;

            foreach (var license in allLicenses)
            {
                if (LicenseManager.AddDays(license.key, daysToAdd, false))
                    updated++;
            }

            var embed = new EmbedBuilder()
                .WithTitle("⏳ Bulk Time Added")
                .WithColor(Color.Teal)
                .AddField("Added", $"{amount} {unit}(s)", true)
                .AddField("Updated", $"{updated} license(s)", true)
                .WithCurrentTimestamp()
                .Build();

            await message.Channel.SendMessageAsync(embed: embed, messageReference: new MessageReference(message.Id, message.Channel.Id));
        }
    }
}
