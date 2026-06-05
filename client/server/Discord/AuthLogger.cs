using Discord;
using System;
using System.Collections.Generic;
using System.Linq;
using System.Text;
using System.Threading.Tasks;

namespace server
{
    class AuthLogger
    {
        private static string CleanIp(string ip)
        {
            return ip.Contains(":") ? ip.Split(':')[0] : ip;
        }

        private static EmbedBuilder AddHwidFields(EmbedBuilder embed, HWID storedHwid, HWID incomingHwid)
        {
            var fields = new (string Label, string Stored, string Incoming)[]
            {
                ("Username",     storedHwid.username,    incomingHwid.username),
                ("Domain Name",  storedHwid.domain_name, incomingHwid.domain_name),
                ("CPU Info",     storedHwid.cpu_info,    incomingHwid.cpu_info),
                ("GPU Info",     storedHwid.gpu_info,    incomingHwid.gpu_info),
                ("SMBIOS Name",  storedHwid.smbios_name, incomingHwid.smbios_name),
                ("SMBIOS UUID",  storedHwid.smbios_uuid, incomingHwid.smbios_uuid),
                ("Volume ID",    storedHwid.volume_id,   incomingHwid.volume_id),
                ("Disk Serial",  storedHwid.disk_serial, incomingHwid.disk_serial),
                ("OS Version",   storedHwid.os_version,  incomingHwid.os_version),
            };

            foreach (var (label, stored, incoming) in fields)
            {
                bool match = stored == incoming;
                string icon = match ? "✅" : "⚠️";
                string value = match
                    ? $"`{stored}`"
                    : $"`{stored}`\r\n`{incoming}`";

                embed.AddField($"{icon} {label}", value, false);
            }

            return embed;
        }

        private static EmbedBuilder AddHwidInfoFields(EmbedBuilder embed, HWID hwid)
        {
            embed.AddField("Username",    $"`{hwid.username}`",     false);
            embed.AddField("Domain Name", $"`{hwid.domain_name}`",  false);
            embed.AddField("CPU Info",    $"`{hwid.cpu_info}`",     false);
            embed.AddField("GPU Info",    $"`{hwid.gpu_info}`",     false);
            embed.AddField("SMBIOS Name", $"`{hwid.smbios_name}`",  false);
            embed.AddField("SMBIOS UUID", $"`{hwid.smbios_uuid}`",  false);
            embed.AddField("Volume ID",   $"`{hwid.volume_id}`",    false);
            embed.AddField("Disk Serial", $"`{hwid.disk_serial}`",  false);
            embed.AddField("OS Version",  $"`{hwid.os_version}`",   false);
            return embed;
        }

        // ── Successful login ─────────────────────────────────────────────────────

        public static async Task LoginSuccess(License license, HWID hwid, string ip)
        {
            ip = CleanIp(ip);

            var expiration = DateTimeOffset.FromUnixTimeSeconds(license.expiry.Value);
            var remaining = expiration - DateTimeOffset.UtcNow;

            ConsoleLogger.Log("LOGIN", ConsoleColor.Green, ("License Key", license.key), ("Time Remaining", license.TimeRemaining), ("IP", ip));

            var logChannel = Commands.Socket.GetChannel(Channels.Auth.Success) as IMessageChannel;

            var embed = new EmbedBuilder()
                    .WithTitle("Auth Login")
                    .WithColor(Color.Green)
                    .AddField("License Key", $"`{license.key}`")
                    .AddField("Expires", $"<t:{license.expiry.Value}:F>", true)
                    .AddField("Time Remaining", $"{remaining.Days}d {remaining.Hours}h {remaining.Minutes}m", true);

            AddHwidFields(embed, license.hwid, hwid);
            embed.AddField("IP Address", $"`{ip}`", false);

            embed.WithCurrentTimestamp();

            await logChannel.SendMessageAsync(embed: embed.Build());
        }

        // ── First-time activation ────────────────────────────────────────────────

        public static async Task LoginActivated(License license, HWID hwid, string ip)
        {
            ip = CleanIp(ip);

            var expiration = DateTimeOffset.FromUnixTimeSeconds(license.expiry.Value);
            var remaining = expiration - DateTimeOffset.UtcNow;

            ConsoleLogger.Log("ACTIVATED", ConsoleColor.DarkGreen, ("License Key", license.key), ("IP", ip));

            var logChannel = Commands.Socket.GetChannel(Channels.Auth.Activated) as IMessageChannel;

            var embed = new EmbedBuilder()
                    .WithTitle("License Activated")
                    .WithColor(Color.DarkGreen)
                    .AddField("License Key", $"`{license.key}`")
                    .AddField("Expires", $"<t:{license.expiry.Value}:F>", true)
                    .AddField("Time Remaining", $"{remaining.Days}d {remaining.Hours}h {remaining.Minutes}m", true);

            AddHwidInfoFields(embed, hwid);
            embed.AddField("IP Address", $"`{ip}`", false);

            embed.WithCurrentTimestamp();

            await logChannel.SendMessageAsync(embed: embed.Build());
        }

