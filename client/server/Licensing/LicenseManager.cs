using LiteDB;
using Newtonsoft.Json;
using System;
using System.Collections.Generic;
using System.Linq;
using System.Security.Cryptography;
using System.Text;

namespace server
{
    public class License
    {
        [BsonId]
        public string key { get; set; }

        public HWID hwid { get; set; }

        public bool is_resetted { get; set; }

        public decimal initial_days { get; set; }

        public long? expiry { get; set; }

        [BsonIgnore]
        public bool IsActivated => expiry != null;

        [BsonIgnore]
        public bool IsExpired =>
            IsActivated && DateTimeOffset.FromUnixTimeSeconds(expiry.Value) <= DateTimeOffset.UtcNow;

        [BsonIgnore]
        public string TimeRemaining =>
        IsActivated && !IsExpired
            ? FormatTimeRemaining(DateTimeOffset.FromUnixTimeSeconds(expiry.Value) - DateTimeOffset.UtcNow)
            : "Not activated";

        [BsonIgnore]
        public string RelayTimeRemaining
        {
            get
            {
                if (IsActivated && !IsExpired)
                {
                    return FormatRelayTimeRemaining(
                        DateTimeOffset.FromUnixTimeSeconds(expiry.Value) - DateTimeOffset.UtcNow);
                }

                if (IsActivated && IsExpired)
                    return "Expired";

                return $"{initial_days}d (not activated)";
            }
        }

        private static string FormatTimeRemaining(TimeSpan remaining)
        {
            var parts = new List<string>();

            if (remaining.Days > 0)
                parts.Add($"{remaining.Days} {(remaining.Days == 1 ? "day" : "days")}");

            parts.Add($"{remaining.Hours} {(remaining.Hours == 1 ? "hour" : "hours")}");

            return string.Join(" ", parts);
        }

        private static string FormatRelayTimeRemaining(TimeSpan remaining)
        {
            if (remaining < TimeSpan.Zero)
                remaining = TimeSpan.Zero;

            var parts = new List<string>();

            if (remaining.Days > 0)
                parts.Add($"{remaining.Days}d");

            parts.Add($"{remaining.Hours}h");
            parts.Add($"{remaining.Minutes}m");

            return string.Join(" ", parts);
        }
    }

    public class RelayVerifyResult
    {
        public bool Success { get; set; }
        public string TimeRemaining { get; set; }
    }

    public class HWID
    {
        public string username { get; set; }

        public string domain_name { get; set; }

        public string cpu_info { get; set; }

        public string gpu_info { get; set; }

        public string smbios_name { get; set; }

        public string smbios_uuid { get; set; }

        public string volume_id { get; set; }

        public string disk_serial { get; set; }

        public string os_version { get; set; }
    }

    public enum VerifyResult
    {
        Success,
        Activated,
        HwidUpdated,
        Expired,
        HwidMismatch,
    }

    public static class LicenseManager
    {

        // ── CRUD ──────────────────────────────────────────────────────────────────

        public static License GetLicense(string key)
        {
            return Database.GetLicenseByKey(key);
        }

        public static List<License> GetAllLicenses()
        {
            return Database.GetAllLicenses();
        }

        /// <summary>
        /// Finds the first activated license whose stored HWID matches <paramref name="hwid"/>.
        /// Used when the client sends "default" as its license key.
        /// </summary>
        public static License GetLicenseByHwid(HWID hwid)
        {
            var all = Database.GetAllLicenses();
            return all.FirstOrDefault(l => l.hwid != null && HwidMatches(l.hwid, hwid));
        }

        public static License CreateLicense(decimal days, string key = "")
        {
            var licenseKey = string.IsNullOrWhiteSpace(key) ? GenerateKey() : key;

            if (GetLicense(licenseKey) != null)
                return null;

            var license = new License
            {
                key          = licenseKey,
                hwid         = null,
                is_resetted  = false,
                initial_days = days,
                expiry       = null
            };

            Database.InsertLicense(license);
            return license;
        }

        public static bool AddDays(string key, decimal days, bool force)
        {
            var license = Database.GetLicenseByKey(key);
            if (license == null) return false;

            if (license.expiry == null)
            {
                license.initial_days += days;
            }
            else
            {
                var baseTime = license.IsExpired && force
                    ? DateTimeOffset.UtcNow
                    : DateTimeOffset.FromUnixTimeSeconds(license.expiry.Value);

                license.expiry = baseTime.AddDays((double)days).ToUnixTimeSeconds();
            }

            return Database.UpdateLicense(license);
        }

        public static bool ResetHwid(string key)
        {
            var license = Database.GetLicenseByKey(key);
            if (license == null) return false;

            license.is_resetted = true;

            return Database.UpdateLicense(license);
        }

        public static bool DeleteLicense(string key)
        {
            return Database.DeleteLicense(key);
        }

        // ── Verification ──────────────────────────────────────────────────────────

