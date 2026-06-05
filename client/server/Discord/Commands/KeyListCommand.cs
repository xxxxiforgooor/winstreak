using System;
using System.IO;
using System.Linq;
using System.Text;
using System.Threading.Tasks;
using Discord;
using Discord.WebSocket;

namespace server
{
    public class KeyListCommand : ICommand
    {
        public string Name => "keylist";
        public string Description => "Export all license codes as a text file";
        public string Parameters => "";

        public async Task Execute(SocketMessage message, string[] args)
        {
            var licenses = LicenseManager.GetAllLicenses();

            if (licenses.Count == 0)
            {
                await message.Channel.SendMessageAsync("❌ No licenses found.", messageReference: new MessageReference(message.Id, message.Channel.Id));
                return;
            }

            var sb = new StringBuilder();
            sb.AppendLine($"License Key List — Generated {DateTime.UtcNow:yyyy-MM-dd HH:mm:ss} UTC");
            sb.AppendLine($"Total: {licenses.Count}");
            sb.AppendLine(new string('-', 80));

            foreach (var license in licenses.OrderBy(l => l.key))
            {
                string status;
                if (!license.IsActivated) status = "Not Activated";
                else if (license.IsExpired) status = "Expired";
                else status = "Active";

                sb.AppendLine($"{license.key} | {status} | {license.initial_days}d | Remaining: {license.TimeRemaining} | Reset: {license.is_resetted}");
            }

            var bytes = Encoding.UTF8.GetBytes(sb.ToString());
            using (var stream = new MemoryStream(bytes))
            {
                await message.Channel.SendFileAsync(stream, $"keylist_{DateTime.UtcNow:yyyyMMdd_HHmmss}.txt", $"📄 {licenses.Count} license(s) exported.", messageReference: new MessageReference(message.Id, message.Channel.Id));
            }
        }
    }
}