        // ── HWID updated (after reset) ──────────────────────────────────────────

        public static async Task LoginHwidUpdated(License license, HWID hwid, string ip)
        {
            ip = CleanIp(ip);

            var expiration = DateTimeOffset.FromUnixTimeSeconds(license.expiry.Value);
            var remaining = expiration - DateTimeOffset.UtcNow;

            ConsoleLogger.Log("HWID-UPDATED", ConsoleColor.DarkYellow, ("License Key", license.key), ("IP", ip));

            var logChannel = Commands.Socket.GetChannel(Channels.Auth.HwidUpdated) as IMessageChannel;

            var embed = new EmbedBuilder()
                    .WithTitle("HWID Updated")
                    .WithColor(Color.Orange)
                    .AddField("License Key", $"`{license.key}`")
                    .AddField("Expires", $"<t:{license.expiry.Value}:F>", true)
                    .AddField("Time Remaining", $"{remaining.Days}d {remaining.Hours}h {remaining.Minutes}m", true);

            AddHwidInfoFields(embed, hwid);
            embed.AddField("IP Address", $"`{ip}`", false);

            embed.WithCurrentTimestamp();

            await logChannel.SendMessageAsync(embed: embed.Build());
        }

        // ── HWID mismatch ────────────────────────────────────────────────────────

        public static async Task LoginHwidMismatch(License license, HWID hwid, string ip)
        {
            ip = CleanIp(ip);

            ConsoleLogger.Log("HWID-MISMATCH", ConsoleColor.DarkYellow, ("License Key", license.key), ("IP", ip));

            var logChannel = Commands.Socket.GetChannel(Channels.Auth.HwidMismatch) as IMessageChannel;

            var embed = new EmbedBuilder()
                    .WithTitle("HWID Mismatch")
                    .WithColor(Color.Red)
                    .AddField("License Key", $"`{license.key}`");

            AddHwidFields(embed, license.hwid, hwid);
            embed.AddField("IP Address", $"`{ip}`", false);

            embed.WithCurrentTimestamp();

            await logChannel.SendMessageAsync(embed: embed.Build());
        }

        // ── License expired ──────────────────────────────────────────────────────

        public static async Task LoginExpired(License license, string ip)
        {
            ip = CleanIp(ip);

            ConsoleLogger.Log("EXPIRED", ConsoleColor.Gray, ("License Key", license.key), ("IP", ip));

            var logChannel = Commands.Socket.GetChannel(Channels.Auth.Expired) as IMessageChannel;

            var embed = new EmbedBuilder()
                    .WithTitle("License Expired")
                    .WithColor(Color.LightGrey)
                    .AddField("License Key", $"`{license.key}`")
                    .AddField("Expired", $"<t:{license.expiry.Value}:F>", true)
                    .AddField("IP Address", $"`{ip}`", false)
                    .WithCurrentTimestamp();

            await logChannel.SendMessageAsync(embed: embed.Build());
        }

        // ── License not found ────────────────────────────────────────────────────

        public static async Task LoginNotFound(string key, string ip)
        {
            ip = CleanIp(ip);

            ConsoleLogger.Log("NOT-FOUND", ConsoleColor.Red, ("License Key", key), ("IP", ip));

            var logChannel = Commands.Socket.GetChannel(Channels.Auth.NotFound) as IMessageChannel;

            var embed = new EmbedBuilder()
                    .WithTitle("License Not Found")
                    .WithColor(Color.DarkRed)
                    .AddField("License Key", $"`{key}`")
                    .AddField("IP Address", $"`{ip}`", false)
                    .WithCurrentTimestamp();

            await logChannel.SendMessageAsync(embed: embed.Build());
        }

        // ── Version mismatch ─────────────────────────────────────────────────────

        public static async Task LoginVersionMismatch(string version, string ip)
        {
            ip = CleanIp(ip);

            ConsoleLogger.Log("VERSION-MISMATCH", ConsoleColor.Magenta, ("Version", version), ("IP", ip));

            var logChannel = Commands.Socket.GetChannel(Channels.Auth.VersionMismatch) as IMessageChannel;

            var embed = new EmbedBuilder()
                    .WithTitle("Version Mismatch")
                    .WithColor(Color.Purple)
                    .AddField("Client Version", $"`{version}`", true)
                    .AddField("Server Version", $"`{Config.Globals.LoaderVersion}`", true)
                    .AddField("IP Address", $"`{ip}`", false)
                    .WithCurrentTimestamp();

            await logChannel.SendMessageAsync(embed: embed.Build());
        }
    }
}