        /// <summary>
        /// Lightweight license check for the Node.js relay proxy.
        /// Validates existence and expiry without HWID binding.
        /// </summary>
        public static RelayVerifyResult VerifyRelayLicense(string key)
        {
            if (string.IsNullOrWhiteSpace(key))
                return new RelayVerifyResult { Success = false, TimeRemaining = null };

            var license = GetLicense(key.Trim());
            if (license == null)
                return new RelayVerifyResult { Success = false, TimeRemaining = null };

            if (license.IsExpired)
                return new RelayVerifyResult { Success = false, TimeRemaining = "Expired" };

            return new RelayVerifyResult
            {
                Success = true,
                TimeRemaining = license.RelayTimeRemaining
            };
        }

        public static VerifyResult VerifyLogin(License license, HWID incomingHwid)
        {
            if (license.hwid == null || license.is_resetted)
            {
                bool isFirstActivation = license.expiry == null;

                license.hwid = incomingHwid;
                license.is_resetted = false;

                if (isFirstActivation)
                    license.expiry = DateTimeOffset.UtcNow
                        .AddDays((double)license.initial_days)
                        .ToUnixTimeSeconds();

                Database.UpdateLicense(license);
                return isFirstActivation ? VerifyResult.Activated : VerifyResult.HwidUpdated;
            }

            if (!HwidMatches(license.hwid, incomingHwid))
                return VerifyResult.HwidMismatch;

            if (license.IsExpired) return VerifyResult.Expired;

            return VerifyResult.Success;
        }

        // ── Helpers ───────────────────────────────────────────────────────────────

        public static bool HwidMatches(HWID hwid1, HWID hwid2)
        {
            if (hwid1 == null || hwid2 == null)
                return false;

            bool IsValidValue(string value)
            {
                return !string.IsNullOrEmpty(value) && !string.IsNullOrWhiteSpace(value) &&
                    !value.Equals("N/A", StringComparison.OrdinalIgnoreCase);
            }

            bool IsValidMatch(string value1, string value2)
            {
                return IsValidValue(value1) && IsValidValue(value2) &&
                       value1.Equals(value2, StringComparison.Ordinal);
            }

            int CountDistinctChars(string input)
            {
                return input.Distinct().Count();
            }

            bool matchUsername = IsValidMatch(hwid1.username, hwid2.username);
            bool matchDomainName = IsValidMatch(hwid1.domain_name, hwid2.domain_name);
            bool matchCpu = IsValidMatch(hwid1.cpu_info, hwid2.cpu_info);
            bool matchGpu = IsValidMatch(hwid1.gpu_info, hwid2.gpu_info);
            bool matchSmbiosUuid = IsValidMatch(hwid1.smbios_uuid, hwid2.smbios_uuid);
            bool matchSmbiosName = IsValidMatch(hwid1.smbios_name, hwid2.smbios_name);
            bool matchVolumeId = IsValidMatch(hwid1.volume_id, hwid2.volume_id);
            bool matchDiskDrive = false;
            if (CountDistinctChars(hwid1.disk_serial) >= 5 &&
                CountDistinctChars(hwid2.disk_serial) >= 5 &&
                IsValidValue(hwid1.disk_serial) && IsValidValue(hwid2.disk_serial) &&
                hwid1.disk_serial.Equals(hwid2.disk_serial, StringComparison.Ordinal))
                matchDiskDrive = true;

            if (!matchUsername || !matchCpu || !matchGpu)
                return false;

            // common
            if (matchDiskDrive && matchVolumeId)
                return true;

            // volumeid changed but bios stays same
            if (matchDiskDrive && matchSmbiosName)
                return true;

            // diskdrive and bios uuid is spoofed, domain and volume stays same
            if (matchVolumeId && matchSmbiosName && matchDomainName)
                return true;

            // bios uuid and diskdrive is spoofed (temp spoofer?)
            if (matchSmbiosName && matchVolumeId && matchDomainName)
                return true;

            return false;
        }

        public static string GenerateKey()
        {
            const string chars = "ABCDEFGHJKMNPQRSTUVWXYZ23456789";
            byte[] bytes = new byte[16];

            using (var rng = new RNGCryptoServiceProvider())
                rng.GetBytes(bytes);

            int len = chars.Length;
            return string.Format("{0}-{1}-{2}-{3}",
                new string(new[] { chars[bytes[0] % len], chars[bytes[1] % len], chars[bytes[2] % len], chars[bytes[3] % len] }),
                new string(new[] { chars[bytes[4] % len], chars[bytes[5] % len], chars[bytes[6] % len], chars[bytes[7] % len] }),
                new string(new[] { chars[bytes[8] % len], chars[bytes[9] % len], chars[bytes[10] % len], chars[bytes[11] % len] }),
                new string(new[] { chars[bytes[12] % len], chars[bytes[13] % len], chars[bytes[14] % len], chars[bytes[15] % len] }));
        }
    }
}