using System;
using System.Threading.Tasks;
using Discord;
using Discord.WebSocket;

namespace server
{
    public class AddCommand : ICommand
    {
        public string Name => "add";
        public string Description => "Add time to a license code";
        public string Parameters => "<day|hour> <amount> <license>";

        public async Task Execute(SocketMessage message, string[] args)
        {
            if (args.Length < 3)
            {
                await message.Channel.SendMessageAsync($"Usage: `{Commands.Prefix}add <day|hour> <amount> <license>`", messageReference: new MessageReference(message.Id, message.Channel.Id));
                return;
            }

            var unit = args[0].ToLower();
            if (unit != "day" && unit != "hour")
            {
                await message.Channel.SendMessageAsync("❌ Time unit must be `day` or `hour`.", messageReference: new MessageReference(message.Id, message.Channel.Id));
                return;
            }

            if (!decimal.TryParse(args[1], out decimal amount))
            {
                await message.Channel.SendMessageAsync("❌ `<amount>` must be a number.", messageReference: new MessageReference(message.Id, message.Channel.Id));
                return;
            }

            var key = args[2];
            decimal daysToAdd = unit == "hour" ? amount / 24m : amount;

            var success = LicenseManager.AddDays(key, daysToAdd, false);

            if (!success)
            {
                await message.Channel.SendMessageAsync($"❌ License `{key}` not found.", messageReference: new MessageReference(message.Id, message.Channel.Id));
                return;
            }

            var embed = new EmbedBuilder()
                .WithTitle("⏳ Time Added")
                .WithColor(Color.Teal)
                .AddField("Key", $"`{key}`", false)
                .AddField("Added", $"{amount} {unit}(s)", true)
                .WithCurrentTimestamp()
                .Build();

            await message.Channel.SendMessageAsync(embed: embed, messageReference: new MessageReference(message.Id, message.Channel.Id));
        }
    }
}
