using System;
using System.Threading.Tasks;
using Discord;
using Discord.WebSocket;

namespace server
{
    public class InfoCommand : ICommand
    {
        public string Name => "info";
        public string Description => "Get information about a license code";
        public string Parameters => "<license>";

        public async Task Execute(SocketMessage message, string[] args)
        {
            if (args.Length < 1)
            {
                await message.Channel.SendMessageAsync($"Usage: `{Commands.Prefix}info <license>`", messageReference: new MessageReference(message.Id, message.Channel.Id));
                return;
            }

            var key = args[0];
            var license = LicenseManager.GetLicense(key);

            if (license == null)
            {
                await message.Channel.SendMessageAsync($"❌ License `{key}` not found.", messageReference: new MessageReference(message.Id, message.Channel.Id));
                return;
            }

            string status;
            Color color;

            if (!license.IsActivated)
            {
                status = "Not Activated";
                color = Color.LightGrey;
            }
            else if (license.IsExpired)
            {
                status = "Expired";
                color = Color.Red;
            }
            else
            {
                status = "Active";
                color = Color.Green;
            }

            var embed = new EmbedBuilder()
                .WithTitle("📋 License Information")
                .WithColor(color)
                .AddField("Key", $"`{license.key}`", false)
                .AddField("Status", status, true)
                .AddField("Initial Days", $"{license.initial_days}", true)
                .AddField("HWID Reset", $"`{license.is_resetted}`", true)
                .AddField("Time Remaining", license.TimeRemaining, true)
                .AddField("Activated", license.IsActivated ? "Yes" : "No", true)
                .AddField("HWID Bound", license.hwid != null ? "Yes" : "No", true);

            if (license.IsActivated && license.expiry.HasValue)
            {
                var expiryDate = DateTimeOffset.FromUnixTimeSeconds(license.expiry.Value);
                embed.AddField("Expiry Date", $"<t:{license.expiry.Value}:F>", false);
            }

            embed.WithCurrentTimestamp();

            await message.Channel.SendMessageAsync(embed: embed.Build(), messageReference: new MessageReference(message.Id, message.Channel.Id));
        }
    }
}
