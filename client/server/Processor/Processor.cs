using System;
using System.Collections.Generic;
using System.Linq;
using System.Text;
using System.Threading.Tasks;
using Newtonsoft.Json;
using Newtonsoft.Json.Linq;

namespace server
{
    public class Processor
    {
        private static Task<string> CustomReplyEncrypted(string message)
        {
            return Task.FromResult(StringCrypt.Encrypt(Config.AuthVariables.Replies.Custom + Config.AuthVariables.Separator + message));
        }

        public static async Task<string> HandleLoginAsync(JObject payload, string ipAddress)
        {
            const string denied = "Invalid request";

            var action = payload.Value<string>("action");
            if (action != "login")
                return denied;

            var version = payload.Value<string>("version");
            if (version != Config.Globals.LoaderVersion)
            {
                _ = AuthLogger.LoginVersionMismatch(version, ipAddress);
                return $"New version is available, please download the new loader";
            }

            var key = payload.Value<string>("key");
            if (string.IsNullOrWhiteSpace(key))
                return denied;

            // Extract nonce for replay attack prevention
            var nonce = payload.Value<string>("nonce");
            if (string.IsNullOrWhiteSpace(nonce))
                return denied;

            var hwidToken = payload["hwid"] as JObject;
            if (hwidToken == null)
                return denied;

            var hwid = new HWID
            {
                username    = hwidToken.Value<string>("username"),
                domain_name = hwidToken.Value<string>("domain_name"),
                cpu_info    = hwidToken.Value<string>("cpu_info"),
                gpu_info    = hwidToken.Value<string>("gpu_info"),
                smbios_name = hwidToken.Value<string>("smbios_name"),
                smbios_uuid = hwidToken.Value<string>("smbios_uuid"),
                volume_id   = hwidToken.Value<string>("volume_id"),
                disk_serial = hwidToken.Value<string>("disk_serial"),
                os_version  = hwidToken.Value<string>("os_version"),
            };

            License license;
            if (key.Equals("default", StringComparison.OrdinalIgnoreCase))
            {
                // Resolve the real license by matching the supplied HWID
                license = LicenseManager.GetLicenseByHwid(hwid);
                if (license == null)
                {
                    _ = AuthLogger.LoginNotFound(key, ipAddress);
                    return await CustomReplyEncrypted("Invalid license key");
                }
            }
            else
            {
                license = LicenseManager.GetLicense(key);
                if (license == null)
                {
                    _ = AuthLogger.LoginNotFound(key, ipAddress);
                    return await CustomReplyEncrypted("Invalid license key");
                }
            }

            var verifyResult = LicenseManager.VerifyLogin(license, hwid);

            if (verifyResult == VerifyResult.Expired)
            {
                _ = AuthLogger.LoginExpired(license, ipAddress);
                return await CustomReplyEncrypted("Your license has expired");
            }

            if (verifyResult == VerifyResult.HwidMismatch)
            {
                _ = AuthLogger.LoginHwidMismatch(license, hwid, ipAddress);
                return await CustomReplyEncrypted("HWID Mismatch");
            }

            if (verifyResult == VerifyResult.Success)
            {
                _ = AuthLogger.LoginSuccess(license, hwid, ipAddress);
            }

            if (verifyResult == VerifyResult.Activated)
            {
                _ = AuthLogger.LoginActivated(license, hwid, ipAddress);
            }

            if (verifyResult == VerifyResult.HwidUpdated)
            {
                _ = AuthLogger.LoginHwidUpdated(license, hwid, ipAddress);
            }

            bool success = verifyResult == VerifyResult.Success ||
                verifyResult == VerifyResult.Activated || verifyResult == VerifyResult.HwidUpdated;

            if (success)
            {
                string reply =
                    Config.AuthVariables.Replies.Login + Config.AuthVariables.Separator +
                    license.TimeRemaining + Config.AuthVariables.Separator +
                    nonce + Config.AuthVariables.Separator +
                    Config.Globals.IoctlCode + Config.AuthVariables.Separator +
                    Config.Globals.DriverKey;

                reply = StringCrypt.Encrypt(reply);

                return reply;
            }

            return await CustomReplyEncrypted("An error occurred");
        }
    }
}
